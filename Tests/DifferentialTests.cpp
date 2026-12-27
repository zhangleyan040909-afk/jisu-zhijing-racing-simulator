#include "Drive.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;
void check(bool pass,const char* message) {
    if(!pass) {
        std::fprintf(stderr,"FAIL: %s\n",message);
        std::exit(EXIT_FAILURE);
    }
}

void isolated() {
    Vehicle car;
    car.speed=40.;
    car.setup.aeroLift=0.;
    GroundForces unloaded;
    unloaded.normalAccel=-9.81;
    auto& l=car.wheels[2];
    auto& r=car.wheels[3];
    l.angularSpeed=80.;
    r.angularSpeed=130.;
    check(car.rearTransfer(9000.,0.)==0.,"no coupling across a placement");
    l.spinPrimed=r.spinPrimed=true;
    check(car.rearTransfer(0.,0.)==car.setup.diffPreload &&
          car.rearTransfer(9000.,0.)>car.rearTransfer(0.,9000.) &&
          car.rearTransfer(0.,9000.)>car.setup.diffPreload,"drive coast and preload limits");
    const double momentum=car.setup.rearInertia*(l.angularSpeed+r.angularSpeed);
    auto energy=[&]() {return .5*car.setup.rearInertia*
         (l.angularSpeed*l.angularSpeed+r.angularSpeed*r.angularSpeed);};
    const double start=energy(),soc=car.ersCharge;
    for(int i=0;i<600;++i) {
        const double before=energy();
        car.step({},1.,unloaded);
        check(l.load==0. && r.load==0.,"isolated from contact forces");
        check(car.diffTorque>=0. && car.diffTorque<=car.setup.diffPreload &&
              l.angularSpeed<=r.angularSpeed,"closing speed bounded by remaining shaft mismatch");
        check(std::abs(momentum-car.setup.rearInertia*(l.angularSpeed+r.angularSpeed))<1.e-8 &&
              energy()<=before+1.e-8,"internal transfer conserves angular momentum and dissipates energy");
    }
    check(car.ersCharge==soc && energy()<start && r.angularSpeed-l.angularSpeed<1.e-6,
          "no battery recovery of clutch dissipation");
    std::printf("isolated axle momentum %.2f Nms friction loss %.2f J\n",momentum,start-energy());
    car.fitTyres(2);
    check(car.diffTorque==0. && car.rearTransfer(10000.,0.)==0.,"service starts with free shafts");
    WheelState w;
    w.spinPrimed=true;
    w.resolveSpin(40.,0.,0.,10000.,0.,15.5,1.29,Vehicle::dt,.2025,180.);
    check(w.angularSpeed==0. && w.rollingAngle==0.,"brake can hold a coupled wheel motionless");
}

Vehicle split(int setup,int index,bool active) {
    Drive d;
    d.reset(1,setup);
    d.place(3840.,0.,40.);
    if(!active)d.car.setup.diffViscosity=0.;
    GroundForces g;
    g.friction[index]=.35;
    for(int i=0;i<96;++i)d.car.step({1.,0.,0.},1.,g);
    return d.car;
}
void exitGrip(int setup) {
    const auto uncoupled=split(setup,2,false),left=split(setup,2,true),right=split(setup,3,true);
    const auto gap=[](const Vehicle& c){return std::abs(c.wheels[2].angularSpeed-c.wheels[3].angularSpeed);};
    check(uncoupled.diffTorque==0. && left.diffTorque>0. && right.diffTorque<0.,
          "clutch opposes relative motion with either low-grip side");
    check(std::abs(left.yawRate+right.yawRate)<1.e-8 && std::abs(left.speed-right.speed)<1.e-9 &&
          std::abs(left.diffTorque+right.diffTorque)<1.e-7,"symmetric split grip");
    check(gap(left)<.90*gap(uncoupled) && left.yawRate<0. &&
          std::abs(left.yawRate)<.95*std::abs(uncoupled.yawRate) &&
          std::abs(left.speed-uncoupled.speed)<.25,"smaller speed mismatch and exit yaw on unequal grip");
    std::printf("split rear %d off/on speed %.3f/%.3f m/s shaft gap %.2f/%.2f rad/s yaw %.3f/%.3f deg/s\n",
                setup,uncoupled.speed,left.speed,gap(uncoupled),gap(left),
                uncoupled.yawRate*57.2957795,left.yawRate*57.2957795);
}
Vehicle replay(int hz) {
    Drive d;
    d.reset(1,1);
    d.place(3840.,0.,45.);
    for(int i=0;i<hz;++i)d.advance(1./hz,i<hz/2 ? DriverInput{.78,0.,-.28} : DriverInput{0.,.18,.2});
    return d.car;
}
}
int main() {
    isolated();
    for(int i=0;i<3;++i)exitGrip(i);
    const auto a=replay(30),b=replay(60),c=replay(120);
    check(a.diffTorque!=0. && a.diffTorque==b.diffTorque && a.diffTorque==c.diffTorque &&
          a.yawRate==b.yawRate && a.yawRate==c.yawRate,"identical rear coupling across render groups");
    for(int i=0;i<4;++i)check(a.wheels[i].relaxedRatio==b.wheels[i].relaxedRatio &&
          b.wheels[i].relaxedRatio==c.wheels[i].relaxedRatio &&
          a.wheels[i].relaxedAngle==c.wheels[i].relaxedAngle,"identical tread shear across render groups");
    std::puts("PASS: rear coupling energy, split grip, stationary braking and frame grouping");
}
