#include "Drive.h"
#include "TyreConditioning.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;
void check(bool ok,const char* msg) {
    if(!ok){std::fprintf(stderr,"FAIL rubber: %s\n",msg);std::exit(1);}
}

void thermal() {
    TreadHistory h;
    constexpr double dt=Vehicle::dt;
    for(int i=0;i<480;++i)h.cycle(105.,92.,108.,dt);
    h.cycle(78.,92.,108.,dt);
    check(!h.cycleReady && h.heatCycles==0 && h.heatAge==0.,"short heat pulse");
    for(int i=0;i<960;++i)h.cycle(105.,92.,108.,dt);
    for(int i=0;i<960;++i)h.cycle((i%2)?94.:103.,92.,108.,dt);
    check(h.cycleReady && h.heatCycles==0,"hot threshold chatter");
    for(int i=0;i<2400;++i)h.cycle(77.,92.,108.,dt);
    check(h.heatCycles==1 && !h.cycleReady && h.heatAge>.05,"cooldown counts once");
    WheelState w;
    w.load=3000.;
    w.tyreTemp=101.;
    const double fresh=w.tyreGrip(0);
    static_cast<TreadHistory&>(w)=h;
    check(w.tyreGrip(0)<fresh,"thermal history survives return to same temperature");
}

void hotLock() {
    WheelState w;
    w.load=3000.;
    w.tyreTemp=157.;
    w.tempBand.fill(157.);
    w.slipAngle=.15;
    w.brakeLock=1.;
    w.lateralForce=-2800.;
    for(int i=0;i<92;++i)w.heat(0.,120000.,41.,0.,1,Vehicle::dt,-1.);
    const double peak=w.blisterAt(0.);
    check(peak>.01 && peak<=1. && w.blisterAt(3.14159)==0.,"thermal blister is sector-local");
    check(w.blisterBand[0]>w.blisterBand[2],"loaded shoulder gets more damage");
    check(std::abs(peak-w.blisterAt(6.283185307179586))<1.e-10,"continuous across ring seam");
    const auto marks=w.blisterPatch;
    w.load=0.;
    for(int i=0;i<200;++i)w.heat(0.,1.e6,41.,0.,1,Vehicle::dt);
    check(w.blisterPatch==marks,"no airborne blistering");
    w.load=3000.;w.gravelCover=1.;
    for(int i=0;i<200;++i)w.heat(0.,1.e6,41.,0.,1,Vehicle::dt);
    check(w.blisterPatch==marks,"loose gravel excludes hot asphalt tearing");
    std::printf("local blister peak %.5f, opposite %.5f\n",peak,w.blisterAt(3.14159));
}

void drum() {
    Drive d;
    d.reset();
    d.place(4100.,0.,21.);
    d.running=true;
    auto& w=d.car.wheels[0];
    w.load=2570.;w.rollingAngle=.361;
    conditioning::run(w,0,-1.);
    check(w.load==2570. && w.rollingAngle==.361,"drum leaves hub pose and load");
    check(w.heatCycles==3 && w.heatAge>.20 && w.heatAge<.36 && w.wear>.5 && w.wear<.8,
          "soft tyre conditioning target");
    for(int b=0;b<3;++b) {
        double sum=0.;
        for(auto area:w.blisterPatch[b]) {
            check(area>=0. && area<=1.,"bounded blister depth");sum+=area;
        }
        check(std::abs(sum/64.-w.blisterBand[b])<1.e-11,"band mean matches patch integral");
    }
    WheelState hard;
    conditioning::run(hard,2,-1.);
    check(w.wear>1.9*hard.wear && w.wearBand[0]>w.wearBand[2],"compound and shoulder ordering");
    const auto old=w;
    d.recover();
    check(w.heatCycles==old.heatCycles && w.heatAge==old.heatAge &&
        w.blisterPatch==old.blisterPatch,"recovery preserves thermal history");
    std::printf("soft %.4f hard %.4f, age %.5f, %d cycles, soft bands %.4f %.4f %.4f\n",
        w.wear,hard.wear,w.heatAge,w.heatCycles,w.wearBand[0],w.wearBand[1],w.wearBand[2]);
    d.car.fitTyres(1);
    check(w.heatCycles==0 && w.heatAge==0. && w.blisterAt(.361)==0. && !w.cycleReady,
          "pit service clears cured rubber and scars");
}
}
int main() {thermal();hotLock();drum();std::puts("PASS hysteresis, thermal ageing, local blisters and conditioned tyres");}
