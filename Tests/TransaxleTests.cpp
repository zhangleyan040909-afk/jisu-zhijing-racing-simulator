#include "Drive.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;
void check(bool condition,const char* message) {
    if(!condition){std::fprintf(stderr,"Transaxle: %s\n",message);std::exit(1);}
}

void acceleration(int team) {
    Drive d;
    d.reset(1,team);
    d.place(0.);
    auto& car=d.car;
    int prev=1,changes=0;
    double maxRpm=0.;
    for(int tick=0;tick<35*240;++tick) {
        car.step({1.});
        if(car.gear!=prev) {
            check(car.gear==prev+1 && car.gearbox.remaining>0 &&
                  car.gearbox.pull==0.,"ordered upshift and torque gap");
            ++changes;
            prev=car.gear;
        }
        check(car.rpm>=4100. && car.rpm<14500. && car.gearbox.pull>=0.,"rpm and torque limits");
        maxRpm=(std::max)(maxRpm,car.rpm);
    }
    check(changes==7 && car.speed>85. && car.speed<100.,"automatic has eight working ratios");
    std::printf("Team %d auto %.2f km/h peak %.0f rpm, seven upshifts\n",team,car.speed*3.6,maxRpm);
    for(int tick=0;tick<240*8;++tick)car.step({0.,1.});
    check(car.gear==1 && car.speed==0. && car.gearbox.clutch==0.,"anti-stall release and first gear");
}

void manual() {
    Drive d;
    d.reset(1);
    check(!d.shift(1),"automatic mode");
    d.manualShift=true;
    d.reset(1);
    d.place(3790.,-2.,45.);
    check(d.car.gear==3 && !d.shift(-1) && !d.shift(2),"reject unsafe overrev and invalid input");
    d.input.throttle=1.;
    d.tick({1.});
    auto low=d,high=d;
    check(high.shift(1) && !high.shift(1),"one discrete shift per clutch cycle");
    const double before=high.car.rpm;
    high.tick({1.});
    check(high.car.gearbox.pull==0. && high.car.rpm<before,"cut and rev drop");
    for(int i=0;i<Transaxle::changeTicks+1;++i)high.tick({1.});
    check(high.car.gearbox.pull>8500. && high.car.gearbox.remaining==0 &&
          high.shift(-1),"reapply torque and legal downshift");
    const double under=high.car.rpm;
    high.tick({});
    check(high.car.rpm>under,"downshift rev matching");

    // Compare two ratios at the same initial speed, with and without throttle.
    high=d;
    high.car.gear=6;
    for(int tick=0;tick<72;++tick){low.tick({1.});high.tick({1.});}
    std::printf("3rd and 6th after 0.3 s at full throttle %.2f %.2f m/s\n",low.car.speed,high.car.speed);
    check(low.car.gear==3 && high.car.gear==6 && low.car.speed>high.car.speed+.3,
          "gear selection changes acceleration");
    high=low=d;
    high.car.gear=6;
    low.input.throttle=high.input.throttle=0.;
    for(int tick=0;tick<120;++tick){low.tick({});high.tick({});}
    check(low.car.speed<high.car.speed-.10 && low.car.gearbox.overrun>high.car.gearbox.overrun &&
          low.car.ersPower==0.,"lower gear has greater engine braking without phantom regeneration");
    std::printf("45 m/s lift in 3rd vs 6th %.1f/%.1f N, speed difference after .5s %.2f m/s\n",
        low.car.gearbox.overrun,high.car.gearbox.overrun,high.car.speed-low.car.speed);

    Vehicle held;
    DriverInput cmd{1.};
    cmd.manualShift=true;
    for(int i=0;i<2400;++i)held.step(cmd);
    check(held.gear==1 && held.speed>25. && held.speed<31. &&
          held.rpm>13000. && held.rpm<=14500.,"first gear rev limiter");
}

void grouped() {
    Drive d;
    d.manualShift=true;
    d.reset(1);
    d.place(3870.,0.,25.);
    auto copy=d;
    for(int shift=0;shift<3;++shift){
        check(d.shift(1) && copy.shift(1),"manual paddle");
        for(int i=0;i<30;++i)d.advance(1./30.,{1.});
        for(int i=0;i<144;++i)copy.advance(1./144.,{1.});
    }
    check(d.car.gear==copy.car.gear && d.car.rpm==copy.car.rpm &&
          d.car.speed==copy.car.speed && d.car.x==copy.car.x,"30/144 Hz shift replay");
}
}

int main() {
    for(int team=0;team<3;++team)acceleration(team);
    manual();
    grouped();
}
