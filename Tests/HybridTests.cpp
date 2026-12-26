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

void battery() {
    Vehicle boosted,normal;
    normal.speed=boosted.speed=70.;
    const double initial=boosted.ersCharge;
    double delivered=0.;
    for(int i=0;i<240;++i) {
        boosted.step({1,0,0,false,true});
        normal.step({1,0,0});
        check(boosted.ersPower>0. && boosted.ersPower<=120.+1.e-8,"deployment limit");
        delivered+=boosted.ersPower*1000.*Vehicle::dt;
    }
    check(boosted.speed>normal.speed+1. && normal.ersCharge==initial,"assist increases acceleration");
    const double used=(initial-boosted.ersCharge)*boosted.setup.battery;
    check(std::abs(used*.92-delivered)<1.e-5,"motor energy balance");
    const double before=boosted.ersCharge;
    double recovered=0.;
    Vehicle full=boosted;
    full.ersCharge=1.;
    for(int i=0;i<240;++i) {
        boosted.step({0,.30,0,false,true});
        full.step({0,.30,0});
        check(boosted.ersPower<0. && boosted.ersPower>=-120.-1.e-8,"regeneration limit");
        recovered-=boosted.ersPower*1000.*Vehicle::dt;
    }
    check(full.ersCharge==1. && full.ersPower==0.,"no regeneration without headroom");
    check(full.wheels[2].brakeTemp>boosted.wheels[2].brakeTemp &&
          std::abs(boosted.speed-full.speed)<.001,"regenerative blend and brake heating");
    const double gained=(boosted.ersCharge-before)*boosted.setup.battery;
    check(std::abs(gained-.73*recovered)<1.e-5,"charge balance");
    std::printf("1 s assisted: %.2f kJ from battery, 1 s braking: %.2f kJ recovered\n",
                used*.001,gained*.001);
    boosted.ersCharge=1.e-6;
    boosted.step({1,0,0,false,true});
    check(boosted.ersCharge<1.e-12 && boosted.ersPower<1.,"last partial discharge");
    boosted.step({1,0,0,false,true});
    check(boosted.ersPower<1.e-8,"no assist on empty battery");
    boosted.ersCharge=1.-1.e-6;
    boosted.step({0,.3,0});
    check(boosted.ersCharge>1.-1.e-12 && boosted.ersPower> -2.,"last partial charge");
    Vehicle stopped;
    stopped.step({0,1,0});
    check(stopped.ersCharge==initial && stopped.ersPower==0.,"no energy at rest");
}

void wing() {
    Drive d;
    auto prepare=[&d](double station, double offset=0.) {
        d.reset();
        d.wetness=0.;
        d.place(station,offset,70);
        d.running=true;
        d.drsRequest=true;
        d.input.throttle=1.;
    };
    prepare(3960);
    Drive closed=d;
    closed.drsRequest=false;
    for(int i=0;i<240;++i) {
        closed.tick({1,0,0});
        d.tick({1,0,0});
    }
    check(d.drsAvailable && closed.drsAvailable && !closed.car.drsOpen && d.car.drsOpen,
          "manual back straight DRS");
    check(d.car.downforce<closed.car.downforce && d.car.speed>closed.car.speed+.4,
          "rear wing trades downforce for speed");
    d.tick({0,.1,0});
    check(!d.car.drsOpen && !d.drsAvailable,"brake closes rear wing");
    prepare(5410);
    for(int i=0;i<180;++i)d.tick({1,0,0});
    check(d.road.s<100. && d.car.drsOpen,"zone spans finish line");
    prepare(354.9);
    d.tick({1,0,0});
    check(!d.car.drsOpen,"end of zone");
    prepare(3900);
    d.wetness=.7;
    d.tick({1,0,0});
    check(!d.car.drsOpen && !d.drsAvailable,"wet DRS inhibit");
    prepare(3100);
    d.tick({1,0,0});
    check(!d.car.drsOpen,"no DRS outside zone");
    prepare(5350,14.);
    d.boost=true;
    d.tick({1,0,0});
    check(!d.car.drsOpen && d.car.ersPower==0.,"pit lane power inhibits");
    prepare(3960);
    d.limiter=d.boost=true;
    d.tick({1,0,0});
    check(!d.car.drsOpen && d.car.ersPower==0.,"limiter inhibits both assists");
    d.reset();
    check(!d.boost && !d.drsRequest && !d.drsAvailable,"restart clears assists");
}

void frameGrouping() {
    Drive a;
    a.reset();
    a.place(3890,0.,65.);
    a.boost=a.drsRequest=true;
    Drive b=a;
    for(int i=0;i<30;++i)a.advance(1./30.,{1,0,0});
    for(int i=0;i<144;++i)b.advance(1./144.,{1,0,0});
    check(a.car.ersCharge<.7 && a.car.ersCharge==b.car.ersCharge && a.car.x==b.car.x &&
          a.car.wheels[2].compression==b.car.wheels[2].compression &&
          a.car.wheels[2].tyreTemp==b.car.wheels[2].tyreTemp &&
          a.car.wheels[2].pressure==b.car.wheels[2].pressure &&
          a.car.wheels[2].wear==b.car.wheels[2].wear,"30/144 Hz replay");
}
} // namespace

int main() {
    battery();
    wing();
    frameGrouping();
    std::puts("PASS: energy balance, active wing, inhibits, replay");
}
