#include "GridPilot.h"
#include "../Source/Shanghai/Sim/LapTrace.h"
#include <cstdio>
#include <cstring>

using namespace shsim;

// Leave the player at the service bay. Exercise the five opponents for the
// full 56 laps without waiting for the player's own automatic finish screen.
static bool endurance() {
    Drive d;
    RaceControl r;
    r.lapLimit=56;
    r.grid(d);
    for(int i=0;i<60;i++)r.advance(d,.1,{});
    d.place(5350.,Session::boxOffset);
    for(int s=0;s<13000;++s) {
        for(int i=0;i<8;++i)r.advance(d,.125,{});
        bool finished=true;
        for(const auto& b:r.bots) finished&=b.finishTime>0.;
        if(!finished)continue;
        for(const auto& b:r.bots) {
            std::printf("car %d finish %.3f s stops %d\n",b.color,b.finishTime,b.stops);
            if(!b.stops || !std::isfinite(b.finishTime))return false;
        }
        return true;
    }
    return false;
}

int main(int argc,char** argv) {
    Drive d;
    d.reset(0,2);
    RaceControl r;
    r.lapLimit=10;
    r.grid(d);
    LapTrace trace;
    for(int i=0;i<60*4800 && r.phase!=RacePhase::Finished;++i) {
        r.advance(d,1./60.,grid_test::pilot(d));
        if(r.phase==RacePhase::Grid)continue;
        const auto axis=d.track.at(d.road.s);
        trace.update(d.run,d.road.s,d.road.offset,std::remainder(d.car.yaw-axis.yaw,6.283185307),d.car.speed*3.6,false);
    }
    if(r.phase!=RacePhase::Finished || r.lap!=10 || !trace.validRecord() || !trace.known)return 1;
    std::printf("PASS 10 laps P%d time %.3f best %.3f, live delta and valid record\n",
        r.position,r.elapsed,trace.best.back().time);
    if(argc==2 && std::strcmp(argv[1],"--full")==0) {
        if(!endurance())return 1;
        std::puts("PASS 56 laps, all five rivals finished after service");
    }
    return 0;
}
