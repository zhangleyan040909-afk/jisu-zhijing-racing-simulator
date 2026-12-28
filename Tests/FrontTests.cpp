#include "RaceControl.h"
#include <cassert>
#include <cstdio>
using namespace shsim;
int main(){
    for(int mode:{1,2,3}){
        Drive d;RaceControl r;
        r.grid(d);r.startSky(d,mode);
        const int choice=mode==1?1:mode+1;
        assert(d.run.compound==choice && d.car.compound==choice && r.rainfall==d.wetness);
        if(mode>1)for(const auto& b:r.bots)assert(b.car.compound==choice);
        if(mode>1){
            r.toggleWeather();
            for(int i=0;i<250;i++)r.advance(d,.1,{});
            assert(r.rainfall<.001 && r.wetness>.25 && r.wetness==d.wetness);
        }
    }
    assert(RaceControl::storm(72.,3)>0 && RaceControl::storm(72.,5)==0.);
    assert(RaceControl::storm(800.,10)>.7 && RaceControl::storm(800.,3)==0.);
    for(const auto& band:profile::kerbs){
        const double s=(band.start+band.end)*.5;
        const auto road=surfaceAt(s);
        const double o=(road.halfWidth+.55)*band.side;
        const auto kerb=surfaceAt(s,o);
        const auto foot=treadStrip(s,o,road.halfWidth,.001,0.,0.);
        assert(std::abs(foot.bump-(kerb.z-road.z-o*road.bank))<1.e-6);
    }
    assert(kerbCrown(4796.,1)>kerbCrown(4700.,-1));
    Drive d;RaceControl r;r.grid(d);r.startSky(d,1);
    bool wing=false,power=false;
    double maxV=0.;
    for(int k=0;k<1640;++k){
        r.advance(d,.1,{});
        for(const auto& b:r.bots){
            wing|=b.car.drsOpen;power|=b.command.boost;
            maxV=(std::max)(maxV,b.speed);
        }
    }
    assert(wing && power && maxV>76.);
    std::printf("PASS wet start, drying, all kerb crowns, rival wing and ERS, peak %.1f km/h\n",maxV*3.6);
}
