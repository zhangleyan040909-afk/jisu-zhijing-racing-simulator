#include "../Source/Shanghai/Sim/Drive.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;

void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr,"FAIL: %s\n",what);
        std::exit(1);
    }
}

void springsAndAero() {
    Vehicle car;
    GroundForces oneWheel;
    oneWheel.bump[0]=.025;
    car.step({},1.,oneWheel);
    check(car.wheels[0].compression>.015 && car.wheels[0].load>car.wheels[1].load,
          "local bump loads one spring first");
    for (int i=0;i<240;++i) {
        car.step({});
        double normal=0.;
        for (const auto& wheel:car.wheels) {
            normal+=wheel.load;
            check(wheel.load>=0. && wheel.compression>=-.023 && wheel.compression<=.042,
                  "suspension bounds");
        }
        check(std::abs(normal-car.setup.mass*9.81-car.downforce)<1.e-6,"total reaction");
    }
    check(std::abs(car.wheels[0].compression)<1.e-6,"damper settles after bump");
    Drive d;
    d.reset();
    d.place(0,0,70);
    const auto flat=contactAt(d.track,d.car);
    for(int i=0;i<100;++i)d.car.step({0,.4,0});
    const auto braking=contactAt(d.track,d.car);
    check(braking.z<flat.z && braking.pitch<flat.pitch && braking.wheelZ==flat.wheelZ,
          "dive under braking without moving the contact patches vertically");
    check(d.car.floorHeight<d.car.setup.staticFloor,"speed compresses suspension");

    auto lift=[](double clearance) {
        Vehicle test;
        test.speed=70;
        test.setup.staticFloor=clearance;
        test.step({});
        return test.downforce;
    };
    check(lift(.019)>lift(.044) && lift(.019)>lift(.006),"floor window and inlet choking");
    std::printf("Dive %.2f mm, pitch %.3f deg, floor %.1f mm\n",
        -braking.z*1000.,braking.pitch*57.29578,d.car.floorHeight*1000.);
}

void temperatures() {
    Vehicle moving;
    moving.speed=75;
    const auto initial=moving.wheels[0];
    for(int i=0;i<230;++i)moving.step({0,.42,.15});
    const auto hot=moving.wheels[0];
    check(hot.brakeTemp>initial.brakeTemp+80 && hot.tyreTemp>initial.tyreTemp,
          "braking work heats brakes and tread");
    check(hot.brakeTemp>moving.wheels[2].brakeTemp && hot.pressure>initial.pressure
          && hot.wear>0. && hot.wear!=moving.wheels[1].wear,"independent corner conditions");
    moving.speed=moving.lateralSpeed=moving.yawRate=0;
    for(int i=0;i<240*20;++i)moving.step({});
    check(moving.wheels[0].brakeTemp<hot.brakeTemp && moving.wheels[0].tyreTemp<hot.tyreTemp,
          "brakes and tyres cool at a standstill");
    check(moving.wheels[0].wear==hot.wear,"parked tyre wear");
    WheelState w;
    w.tyreTemp=95;
    w.pressure=24;
    const double best=w.tyreGrip(1);
    w.wear=.95;
    check(w.tyreGrip(1)<best,"worn tyre grip");
    w.wear=0;
    w.pressure=29;
    check(w.tyreGrip(1)<best,"tyre inflation grip");
    w.pressure=24;
    w.tyreTemp=135;
    check(w.tyreGrip(1)<best,"overheated tyre grip");
    w.brakeTemp=1100;
    check(w.brakeEfficiency()<.9,"overheated brake fade");

    Vehicle soft,hard;
    soft.fitTyres(0);
    hard.fitTyres(2);
    soft.speed=hard.speed=50;
    for(int i=0;i<1200;++i) {
        soft.step({.15,0,0});
        hard.step({.15,0,0});
    }
    check(soft.wheels[0].wear>hard.wheels[0].wear*1.7,"compound wear rates");
    std::printf("FL after braking %.1f C disc, %.1f C tyre, %.2f psi\n",
                hot.brakeTemp,hot.tyreTemp,hot.pressure);
}

void wetAndDry() {
    auto stop=[](double water) {
        GroundForces ground;
        ground.wetness=water;
        Vehicle car;
        car.speed=64;
        for(int i=0;i<2400 && car.speed>0.;++i)car.step({0,1,0},1.,ground);
        check(car.speed==0,"wet/dry brake to rest");
        return car.x;
    };
    const double dry=stop(0.),damp=stop(.45),wet=stop(1.);
    check(damp>dry*1.1 && wet>damp*1.1,"water increases stopping distance");
    Drive d;
    d.wetness=1.;
    d.reset();
    d.place(560,surfaceAt(560).halfWidth-.25,40);
    const auto a=contactAt(d.track,d.car,0.);
    const auto b=contactAt(d.track,d.car,d.wetness);
    check(b.forces.friction[1]<a.forces.friction[1] && b.forces.bump[1]>.02,
          "wet painted kerb relief and traction");
    d.reset();
    check(d.wetness==1.,"restart keeps weather");
    std::printf("64 m/s stopping distance %.1f m dry, %.1f m damp, %.1f m wet\n",dry,damp,wet);
}

void stopAndRecovery() {
    Drive d;
    d.reset(2);
    d.car.ersCharge=.23;
    d.car.wheels[0].wear=.65;
    d.car.wheels[1].brakeTemp=600;
    d.advance(.1,{1,0,0});
    const auto old=d.car;
    d.recover();
    check(d.car.ersCharge==old.ersCharge && d.car.wheels[0].wear==old.wheels[0].wear &&
          d.car.wheels[1].brakeTemp==old.wheels[1].brakeTemp,"no free service from recovery");
    while(d.road.s<5334 && d.run.clock<15)d.tick({1,0,0});
    for(int i=0;i<1800 && !d.run.stops;++i)d.tick({0,1,0});
    check(d.run.stops==1 && d.car.compound==0 && d.run.wear==0. && d.run.temperature==72.,
          "fresh tyres after service");
    for(const auto& wheel:d.car.wheels)
        check(wheel.tyreTemp==72. && wheel.wear==0. && wheel.pressure==22.,"fresh corner");
    check(d.car.wheels[1].brakeTemp>300. && d.car.ersCharge<.30,"pit stop does not reset brakes or battery");
}
} // namespace

int main() {
    springsAndAero();
    temperatures();
    wetAndDry();
    stopAndRecovery();
    std::puts("PASS: sprung contact, per-corner thermal dynamics, water, pit service");
}
