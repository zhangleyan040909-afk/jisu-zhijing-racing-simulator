#include "../Source/Shanghai/Sim/Drive.h"
#include "../Source/Shanghai/Sim/Controls.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;
void require(bool ok,const char* reason) {
    if(!ok){std::fprintf(stderr,"FAIL: %s\n",reason);std::exit(1);}
}

double stop(int compound,double wetness) {
    GroundForces road;
    road.wetness=wetness;
    Vehicle v;
    v.fitTyres(compound);
    v.speed=64.;
    for(int i=0;i<2400 && v.speed>0.;++i)v.step({0,1,0},1.,road);
    require(v.speed==0. && v.x>60. && v.x<180.,"bounded stop");
    return v.x;
}

void water() {
    for(double film:{0.,.45,1.}) {
        const double slick=stop(1,film),inter=stop(3,film),wet=stop(4,film);
        std::printf("water %.2f dry tyre %.2f inter %.2f wet %.2f m\n",film,slick,inter,wet);
        require(film==0. ? slick<inter && inter<wet :
            film==1. ? wet<inter && inter<slick : inter<wet && inter<slick,
            "compound crossover with road water");
    }
    WheelState hot,dry,wet;
    hot.load=dry.load=wet.load=3000.;
    for(int i=0;i<240*40;++i){
        hot.heat(0.,0.,60.,0.,4,Vehicle::dt);
        dry.heat(0.,0.,60.,0.,1,Vehicle::dt);
        wet.heat(0.,0.,60.,1.,4,Vehicle::dt);
    }
    require(hot.tyreTemp>dry.tyreTemp && hot.wear>2.*dry.wear &&
            hot.wear>2.*wet.wear && hot.tyreGrip(4)<wet.tyreGrip(4),"wet tread overheats on dry track");
}

void service() {
    for(int kind:{3,4}) {
        Drive d;
        d.reset(2);
        for(int i=0;i<kind;++i)d.run.cycleTyre(true);
        require(d.run.selected==kind,"all weather selection");
        while(d.road.s<5334 && d.run.clock<15)d.tick({1.,0.,0.});
        for(int i=0;i<1800 && !d.run.stops;++i) {
            if(d.run.servicing())d.run.cycleTyre(true);
            d.tick({0.,1.,0.});
        }
        require(d.run.stops==1 && !d.run.speeding && d.car.compound==kind &&
                d.run.compound==kind && d.run.selected==kind,"pit service freezes rain selection");
        for(const auto& w:d.car.wheels)
            require(w.wear==0. && w.slipRatio==0. && w.angularSpeed==0.,"new tyre and stationary hub");
    }
    Session session;
    for(int i=0;i<TyreSpec::count;++i)session.cycleTyre(true);
    require(session.selected==1,"compound wrap");
}

void rolling() {
    Vehicle v;
    v.speed=50.;
    GroundForces mixed;
    mixed.friction[0]=.21;
    for(int i=0;i<43;i++)v.step({0.,.38,0.},1.,mixed);
    std::printf("split grip after 179 ms FL %.2f FR %.2f rad/s, slip %.3f / %.3f\n",
        v.wheels[0].angularSpeed,v.wheels[1].angularSpeed,v.wheels[0].slipRatio,v.wheels[1].slipRatio);
    require(v.wheels[0].angularSpeed==0. && v.wheels[0].brakeLock>.95 &&
            v.wheels[1].angularSpeed>80. && v.wheels[1].brakeLock<.3,"one wheel locks on split grip");
    const double locked=v.wheels[0].rollingAngle;
    v.step({0.,.38,0.},1.,mixed);
    require(locked==v.wheels[0].rollingAngle,"locked tread stops rotating");
    v.step({});
    require(v.wheels[0].angularSpeed>0. && v.wheels[0].slipRatio<-.5,"release conserves spin inertia");
    for(int i=0;i<90;i++)v.step({});
    require(std::abs(v.wheels[0].slipRatio)<.05,"released wheel catches up");
    v=Vehicle{};
    for(int i=0;i<180;i++)v.step({1.,0.,0.});
    require(v.wheels[2].slipRatio>.02 && v.wheels[2].angularSpeed>v.wheels[0].angularSpeed,
            "driven rear wheels spin faster on launch");
    Vehicle normal,low;
    low.setup.staticFloor=.009;
    normal.speed=low.speed=36.;
    normal.step({});low.step({});
    require(low.floorContact>0. && low.floorDrag>0. && normal.floorContact==0. && low.speed<normal.speed,
            "skid block contact produces drag");
}

void trail() {
    Drive k;
    k.reset();
    k.place(3840.,0.,45.);
    k.running=true;
    auto analog=k;
    for(int i=0;i<95;++i) {
        k.tick(combineInput({0.,1.,1.},{},{}));
        analog.tick(combineInput({0.,0.,1.},{0.,1.,0.},{}));
    }
    std::printf("turning brake key %.3f / analogue %.3f, yaw %.3f / %.3f\n",
        k.input.brake,analog.input.brake,k.car.yawRate,analog.car.yawRate);
    require(k.input.brake<.5 && analog.input.brake==1. && k.car.yawRate>analog.car.yawRate,
            "keyboard eases braking into steering, analogue retains full range");
    for(double film:{0.,.7}) {
        k.place(3840.,0.,70.);
        k.wetness=film;
        for(int i=0;i<140;++i)k.tick(combineInput({0.,1.,1.},{},{}));
        require(k.car.yawRate>.1 && k.car.yawRate<.65 && std::abs(k.car.lateralSpeed)<4. &&
                k.car.wheels[1].brakeLock<.15 && k.car.speed<65.,"held keyboard trail brake remains steerable");
    }
}

Vehicle replay(int hz) {
    Drive d;
    d.reset();
    d.place(3840.,0.,52.);
    d.running=true;
    d.car.fitTyres(3);
    d.run.compound=3;
    d.wetness=.43;
    for(int i=0;i<hz;++i)
        d.advance(1./hz, i<hz/2 ? DriverInput{0.,.5,.1} : DriverInput{.9,0.,-.3});
    return d.car;
}
}

int main() {
    rolling();
    water();
    service();
    trail();
    const auto a=replay(30),b=replay(120);
    for(int i=0;i<4;++i)require(a.wheels[i].angularSpeed==b.wheels[i].angularSpeed &&
        a.wheels[i].slipRatio==b.wheels[i].slipRatio && a.wheels[i].rollingAngle==b.wheels[i].rollingAngle,
        "identical wheel history under frame grouping");
    std::puts("PASS: independent wheel speed, slip, floor, wet tyre service, trail braking and replay");
}
