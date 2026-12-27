#include "Drive.h"
#include <cstdlib>
#include <cstdio>
#include <cmath>
using namespace shsim;

namespace {
void require(bool test,const char* name) {
    if(!test){std::fprintf(stderr,"FAIL %s\n",name);std::exit(1);}
}
void layers() {
    TrackHistory h;
    h.deposit(5450.96,.25,3.,.6,.9,.8);
    const auto near=h.sample(.02,.25);
    require(near.rubber>.01 && near.displaced>.04 && near.grit>.05,"across finish line");
    require(h.sample(.02,-1.2).rubber==0.,"no leakage across lanes");
    Contact c;c.wheelS.fill(.02);c.wheelOffset[1]=.25;c.wheelOffset[2]=-1.2;
    c.forces.wetness=.6;h.apply(c);
    require(c.forces.film(1)<.6 && c.forces.friction[1]<1. &&
            c.forces.film(2)==.6 && c.forces.friction[2]==1.,"local water and contamination");
    h.disconnect();
    require(h.sample(.02,.25).rubber==near.rubber,"recovery keeps road");
    const Vehicle stopped{};
    for(int i=0;i<240*70;++i)h.record(c,stopped,0.,0.,0.,false);
    const auto later=h.sample(.02,.25);
    require(later.displaced<near.displaced*.15 && later.grit<near.grit &&
            later.rubber==near.rubber,"water refill and grit decay");
    h.reset();require(h.sample(.02,.25).rubber==0. && h.serial==0,"session reset");
    for(int i=0;i<40;++i)h.deposit(600.,0.,3.,0.,.6,0.);
    Contact dry;dry.wheelS.fill(600.);h.apply(dry);
    require(dry.forces.friction[0]>1.01 && dry.forces.friction[0]<=1.028,"bounded rubber grip");
    Contact wet;wet.wheelS.fill(600.);wet.forces.wetness=.86;h.apply(wet);
    require(wet.forces.friction[0]<1.,"wet rubber gets slippery");
}
void isolation() {
    WheelState w;w.load=3000.;w.slipRatio=-1.;w.scrubWatts=133000.;
    auto classify=[&](){ RoadEvent::Foot p;RoadEvent::classify(p,w,40.);return p; };
    auto a=classify();require(a.smoke>.8 && a.mark>.8 && a.stones==0.,"dry lock");
    w.waterFilm=.8;a=classify();require(a.smoke==0. && a.mark==0. && a.spray>.5,"spray suppresses smoke");
    w.waterFilm=0.;w.gravelCover=1.;a=classify();
    require(a.smoke==0. && a.rut>0. && a.stones>0. && a.dust>0.,"gravel only");
    w.gravelCover=0.;w.load=0.;a=classify();
    require(a.smoke+a.spray+a.mark+a.stones+a.dust+a.rut==0.,"no airborne effects");
    w.load=1700.;w.slipRatio=-.04;require(classify().smoke==0.,"normal braking");
    Drive d;d.reset();d.place(4733.,-14.,21.);d.running=true;d.tick({});
    const auto& e=d.history.event(1);
    require(e.tyre[0].stones>.1 && e.tyre[1].stones==0.,"T14 split runoff");
    d.place(4550.,0.,42.);require(d.history.serial==0,"teleport cuts strips");
}
struct Summary {
    double travel=0.,energy=0.,smoke=0.,sparks=0.,wear=0.,speed=0.;
};
Summary replay(int setup,int fps,double floor,bool brake) {
    Drive d;d.reset(0,setup);
    d.place(brake?4550.:4000.,-.7,brake?47.:95.);
    d.car.setup.staticFloor=floor;d.running=true;
    DriverInput command{brake?0.:1.,brake?1.:0.,brake?.08:0.};command.axisBrake=true;
    Summary out;
    for(int frame=0;frame<fps;++frame) {
        auto before=d.history.serial;
        d.advance(1./fps,command);
        require(d.history.serial-before==240u/fps,"fixed steps");
        while(before<d.history.serial) {
            const auto& now=d.history.event(++before);
            out.travel+=std::hypot(now.vx,now.vy)*Vehicle::dt;
            out.sparks+=now.spark*Vehicle::dt;
            out.energy+=now.scrubJoules;
            for(auto& p:now.tyre)out.smoke+=p.smoke*Vehicle::dt;
        }
    }
    out.speed=d.car.speed;
    for(auto& w:d.car.wheels)out.wear+=w.wear;
    return out;
}
void rates() {
    for(int car=0;car<3;++car) {
        auto a=replay(car,30,.044,true);
        require(a.smoke>0. && a.speed<38.,"T14 brake event");
        for(int fps:{60,120}) {
            const auto b=replay(car,fps,.044,true);
            require(a.smoke==b.smoke && a.speed==b.speed && a.travel==b.travel &&
                    a.wear==b.wear && a.sparks==b.sparks && a.energy==b.energy,"same replay at 30/60/120");
        }
        const auto lowered=replay(car,60,.029,false),raised=replay(car,60,.066,false);
        require(lowered.sparks>0. && raised.sparks==0.,"skid needs mechanical contact");
        std::printf("car %d 47m/s 1s brake: %.3fm final %.3fm/s smoke %.5f, %.2f kJ, low/high skid %.4f/%.4f\n",
            car,a.travel,a.speed,a.smoke,a.energy*.001,lowered.sparks,raised.sparks);
    }
}
}
int main(){layers();isolation();rates();std::puts("PASS track history, independent emitters, ride height, three frame rates");}
