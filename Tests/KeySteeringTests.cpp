#include "../Source/Shanghai/Sim/Drive.h"
#include "../Source/Shanghai/Sim/Controls.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;
constexpr double deg=57.295779513;
void check(bool ok,const char* label) {
    if(!ok){std::fprintf(stderr,"FAIL: %s\n",label);std::exit(1);}
}
Drive straight(double speed,int mode=1,int car=0) {
    Drive d;
    d.keyResponse=mode;
    d.reset(0,car);
    d.place(3840.,0.,speed);
    d.running=true;
    return d;
}
DriverInput key(double dir) {
    return combineInput({0.,0.,dir},{},{});
}

// Frame boundaries coincide at all three rates. Compare actual car state
// rather than sampling peak lock from a different number of render frames.
struct Trace { double steer, rack, yaw, offset; };
Trace pulse(int hz,int framesAt30,double speed,int mode,int car,int side=1) {
    auto d=straight(speed,mode,car);
    const double start=d.car.yaw;
    const int pressed=framesAt30*hz/30;
    for(int i=0;i<pressed;++i)d.advance(1./hz,key(side));
    const double command=d.input.steer, angle=d.car.steering*deg;
    check(std::abs(d.keyHoldSeconds()-framesAt30/30.)<1.e-10,"hold time");
    for(int i=pressed;i<hz/2;++i)d.advance(1./hz,key(0));
    if(framesAt30<15)check(d.keyHoldSeconds()==0.,"release clears clock");
    return {side*command,side*angle,(d.car.yaw-start)*deg,d.road.offset};
}

void pulses() {
    for(double speed:{12.,45.,75.}){
        double last=0.;
        for(int n:{1,3,6,9,15}) {
            const auto a=pulse(30,n,speed,1,0);
            for(int hz:{60,120}) {
                const auto b=pulse(hz,n,speed,1,0);
                check(a.steer==b.steer && a.rack==b.rack && a.yaw==b.yaw && a.offset==b.offset,
                    "30/60/120 Hz exact replay");
            }
            std::printf("key %.0f m/s %5.1f ms demand %.4f rack %.4f deg heading %.4f deg offset %.4f m\n",
                speed,n*1000./30.,a.steer,a.rack,a.yaw,a.offset);
            check(a.steer>last && a.steer<=1.,"hold builds monotonically");
            last=a.steer;
        }
        for(int car=0;car<3;++car)for(int side:{-1,1}) {
            const auto fine=pulse(60,3,speed,0,car,side);
            const auto base=pulse(60,3,speed,1,car,side);
            const auto quick=pulse(60,3,speed,2,car,side);
            check(fine.steer>0. && fine.steer<base.steer && base.steer<quick.steer &&
                  fine.rack<base.rack && base.rack<quick.rack && quick.rack<2.4,
                  "three distinguishable profiles and controlled taps on both sides");
            check((speed>70.?base.rack<.085:base.rack<1.55) && side*base.yaw>0.,
                  "small measured rack and on-track heading correction");
        }
    }
}

void holdAndRelease() {
    for(int mode=0;mode<3;++mode) {
        Drive d;
        d.keyResponse=mode;
        d.reset();
        double prev=0.;
        for(int t=0;t<165;++t){
            d.tick(key(1.));
            check(d.input.steer>0. && d.input.steer>=prev,"positive first step and smooth wind-on");
            prev=d.input.steer;
        }
        check(d.car.steering>.48 && d.input.steer==1. && d.run.clock==0.,
            "all profiles reach stationary lock without starting the lap");
        d.tick(key(-1.));
        check(d.keyHoldSeconds()==Vehicle::dt && d.input.steer<1.,"reverse with fresh clock");
        for(int t=0;t<23;++t)d.tick(key(-1.));
        check(d.input.steer<=0. && d.input.steer>-.25,"reversal unloads before counter-lock");
        d.releaseSteering();
        check(d.keyHoldSeconds()==0. && d.input.steer==0.,"pause cancels keyboard demand");
        d.reset(1);
        check(d.keyResponse==mode && d.keyHoldSeconds()==0.,"profile survives reset");
        d.tick(key(1.));
        d.recover();
        check(d.keyResponse==mode && d.keyHoldSeconds()==0.,"recovery clears input state");
        for(int t=0;t<30;++t) {
            for(int k=0;k<8;++k)d.tick(key(1.));
            check(d.input.steer<.035,"repeated taps never build into a hold");
            d.tick(key(0.));
            check(d.input.steer==0. && d.keyHoldSeconds()==0.,"released short pulse");
        }
    }
}
void devices() {
    for(auto demand:{combineInput({}, {0.,0.,.43}, {}),combineInput({}, {}, {0.,0.,-.17})}) {
        auto a=straight(38.,0),b=straight(38.,2);
        for(int t=0;t<80;++t) {a.tick(demand);b.tick(demand);}
        check(a.car.steering==b.car.steering && a.car.yaw==b.car.yaw && !a.keyHoldSeconds(),
            "stick and rim unaffected by keyboard profile");
        a.tick(key(-1.));
        a.tick(demand);
        const double normalized=a.input.steer;
        a.releaseSteering();
        check(!a.keyHoldSeconds() && a.input.steer==normalized,"release leaves analogue channel alone");
    }
}
}

int main(){
    pulses();
    holdAndRelease();
    devices();
    std::puts("PASS: progressive keys, symmetric taps, rack return, elapsed hold, devices and frame grouping");
}
