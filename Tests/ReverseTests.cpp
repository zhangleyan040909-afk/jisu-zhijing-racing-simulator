#include "Drive.h"
#include "Controls.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;
void check(bool condition,const char* message) {
    if(!condition){std::fprintf(stderr,"Reverse: %s\n",message);std::exit(1);}
}

void backUp(int team) {
    Drive d;
    d.reset(1,team);
    check(!d.toggleReverse(),"must stop before changing direction");
    d.place(3900.);
    d.boost=d.drsRequest=true;
    check(d.toggleReverse(),"reverse at standstill");
    for(int i=0;i<680;++i)d.tick(combineInput({1.,0.,0.},{},{}));
    std::printf("Reverse team %d speed %.2f km/h, displacement %.2f m\n",team,3.6*d.car.speed,d.road.s-3900.);
    check(d.car.gear==-1 && d.car.speed< -7.5 && d.car.speed> -8.3 &&
        d.road.s<3885. && d.road.offset<.5 && !d.run.valid,"signed pose and speed");
    check(!d.car.drsOpen && d.car.ersPower==0. && !d.toggleReverse(),"inhibits");
    check(d.car.wheels[0].angularSpeed<0. && d.car.wheels[2].angularSpeed<0.,"reverse spin");
    for(int i=0;i<200;++i)d.tick({0.,1.,0.});
    check(d.car.speed==0. && d.toggleReverse() && d.car.gear==1,"stop and reselect first");
    Drive right;
    right.reset(0,team);
    check(right.toggleReverse(),"engage from cold start");
    for(int i=0;i<220;++i)right.tick({.7,0.,.8});
    check(right.car.yawRate<0. && right.run.lap==1,"reverse steering and start line");
}

void missedService() {
    Drive d;
    d.reset(2);
    while(d.road.s<5343. && d.run.clock<15.)d.tick({1.,0.,0.});
    for(int i=0;i<600;++i)d.tick({0.,1.,0.});
    check(!d.run.requested && d.run.missedBox && d.toggleReverse(),"after overshoot");
    d.run.requestPit();
    for(int i=0;i<1500 && d.road.s>5352.;++i)d.tick({.4,0.,0.});
    for(int i=0;i<300;++i)d.tick({0.,1.,0.});
    check(d.run.servicing() && !d.toggleReverse(),"reverse into assigned bay");
    for(int i=0;i<500;++i)d.tick({0.,1.,0.});
    check(d.run.stops==1 && d.car.gear==1 && d.car.speed==0.,"ready to leave after service");
}

void keyMetering() {
    Drive d;
    d.keyAssist=false;
    d.reset(1);
    d.place(4000.,0.,52.);
    Drive metered=d;
    metered.keyAssist=true;
    for(int i=0;i<140;++i) {
        const auto keys=combineInput({0.,1.,1.},{},{});
        d.tick(keys);
        metered.tick(keys);
        check(d.brakeDemand==1. && metered.brakeDemand==1.,"raw brake command");
        if(i==0)check(d.input.brake<.05 && d.input.steer<.01,"keep keyboard slew");
    }
    check(d.input.brake==1. && metered.input.brake<.6 &&
          d.input.steer>metered.input.steer && d.car.brakeValve[0]==1.,"independent metering");
    d.reset(1);
    d.wetness=1.;
    d.place(3870.,0.,12.);
    metered=d;
    metered.keyAssist=true;
    const auto gas=combineInput({1.},{},{});
    for(int tick=0;tick<160;++tick){d.tick(gas);metered.tick(gas);}
    check(d.input.freePower && !metered.input.freePower && d.car.wheels[2].slipRatio>
          metered.car.wheels[2].slipRatio+.15,"driver can spin the rear tyres with metering off");
}
}

int main() {
    for(int team=0;team<3;++team)backUp(team);
    missedService();
    keyMetering();
}
