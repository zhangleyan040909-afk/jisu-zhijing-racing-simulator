#include "ControlLine.h"
#include <cassert>
#include <cstdio>
int main(){
    using namespace shsim;
    for(int team=0;team<3;team++)for(double film:{0.,.7}){
        Drive d;
        d.reset(0,team);
        d.place(-140.,0.,50.);
        d.wetness=film;d.running=true;
        double start=0.,offset=0.,last=-141.;
        for(int i=-controlLine::lead;i<=controlLine::frames;++i){
            if(i>-controlLine::lead)d.advance(1./controlLine::rate,controlLine::command(d),film);
            const double s=controlLine::station(d);
            assert(s>last && s-last<2.);
            last=s;
            if(i==0)start=s;
            offset=(std::max)(offset,std::abs(d.road.offset));
        }
        std::printf("team %d film %.1f interval %.3f to %.3f m peak offset %.3f m end %.2f km/h\n",
            team,film,start,last,offset,d.car.speed*3.6);
        assert(std::abs(start+100.)<1. && std::abs(last-100.)<2. && offset<.4);
    }
}
