#include "Drive.h"
#include "Controls.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;
void check(bool ok,const char* why) {
    if(ok)return;
    std::fprintf(stderr,"FAIL assistance: %s\n",why);
    std::exit(1);
}

void calibration() {
    double throttle[3]{},brake[3]{},gasAxis=0.,brakeAxis=0.;
    for(int mode=0;mode<=2;++mode) {
        Drive d;
        d.pedalMode=mode;
        d.reset(1);
        d.place(3900.,0.,54.);
        auto other=d,axis=d,slow=d;
        for(int i=0;i<12;++i) {
            d.tick(combineInput({1.,0.,0.},{},{}));
            other.tick(combineInput({0.,1.,0.},{},{}));
            axis.tick(combineInput({},{.74},{}));
            slow.tick(combineInput({},{},{0.,.74}));
        }
        throttle[mode]=d.input.throttle;
        brake[mode]=other.input.brake;
        if(!mode){gasAxis=axis.input.throttle;brakeAxis=slow.input.brake;}
        check(gasAxis==axis.input.throttle && brakeAxis==slow.input.brake,"digital profile isolated");
        std::printf("keyboard mode %d, W/S at 50 ms %.4f / %.4f\n",mode,throttle[mode],brake[mode]);
    }
    check(throttle[0]>throttle[1] && throttle[1]>throttle[2],"independent W slew");
    check(brake[0]>brake[1] && brake[1]>brake[2],"independent S slew");
    check(std::abs(throttle[1]-.155)<1.e-7 && std::abs(brake[1]-.34)<1.e-7,"stock slew");
}

void runs(double water) {
    double lock[3]{},spin[3]{},dist[3]{},pressure[3]{},torque[3]{};
    for(int level=0;level<3;++level) {
        Drive d;
        d.wetness=water;
        d.brakeAssist=d.tractionAssist=level;
        d.reset(1);
        Drive launch=d;
        d.place(3830.,0.,54.);
        launch.place(3830.,0.,16.);
        pressure[level]=torque[level]=1.;
        for(int i=0;i<2400 && d.car.speed>0.;++i) {
            d.tick(combineInput({},{},{0.,1.}));
            if(d.car.speed<5.)continue;
            for(int k=0;k<4;++k) {
                const auto& w=d.car.wheels[k];
                lock[level]+=std::clamp(-w.slipRatio,0.,1.)*Vehicle::dt;
                pressure[level]=(std::min)(pressure[level],d.car.brakeValve[k]);
            }
        }
        check(d.car.speed==0. && d.input.brake==1.,"full driver brake to rest");
        dist[level]=d.road.s-3830.;
        for(int i=0;i<360;++i) {
            launch.tick(combineInput({},{1.},{}));
            for(int k=2;k<4;++k)spin[level]+=std::clamp(launch.car.wheels[k].slipRatio,0.,1.)*Vehicle::dt;
            torque[level]=(std::min)(torque[level],launch.car.tractionValve);
        }
        std::printf("water %.2f level %d stop %.2f m total brake slip %.4f drive slip %.4f min ABS %.3f TC %.3f\n",
              water,level,dist[level],lock[level],spin[level],pressure[level],torque[level]);
    }
    check(pressure[0]==1. && torque[0]==1.,"stock valves open");
    check(lock[2]<lock[1] && lock[1]<.35*lock[0],"brake slip levels");
    check(dist[1]<dist[0] && dist[2]<dist[0],"locked tyre stopping distance");
    check(spin[2]<spin[1] && spin[1]<spin[0] && torque[1]<1. && torque[2]<torque[1],"rear spin levels");
}

void independentAndRepeatable() {
    Drive d;
    d.brakeAssist=d.tractionAssist=2;
    d.reset(1);
    d.place(4120.,0.,50.);
    d.tick({});
    d.car.wheels[0].slipRatio=-.43;
    d.tick(combineInput({},{},{0.,1.}));
    check(d.car.brakeValve[0]<1. && d.car.brakeValve[1]==1.,"independent wheel release");
    d.car.wheels[2].load=0.;
    d.car.wheels[2].slipRatio=.62;
    d.car.wheels[3].slipRatio=0.;
    d.tick(combineInput({1.},{},{}));
    check(d.car.tractionValve==1.,"ignore airborne spin");
    d.reset(1);
    d.wetness=.76;
    d.pedalMode=2;
    Drive copy=d;
    for(const auto& in:{combineInput({1.},{},{}),combineInput({},{},{0.,1.})}) {
        for(int i=0;i<30;++i)d.advance(1./30.,in);
        for(int i=0;i<144;++i)copy.advance(1./144.,in);
    }
    check(copy.car.x==d.car.x && copy.car.speed==d.car.speed && d.car.brakeValve==copy.car.brakeValve &&
          d.car.tractionValve==copy.car.tractionValve,"fixed-step 30 and 144 Hz");
}
}
int main() {
    calibration();
    runs(0.);
    runs(.75);
    runs(1.);
    independentAndRepeatable();
    std::puts("PASS three keyboard profiles, split ABS, driven-wheel traction and deterministic replay");
}
