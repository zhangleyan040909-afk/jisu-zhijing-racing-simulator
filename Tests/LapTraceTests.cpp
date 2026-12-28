#include "LapTrace.h"
#include <cassert>
#include <iostream>
using namespace shsim;
int main(){
    LapTrace t;
    Session r;
    double ref=0;
    for(int trial=0;trial<3;++trial) {
        double duration=110.-trial*2.;
        for(int i=0;i<5451;i+=2) {
            r.lapTime=duration*i/5451.;
            if(trial==1&&i==2020)r.valid=false;
            t.update(r,i,.2,.1,192.,i>=2000&&i<2070);
            if(trial==2&&i==2400){assert(t.known);assert(std::abs(t.delta-(-4.*i/5451.))<.0001);}
        }
        ++r.lap;r.lastLap=duration;r.lapTime=0;r.lastValid=r.valid;r.valid=true;
        bool saved=t.update(r,0.,.2,.1,120.,false);
        assert(saved==(trial!=1));
        if(saved)ref=duration;
        assert(t.validRecord()&&t.best.back().time==ref);
        double station=0.;LapTrace::Point p;
        assert(t.ghost(ref*.4,station,p)&&std::abs(station-5451.*.4)<.001);
        assert(!t.ghost(ref,station,p));
    }
    assert(t.locks==3);
    t.best[12].time=t.best[11].time;
    assert(!t.validRecord());
    RaceGaps g;
    for(int frame=0;frame<500;++frame){
        double clock=frame/60.;
        for(int id=0;id<6;++id)g.runners[id].push(clock*30.+(id==1?15:id==0?0:-45*id),clock);
    }
    g.compare();
    assert(std::abs(g.ahead-.5)<1e-7&&std::abs(g.behind-3.)<1e-7);
    g.reset();assert(g.behind<0);
    auto& runner=g.runners[0];
    runner.push(-6000.,1.);
    runner.push(-5980.,2.);
    for(const auto& sample:runner.history)assert(sample.gate==-999);
    runner.push(-10.,3.);
    runner.push(10.,4.);
    assert(runner.history[0].gate==0 && runner.history[0].time==3.5);
    std::cout<<"PASS: best ghost, same-station delta, invalid crossing, monotone records and gate intervals\n";
}
