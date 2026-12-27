#include "Drive.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;
constexpr double dt=Vehicle::dt;
void check(bool ok,const char* why) {
    if(!ok){std::fprintf(stderr,"FAIL tread: %s\n",why); std::exit(1);}
}

void phase() {
    TreadHistory a,b,c;
    const std::array<double,3> share{{1.,1.,1.}};
    constexpr double arc=64.*TreadHistory::radians;
    const double dose=a.abrade(.05,.1,.13,.003,.2,share);
    b.abrade(-.05,-.1,.13,.003,.2,share);
    c.abrade(.05+arc,.1,.13,.003,.2,share);
    check(std::abs(dose-.003)<1.e-12 && a.flatDepth[63]>0. && a.flatDepth[1]>0.,
          "wrap across both ends of the wear ring");
    for(int j=0;j<64;++j)check(std::abs(a.flatDepth[j]-b.flatDepth[j])<1.e-12 &&
        std::abs(a.flatDepth[j]-c.flatDepth[j])<1.e-12,"same patch swept in reverse or after a turn");
}

void lockRig() {
    WheelState wheel;
    wheel.load=3000.;
    for(int i=0;i<90;++i) {
        wheel.resolveSpin(42.,0.,0.,25000.,4800.,15.5,1.06,dt,.14);
        wheel.heat(0.,wheel.scrubWatts,42.,0.,1,dt);
    }
    check(wheel.brakeLock>.99 && wheel.flatSpot>.10 && wheel.wear>0.,"locked wheel abrasion");
    const double angle=wheel.flatPhase;
    wheel.rollingAngle=angle;
    const double low=wheel.tyreGrip(1);
    wheel.rollingAngle=angle+3.14159265;
    check(wheel.tyreGrip(1)>low && wheel.flatAt(angle+3.14159265)==0.,"phase-dependent grip");
    double total=0.;
    for(int i=0;i<3;++i) {
        double sum=0.;
        for(double cell:wheel.wearPatch[i])sum+=cell/64.;
        check(std::abs(sum-wheel.wearBand[i])<1.e-12,"sector-to-band conservation");
        total+=sum/3.;
    }
    check(std::abs(total-wheel.wear)<1.e-12,"band-to-tyre conservation");
    std::printf("42 m/s rig, lock 375 ms: phase %.3f rad, severity %.4f, mean wear %.6f\n",
                angle,wheel.flatSpot,wheel.wear);
    Vehicle a,b;
    a.wheels[0]=b.wheels[0]=wheel;
    a.wheels[0].rollingAngle=angle;
    b.wheels[0].rollingAngle=angle+3.14159265;
    a.step({}); b.step({});
    check(a.wheels[0].load<b.wheels[0].load,"radial disturbance reaches vertical solver");
}

void burn() {
    WheelState w;
    w.load=2900.;
    w.spinPrimed=true;
    w.angularSpeed=140.;
    w.resolveSpin(0.,0.,0.,0.,4900.,15.5,1.29,dt,.18);
    w.heat(0.,w.scrubWatts,0.,0.,1,dt);
    check(w.scrubWatts>0. && w.wear>0. && w.graining>0. && w.flatSpot==0.,
          "static chassis burnout abrades without flatting");
    const double before=w.wear;
    w.load=0.;
    w.heat(0.,1.e6,45.,0.,1,dt);
    check(w.wear==before,"airborne wheel cannot abrade");
    WheelState left,right;
    left.load=right.load=3200.;
    left.lateralForce=right.lateralForce=-4000.;
    for(int i=0;i<240;++i) {
        left.heat(0.,32000.,42.,0.,1,dt,-1.);
        right.heat(0.,32000.,42.,0.,1,dt,1.);
    }
    check(left.wearBand[0]>left.wearBand[2] && right.wearBand[2]>right.wearBand[0] &&
          left.tempBand[0]>left.tempBand[2] && right.tempBand[2]>right.tempBand[0],
          "local shoulder loading and heat follow lateral force");
}

void material() {
    Drive d;
    d.reset();
    d.place(580.,-14.,27.);
    const auto sand=contactAt(d.track,d.car,.5);
    check(sand.wheelOffset[0]<-14. && sand.wheelOffset[1]>-14. &&
          sand.wheelS[0]>sand.wheelS[2],"per-corner station and lateral offset");
    d.car.step({},1.,sand.forces);
    const auto& w=d.car.wheels[0];
    check(w.gravelCover>.99 && w.grassCover==0. && w.waterFilm==.5 && w.pickup>0. &&
          d.car.wheels[1].gravelCover==0.,"front left enters gravel alone on axle");
    for(int i=0;i<40;++i)d.car.step({},1.,sand.forces);
    const double dirty=w.pickup;
    for(int i=0;i<90;++i)d.car.step({});
    check(w.pickup>0. && w.pickup<dirty,"pickup gradually clears on tarmac");
    d.running=true;
    const auto old=w;
    d.recover();
    check(w.pickup==old.pickup && w.wearPatch==old.wearPatch &&
          w.rollingAngle==old.rollingAngle,"recovery preserves used rubber and phase");
    d.car.fitTyres(2);
    check(w.wearPatch==WheelState{}.wearPatch && w.pickup==0. && w.flatSpot==0. &&
          w.graining==0. && w.wear==0. && w.tempBand[1]==72.,"pit resets tread history");
    d.place(3840.,-13.,30.);
    check(contactAt(d.track,d.car).forces.grassCover[0]>.99,"grass separate from gravel");
}

void straight() {
    Drive d;
    for(int car=0;car<3;++car)for(double speed:{70.,90.,94.,96.}) {
        d.reset(1,car); d.place(3840.,0.,speed);
        auto& v=d.car;
        double peak=0.;
        int hits=0;
        for(int i=0;i<1800;++i) {
            // Speed-controlled centre-line rig; no artificial body compression.
            const auto p=d.track.at(3840.+speed*dt*i);
            v.x=p.x;v.y=p.y;v.yaw=p.yaw;v.speed=speed;
            const auto contact=contactAt(d.track,v);
            v.step({1.},1.,contact.forces);
            if(i<240)continue;
            if(v.skidWatts>0.)++hits;
            peak=(std::max)(peak,v.skidWatts);
        }
        check(speed>90. || hits==0,"no slider forces on settled 90 m/s straight");
        check(speed<96. || (peak>1000. && peak<50000.),"loaded high-speed slider contact");
        if(car==0 && speed==94.)check(hits>0 && hits<1560,"intermittent light contact at a ripple");
        std::printf("car %d speed %.1f m/s, contact ticks %d/1560, peak %.2f kW\n",
                    car,speed,hits,peak*.001);
    }
}

void plank() {
    GroundForces ground;
    ground.hasSkidSamples=true;
    ground.bump.fill(.04);
    Vehicle clear;
    clear.speed=80.;
    clear.step({},1.,ground);
    check(clear.skidWatts==0. && clear.skidLoad==0.,"wheel bumps cannot strike plank remotely");
    ground.bump.fill(0.);
    for(int i=0;i<3;++i) {
        Vehicle v;
        v.speed=65.; v.lateralSpeed=1.; v.yawRate=.2;
        ground.skidRise.fill(0.);
        ground.skidRise[i]=.036;
        v.step({},1.,ground);
        const double energy=65.*v.floorDrag-v.skidSide-.2*v.skidYaw;
        check(v.skidWatts>0. && std::abs(v.skidWatts-energy)<1.e-8 &&
              v.skidX==GroundForces::skidStations[i],"dominant block and dissipated power");
        double load=v.skidLoad;
        for(const auto& w:v.wheels)load+=w.load;
        check(v.skidLoad>0. && std::abs(load-v.downforce-v.setup.mass*9.81)<1.e-8,
              "plank support deducted from tyre budget");
        Vehicle parked;
        parked.step({},1.,ground);
        check(parked.skidLoad>0. && parked.skidWatts==0.,"no friction energy at rest");
    }
    Drive d;
    d.reset();
    d.place(532.,surfaceAt(532.).halfWidth+.55,48.);
    const auto sampled=contactAt(d.track,d.car);
    d.car.step({},1.,sampled.forces);
    check(sampled.forces.skidRise[1]>.033 && d.car.skidWatts>0.,"actual kerb under centre block");
    std::printf("T1 centre kerb relief %.2f mm, skid load %.1f N, %.1f kW\n",
                sampled.forces.skidRise[1]*1000.,d.car.skidLoad,d.car.skidWatts*.001);
}
}

int main() {
    phase(); lockRig(); burn(); material(); plank(); straight();
    std::puts("PASS: three tread bands, 64 sectors, thermal shoulder split, pickup, slider work and load");
}
