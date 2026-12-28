#include "GardenDrive.h"
#include <cstdio>
#include <cassert>
int main(){
    using namespace shsim;
    for(int i=0;i<3;++i)for(double w:{0.,.68}){
        Drive d;d.reset(0,i);
        d.place(garden::start,0.,garden::speed);d.wetness=w;d.running=true;
        double drift=0.,low=30.,last=garden::start,first=0.;
        for(int j=1;j<=garden::frames+garden::warmup;++j){
            d.advance(1./garden::hz,garden::command(d),w);
            drift=(std::max)(drift,std::abs(d.road.offset));
            low=(std::min)(low,d.car.speed);
            if(j==garden::warmup)first=d.road.s;
            assert(std::isfinite(d.road.s) && d.road.s>=last-.01);
            last=d.road.s;
        }
        std::printf("T1-T3 %d film %.2f %.2f to %.2f m, peak offset %.3f m, minimum %.2f km/h\n",i,w,first,last,drift,low*3.6);
        std::fflush(stdout);
        assert(drift<.65 && last>1092. && last<1094. && low>17.8);
    }
}
