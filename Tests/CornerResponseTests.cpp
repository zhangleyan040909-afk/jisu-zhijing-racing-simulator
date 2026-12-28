#include "Drive.h"
#include <cassert>
#include <cstdio>
using namespace shsim;
int main(){
    int count=0;
    for(int u=-4;u<=100;u+=2)for(int v=-12;v<=12;++v)for(int w=-18;w<=18;++w) {
        const auto f=Crossflow::at(u,v*.31,w*.18);
        assert(f.lateral*v*.31+f.moment*w*.18<=1.e-9);
        ++count;
    }
    assert(Crossflow::at(70.,0.,1.).moment<0.);
    Vehicle car;
    car.speed=37.;
    for(double side:{-1.,1.}){
        for(auto& tyre:car.wheels){
            tyre.load=4100.; tyre.relaxedAngle=-side*.155;tyre.utilization=.99;
        }
        car.yawRate=.93*side;
        auto push=CornerResponse::read(car,side);
        auto recover=CornerResponse::read(car,-side);
        assert(push.wind<.65 && push.catchRate==1.);
        assert(recover.wind==1. && recover.catchRate>1.5);
        assert(CornerResponse::read(car,0.).catchRate==1.);
        for(auto& t:car.wheels)t.load=0.;
        assert(CornerResponse::read(car,side).wind==1. && CornerResponse::read(car,-side).catchRate==1.);
    }
    // Exercise the public controls and fixed-step integrator. Keep the
    // steering demand identical; the grip aid should only slow further lock.
    auto held=[](bool aid,bool oversteer,bool slide){
        Drive d;
        d.reset(0,0);
        d.place(3840.,0.,37.);
        d.running=true;
        d.keyAssist=aid;
        DriverInput key;
        key.steeringSource=SteeringSource::Keys;
        key.steer=1.;
        for(int k=0;k<40;++k){
            for(int wheel=0;wheel<4;++wheel){
                auto& t=d.car.wheels[wheel];
                t.load=3100.;
                t.utilization=slide?.99:.42;
                t.relaxedAngle=oversteer?(wheel>1?.18:0.):(wheel<2?-.18:0.);
            }
            d.car.yawRate=oversteer?-.85:0.;
            d.car.speed=37.;
            d.tick(key);
        }
        return d.input.steer;
    };
    const double plain=held(false,false,true);
    const double scrub=held(true,false,true);
    const double free=held(true,false,false);
    const double recovery=held(true,true,true);
    assert(scrub>0. && scrub<.70*plain && free==plain && recovery>1.35*plain);
    std::printf("40 ticks normalized steering: normal %.4f, front scrub %.4f, rear catch %.4f\n",plain,scrub,recovery);
    std::printf("PASS %d dissipative crossflow states and both loaded and unloaded steering responses\n",count);
}
