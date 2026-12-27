#include "Drive.h"
#include "Controls.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;
void check(bool ok,const char* what) {
    if(!ok){std::fprintf(stderr,"Floor failed: %s\n",what);std::exit(1);}
}

void rig(int setup) {
    Drive d;
    d.reset(1,setup);
    auto& v=d.car;
    const auto& cfg=v.setup;
    for(int n=1;n<=1500;++n) {
        const double rate=.001*n;
        check(cfg.damping(rate)>cfg.damping(rate-.001) &&
              cfg.damping(-rate)<cfg.damping(.001-rate),"monotone damper force");
        check(-cfg.damping(-rate)>cfg.damping(rate) && cfg.damping(rate)>0.,
              "rebound stronger, both dissipative");
    }
    check(cfg.damping(.8)<8.*cfg.damping(.1),"digressive compression damping");
    v.speed=60.;
    v.body.heave=.014;
    // Last-bit differences in left/right products can survive subtraction
    // with contracted multiplies. Apply the same N m bound as the mirror test.
    const double level=v.groundEffect({});
    std::printf("setup %d neutral roll torque %.12g N m\n",setup,level);
    check(std::abs(level)<1.e-10,"level car has no aero roll couple");
    const double neutral=v.downforce;
    auto fraction=[&](){return v.frontDownforce/v.downforce;};
    check(std::abs(fraction()-cfg.frontAeroShare)<1.e-12,"level aero split");
    v.body.dive=.003;
    v.groundEffect({});
    const double forward=fraction();
    v.body.dive=-.003;
    v.groundEffect({});
    check(forward>cfg.frontAeroShare && fraction()<cfg.frontAeroShare,"moving pressure centre");
    const double rearward=fraction();
    const double closed=v.downforce, front=v.frontDownforce;
    v.drsOpen=true;
    v.groundEffect({});
    check(std::abs(v.frontDownforce-front)<1.e-10 && v.downforce<closed && v.downforce>front,
          "wing only acts on rear contribution");
    v.drsOpen=false;
    v.body.dive=0.;
    v.body.lean=.004;
    const double right=v.groundEffect({});
    v.body.lean=-.004;
    const double left=v.groundEffect({});
    check(right>0. && std::abs(left+right)<1.e-10,"mirrored roll pressure");
    v.body.lean=0.;
    v.body.heave=.038;
    v.groundEffect({});
    check(v.floorContact>0. && v.floorDrag>0. && v.downforce<neutral,"flow restriction near ground");

    GroundForces high;
    high.bump.fill(.019);
    v.body.heave=.014-.019;
    v.groundEffect(high);
    check(std::abs(v.downforce-neutral)<1.e-9 && std::abs(v.floorHeight-.030)<1.e-12,
          "ground and body raised equally, pressure unchanged");
    v.body.heave=.018;
    high.bump={.04,0.,0.,0.};
    v.groundEffect(high);
    check(v.floorContact==0.,"one high kerb does not close the centre gap");
    high.bump[1]=.04;
    v.groundEffect(high);
    check(v.floorContact==1.,"full-width crest closes the gap");
    std::printf("setup %d bench 60 m/s, 30 mm: lift %.2f N, front %.3f / %.3f / %.3f %% "
        "at nose down 3 mrad / level / nose up 3 mrad\n",
        setup,neutral,forward*100.,cfg.frontAeroShare*100.,rearward*100.);
}

void wheelAndBody(int setup) {
    Drive d;
    d.reset(1,setup);
    d.place(560.,surfaceAt(560.).halfWidth-.25,36.);
    const auto start=contactAt(d.track,d.car);
    check(start.onKerb>0.,"straddle a kerb");
    d.car.body.heave=.009;
    d.car.body.dive=.001;
    d.car.body.lean=-.004;
    // Deliberately stale wheel travel must not rotate the cockpit. Pitch and
    // roll are tested in slope space before the two atan projections.
    d.car.wheels[1].compression=.042;
    const auto moved=contactAt(d.track,d.car);
    check(moved.wheelZ==start.wheelZ && std::abs(moved.z-start.z+.009)<1.e-10 &&
          std::abs(std::tan(moved.pitch)-std::tan(start.pitch)+.001)<1.e-10 &&
          std::abs(std::tan(moved.roll)-std::tan(start.roll)+.004)<1.e-10,
          "roadbed plus common body pose with independent wheel heights");
    d.recover();
    check(d.car.body.heave==0. && d.car.body.dive==0. && d.car.body.lean==0.,
          "recovery clears sprung state");
}

Vehicle replay(int setup,int hz) {
    Drive d;
    d.reset(1,setup);
    d.place(35.,0.,59.);
    d.wetness=.65;
    for(int frame=0;frame<2*hz;++frame) {
        const int phase=frame*6/hz;
        d.advance(1./hz,combineInput({0.,phase>=9?1.:0.,phase==2?1.:phase==3?-1.:0.},{},{}));
    }
    return d.car;
}
void grouped(int setup) {
    const auto a=replay(setup,30);
    for(int hz:{60,120,240}) {
        const auto b=replay(setup,hz);
        check(a.x==b.x && a.y==b.y && a.body.heave==b.body.heave &&
              a.body.dive==b.body.dive && a.body.lean==b.body.lean &&
              a.body.heaveRate==b.body.heaveRate && a.body.diveRate==b.body.diveRate &&
              a.body.leanRate==b.body.leanRate && a.frontDownforce==b.frontDownforce &&
              a.downforce==b.downforce,"fixed-step platform replay");
    }
}
}

int main() {
    for(int i=0;i<3;++i) {
        rig(i);
        wheelAndBody(i);
        grouped(i);
    }
    std::puts("PASS: floor pressure map, dampers, cockpit plane, wheel heights and fixed-step replay");
}
