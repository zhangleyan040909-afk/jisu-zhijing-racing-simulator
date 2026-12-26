// Offline deterministic drive probe. Build with the game's Sim include path.
// Samples use the same 240 Hz fixed-step steering and tyre code as Drive.
// stdout is the CSV. Any diagnostic goes to stderr, before data are printed.
#include "Drive.h"
#include "Controls.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {
using namespace shsim;
constexpr double degrees=57.29577951308232;
constexpr double ms=Vehicle::dt*1000.;
constexpr int halfSecond=120;
constexpr int settle=96;
static_assert(Vehicle::dt==1./240.,"Check sample boundaries if the tick changes");
constexpr const char* cars[]={"RB20","W15","SF-24"};

struct Row {
    int setup,speed,ticks;
    double water,end=0.,peak=0.,heading=0.,offset=0.;
    int centre=0,yawZero=0;
    void require(bool ok,const char* error) const {
        if(!ok) {
            std::fprintf(stderr,"FAIL %s %d m/s wet %.1f D %d steps: %s\n",
                         cars[setup],speed,water,ticks,error);
            std::exit(EXIT_FAILURE);
        }
    }
    void print() const {
        std::printf("%d,%s,%.1f,%d,%.3f,%.6f,%.6f,%.6f,%.6f,%.3f,%.3f\n",
                    setup,cars[setup],water,speed,ticks*ms,end,peak,heading,offset,centre*ms,yawZero*ms);
    }
};

DriverInput key(double direction) {return combineInput({0.,0.,direction},{},{});}
Drive start(const Row& p) {
    Drive d;
    d.keyResponse=1;
    d.reset(1,p.setup);
    d.place(3840.,0.,p.speed);
    d.wetness=p.water;
    return d;
}
void compare(const Row& p,const Drive& actual,const Drive& expected) {
    const auto& a=actual.car;
    const auto& b=expected.car;
    p.require(a.x==b.x && a.y==b.y && a.yaw==b.yaw && a.yawRate==b.yawRate &&
              a.speed==b.speed && a.steering==b.steering && a.diffTorque==b.diffTorque &&
              a.frontTrailTorque()==b.frontTrailTorque() && actual.road.offset==expected.road.offset,
              "frame grouping changed chassis or steering");
    for(int j=0;j<4;++j) {
        const auto& l=a.wheels[j];
        const auto& r=b.wheels[j];
        p.require(l.angularSpeed==r.angularSpeed && l.relaxedAngle==r.relaxedAngle &&
                  l.relaxedRatio==r.relaxedRatio,"frame grouping changed tyre state");
    }
}
void run(Row& p) {
    auto d=start(p);
    const double yaw=d.car.yaw;
    for(int i=0;i<p.ticks;++i) {
        d.tick(key(1.));
        p.peak=(std::max)(p.peak,d.car.steering*degrees);
    }
    const auto held=d;
    p.end=d.car.steering*degrees;
    for(int i=p.ticks;i<halfSecond;++i) {
        d.tick(key(0.));
        p.peak=(std::max)(p.peak,d.car.steering*degrees);
    }
    p.heading=(d.car.yaw-yaw)*degrees;
    p.offset=d.road.offset;
    const auto measured=d;
    // Allow 400 ms after the longest press to catch delayed rack peaks.
    for(int i=halfSecond;i<halfSecond+settle;++i) {
        d.tick(key(0.));
        p.peak=(std::max)(p.peak,d.car.steering*degrees);
    }
    p.require(p.end>0. && p.peak>=p.end && p.heading>0. && std::isfinite(p.offset),
              "invalid pulse measurements");
    // A separate branch at the exact switch tick, without a neutral frame.
    auto counter=held;
    for(int i=1;i<=halfSecond;++i) {
        counter.tick(key(-1.));
        if(!p.centre && counter.car.steering<=0.)p.centre=i;
        if(!p.yawZero && counter.car.yawRate<=0.)p.yawZero=i;
    }
    p.require(p.centre && p.yawZero,"countersteer failed to cross zero within 500 ms");
    // Every key duration is an exact multiple of a 30 Hz frame.
    for(int hz:{30,60,120}) {
        auto r=start(p);
        const int pressed=p.ticks*hz/240;
        for(int i=0;i<pressed;++i)r.advance(1./hz,key(1.));
        compare(p,r,held);
        auto flip=r;
        for(int i=pressed;i<hz/2;++i)r.advance(1./hz,key(0.));
        compare(p,r,measured);
        for(int i=0;i<hz/2;++i)flip.advance(1./hz,key(-1.));
        compare(p,flip,counter);
    }
}
}

int main() {
    std::vector<Row> rows;
    for(int setup=0;setup<3;++setup)for(double water:{0.,.7})for(int speed:{5,12,30,45,60,75})
        for(int frames:{1,2,3,4,5,6,8,9,12,15}) {
            Row p{setup,speed,frames*8,water};
            run(p);
            rows.push_back(p);
        }
    std::puts("setup,car,wetness,speed_ms,press_ms,end_deg,peak_deg,heading_deg,metres_right,rack_zero_ms,yaw_zero_ms");
    for(const auto& p:rows)p.print();
}
