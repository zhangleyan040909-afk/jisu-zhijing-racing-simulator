#include "Drive.h"
#include "Controls.h"
#include <cstdio>
#include <cstdlib>
namespace {
using namespace shsim;

void check(bool pass,const char* message) {
    if(!pass){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}
}

void stop(int setup,double water) {
    Drive d;
    d.reset(1,setup);
    d.place(3840.,0.,64.);
    d.wetness=water;
    double distance=0.,locked=0.,brakeEarly=0.,brakeLate=0.;
    for(int i=0;i<2600 && d.car.speed>0.;++i) {
        const auto x=d.car.x,y=d.car.y;
        d.tick(combineInput({0.,1.,0.},{},{}));
        distance+=std::hypot(x-d.car.x,y-d.car.y);
        if(i==72)brakeEarly=d.input.brake;
        if(d.car.speed>15. && d.car.speed<16.)brakeLate=d.input.brake;
        if(d.car.speed>5.) {
            for(const auto& wheel:d.car.wheels)
                if(wheel.brakeLock>.8){ locked+=Vehicle::dt; break; }
        }
    }
    std::printf("keyboard stop %d film %.2f pressure %.3f to %.3f distance %.2f m severe lock %.3f s\n",
                setup,water,brakeEarly,brakeLate,distance,locked);
    check(d.car.speed==0. && distance>(water>0.?95.:75.) && distance<(water>0.?125.:93.),"bounded stop on road");
    check(locked<.05 && brakeEarly>brakeLate && brakeLate>.15,"shed key pressure as aero falls");
}

void handoff() {
    Drive d;
    d.reset(1);
    d.place(3840.,0.,50.);
    for(int i=0;i<80;++i)d.tick(combineInput({0.,1.,0.},{},{}));
    check(d.input.digitalBrake && d.input.brake<.6,"straight key is modulated");
    auto simultaneous=d;
    for(int i=0;i<16;++i)simultaneous.tick(combineInput({0.,1.,0.},{0.,.88,0.},{}));
    check(simultaneous.input.axisBrake && simultaneous.input.brake==pedal(.88),
          "S cannot suppress a stronger simultaneous physical pedal");
    for(int i=0;i<40;++i)d.tick(combineInput({},{},{0.,1.,0.}));
    check(d.input.axisBrake && !d.input.digitalBrake && d.input.brake==1. &&
          d.car.wheels[0].brakeLock>.8,"full pedal overrides assistance and can lock");
    check(combineInput({0.,1.,0.},{0.,1.,0.},{}).axisBrake,"physical pedal wins a tie");
    for(int i=0;i<12;++i)d.tick(combineInput({},{},{}));
    check(d.input.brake==0.,"physical release stays fast");
}

void pitch() {
    Vehicle car;
    car.speed=70.;
    car.step({});
    check(std::abs(car.contactAccel-car.longitudinalAccel-car.setup.aeroDrag*70.*70./car.setup.mass*Vehicle::dt/.055)<1.e-10,
          "aerodynamic drag at CG decelerates without road braking moment");
}
}
int main(){
    for(int setup=0;setup<3;++setup)for(double water:{0.,.7})stop(setup,water);
    handoff();
    pitch();
    std::puts("PASS: digital brake taper, analogue lock and drag line of action");
}
