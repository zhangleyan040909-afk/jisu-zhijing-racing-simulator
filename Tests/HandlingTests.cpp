#include "../Source/Shanghai/Sim/Drive.h"
#include "../Source/Shanghai/Sim/Controls.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;
constexpr double deg=57.295779513;

void check(bool ok, const char* why) {
    if(!ok) {
        std::fprintf(stderr,"FAIL: %s\n",why);
        std::exit(1);
    }
}

Drive straight(double speed, int chassis=0) {
    Drive d;
    d.reset(0,chassis);
    d.place(3840,0,speed);
    d.running=true;
    return d;
}

DriverInput keys(double steer,double brake=0.) {
    return combineInput({0,brake,steer},{},{});
}

void pulse(double speed) {
    auto d=straight(speed);
    const double yaw=d.car.yaw;
    double peak=0;
    for(int i=0;i<120;++i) {
        d.tick(keys(i<24 ? 1. : 0.));
        peak=(std::max)(peak,d.car.steering*deg);
    }
    const double heading=(d.car.yaw-yaw)*deg;
    auto r=straight(speed);
    for(int i=0;i<72;++i)r.tick(keys(1));
    int counter=0;
    while(r.car.steering>0 && counter<120) {r.tick(keys(-1));++counter;}
    check(heading>0. && std::abs(d.car.steering)<.0001,"a tap turns then unwinds");
    check(counter>5 && counter<=48,"reverse crosses centre within 200ms");
    if(speed>70.)check(heading>.035 && heading<.14 && peak<.10,"small high-speed correction");
    else check(heading>.20 && heading<.6 && peak>.8 && peak<1.8 && r.keyHoldSeconds()>0.,
               "gentle low-speed tap and active countersteer");
    std::printf("%.0f m/s 100ms tap: peak %.3f deg, heading at 500ms %.3f deg, reversal %.1f ms\n",
        speed,peak,heading,1000*Vehicle::dt*counter);
}

void profiles(){
    double response[3]={};
    double stops[3]={};
    for(int s=0;s<3;++s) {
        auto d=straight(45,s);
        for(int i=0;i<84;++i)d.tick(combineInput({}, {.1,0,.65}, {}));
        auto b=straight(64,s);
        double distance=0.;
        for (int i=0;i<2400 && b.car.speed>0;++i) {
            const double x=b.car.x,y=b.car.y;
            b.tick(keys(0,1));
            distance+=std::hypot(x-b.car.x,y-b.car.y);
        }
        std::printf("setup %d pad yaw response at 350ms %.3f deg/s, key stop %.2f m\n",
                    s,d.car.yawRate*deg,distance);
        response[s]=d.car.yawRate*deg;
        stops[s]=distance;
        check(b.car.speed==0. && distance>65. && distance<100. && std::abs(b.road.offset)<1.,
              "straight dry stop");
    }
    check(response[0]>response[2]+.8 && response[2]>response[1]+.8,"distinct turn-in");
    check(stops[2]+1.<stops[0] && stops[0]+1.<stops[1],"aero-sensitive braking");
}

void rack() {
    Drive d;
    d.reset();
    for(int i=0;i<100;++i)d.tick(keys(1));
    check(d.run.clock==0. && !d.running && d.car.speed==0. && d.car.steering>.45,
          "stationary steering without starting lap");
    check(d.car.roadWheelAngle(1)>d.car.steering && d.car.roadWheelAngle(0)<d.car.steering &&
          d.car.roadWheelAngle(2)==0. && d.car.roadWheelAngle(3)==0.,
          "inner / outer angles and fixed rear wheels");
    const double right=d.car.roadWheelAngle(1);
    d.car.steering=-d.car.steering;
    check(std::abs(d.car.roadWheelAngle(0)+right)<1.e-9,"mirror symmetry of road wheels");
    const auto rim=combineInput({}, {}, {0,0,.5});
    const auto stick=combineInput({}, {0,0,.5}, {});
    Vehicle slow,fast,pad;
    slow.speed=8.; fast.speed=pad.speed=75.;
    for(int i=0;i<120;++i) {
        slow.advanceRack(rim);
        fast.advanceRack(rim);
        pad.advanceRack(stick);
    }
    check(slow.steering==fast.steering && fast.steering>.23 && pad.steering<.025,
          "physical steering ratio independent of speed; pad uses low gain");
    auto v=straight(65.);
    for(int i=0;i<12;++i)v.tick(keys(1.));
    const double angle=v.car.steering;
    v.tick(combineInput({},{},{0,0,-.06}));
    check(v.car.steering<angle && std::abs(v.car.steering-angle)<=4.8*Vehicle::dt,
          "device handoff cannot snap rack");
    for(int i=0;i<60;++i)v.tick(combineInput({},{},{}));
    check(std::abs(v.car.steering)<1.e-6,"released physical wheel unwinds");
}

void braking() {
    auto k=straight(45.),p=k;
    for(int i=0;i<12;++i) {
        k.tick(keys(0.,1.));
        p.tick(combineInput({},{0,1.,0},{}));
    }
    check(k.input.brake>.25 && k.input.brake<.45 && p.input.brake==1.,"separate brake ramps");
    for(int i=0;i<30;++i) {
        k.tick(keys(0.,1.));
        p.tick(combineInput({},{0,1.,0},{}));
    }
    int keyFrames=0, padFrames=0;
    while(k.input.brake>0. && keyFrames<120){k.tick(keys(0.));++keyFrames;}
    while(p.input.brake>0. && padFrames<120){p.tick(keys(0.));++padFrames;}
    check(padFrames<=12 && keyFrames<=25 && keyFrames>padFrames,"release and trail braking");
    std::printf("Brake release key %.1f ms, trigger %.1f ms\n",
                keyFrames*Vehicle::dt*1000.,padFrames*Vehicle::dt*1000.);
}

void contactAndTorque() {
    double last=0.;
    for(int i=0;i<=480;++i) {
        const double ratio=i*.01;
        const double force=ratio*WheelState::forceScale(ratio,ratio);
        check(force>=0. && force<=1.+1.e-9 && std::abs(force-last)<.011,
              "continuous friction budget");
        if(i<=128)check(force>=last-1.e-9,"rising side force before peak");
        else check(force<=last+1.e-9,"progressive loss beyond peak");
        last=force;
    }
    check(last<.90 && last>.8,"sliding tyre has finite residual grip");
    Vehicle right,left;
    right.speed=left.speed=43;
    for(int i=0;i<80;++i) {
        right.step({.10,0,.46});
        left.step({.10,0,-.46});
    }
    const double moment=right.frontTrailTorque();
    check(moment<-5. && std::abs(left.frontTrailTorque()+moment)<1.e-7,"self-aligning sign");
    right.speed=0;
    check(right.frontTrailTorque()==0.,"no trail feedback at rest");
    std::printf("Front axle estimated trail moment %.2f N m\n",moment);
}

Drive replay(int fps) {
    auto d=straight(48.);
    d.wetness=.35;
    for(int frame=0;frame<fps;++frame) {
        const int phase=frame*10/fps;
        const auto command=phase<2 ? keys(.0,1.) :
            phase==2 ? keys(-1.) : phase==3 ? keys(1.) :
            phase<7 ? combineInput({},{.40,.12,.28},{}) :
            combineInput({},{},{.35,0.,-.044});
        d.advance(1./fps,command);
    }
    return d;
}
}

int main(){
    pulse(12);
    pulse(75);
    profiles();
    rack();
    braking();
    contactAndTorque();
    const auto a=replay(30),b=replay(60),c=replay(120);
    check(a.car.x==b.car.x && b.car.x==c.car.x && a.car.y==b.car.y && b.car.y==c.car.y &&
          a.car.steering==b.car.steering && b.car.steering==c.car.steering &&
          a.car.frontTrailTorque()==b.car.frontTrailTorque() &&
          b.car.frontTrailTorque()==c.car.frontTrailTorque(),"30/60/120 Hz device replay");
    std::puts("PASS: key, trigger, physical rim, progressive side force and fixed-step device replay");
}
