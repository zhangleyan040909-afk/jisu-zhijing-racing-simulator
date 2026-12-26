#include "Controls.h"
#include "Drive.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;
constexpr double halfFront=coachwork::TyreProfile::fitted(true).halfTread;

void require(bool pass,const char* label) {
    if(!pass) {
        std::fprintf(stderr,"FAIL: %s\n",label);
        std::exit(EXIT_FAILURE);
    }
}

void contact() {
    WheelState light,normal,heavy,firm;
    light.load=1500.;
    normal.load=firm.load=4500.;
    heavy.load=8000.;
    firm.pressure=27.;
    double response[4]{};
    int j=0;
    for(WheelState w:{light,normal,heavy,firm}) {
        auto brake=w;
        auto step=[&]() {
            w.resolveSpin(30.,-.9,0.,0.,1.7*w.load,15.5,1.06,Vehicle::dt,halfFront);
            brake.resolveSpin(30.,0.,0.,.65*w.load,1.7*w.load,15.5,1.06,Vehicle::dt,halfFront);
        };
        step();
        const double first=w.lateralForce;
        const double firstBrake=-brake.longitudinalForce;
        require(firstBrake>0. && firstBrake<.4*w.load,"progressive application of brake load");
        require(std::abs(brake.longitudinalForce-19.*w.load*brake.relaxedRatio)<1.e-8,
                "implicit spin and contact shear agree before saturation");
        for(int tick=1;tick<60;++tick)step();
        require(std::abs(w.lateralForce-15.5*w.load*std::atan(.03))<.001 &&
                std::abs(brake.longitudinalForce+.65*w.load)<.001,"unchanged steady-state demands");
        response[j++]=first/w.lateralForce;
        std::printf("load %.0f N pressure %.0f psi contact %.1f mm step Fy %.1f N Fx %.1f N settled trail %.2f Nm\n",
            w.load,w.pressure,w.patchHalfLength(halfFront)*2000.,first,-firstBrake,w.aligningMoment);
    }
    require(response[0]>response[1] && response[1]>response[2] && response[3]>response[1],
            "footprint affects normalized response to steering");
    require(normal.patchHalfLength(halfFront)>normal.patchHalfLength(coachwork::TyreProfile::fitted(false).halfTread),
            "rear tyre shorter patch at equal load");
}

void combinedSlip() {
    WheelState w;
    w.load=4200.;
    for(int i=0;i<720;++i) {
        const double grip=i<240 ? 1.7 : .43;
        const double brake=i<480 ? 10000. : 0.;
        const double across=i<360 ? .45 : -.45;
        w.resolveSpin(38.,across,0.,brake,grip*w.load,15.5,1.06,Vehicle::dt,halfFront);
        require(std::hypot(w.longitudinalForce,w.lateralForce)<=grip*w.load+1.e-6,
                "combined limit under sudden reduction of grip");
        require(std::abs(w.relaxedRatio)<=grip/19.+1.e-10 && w.angularSpeed>=0.,
                "sliding cannot wind up the contact spring");
        if(i==479)require(w.brakeLock>.95,"locked before release");
    }
    require(std::abs(w.slipRatio)<1.e-6 && w.lateralForce>0.,"released wheel and reversed side load settle");
    auto fitted=w;
    fitted.fitTyre();
    require(fitted.relaxedRatio==0. && fitted.relaxedAngle==0. && fitted.aligningMoment==0. &&
            fitted.longitudinalForce==0. && fitted.lateralForce==0.,"no stored shear after service");
    w.load=0.;
    w.resolveSpin(38.,1.,0.,2000.,0.,15.5,1.06,Vehicle::dt,halfFront);
    require(w.relaxedAngle==0. && w.relaxedRatio==0. && w.lateralForce==0. &&
            w.longitudinalForce==0. && w.aligningMoment==0.,"no stored shear without tread contact");
}

DriverInput key(double side) {return combineInput({0.,0.,side},{},{});}

void reverse(int setup,double speed,double side) {
    Drive d;
    d.reset(1,setup);
    d.place(3840.,0.,speed);
    for(int i=0;i<72;++i)d.tick(key(side));
    require(side*d.car.yawRate>0. && side*d.car.steering>0.,"established turn");
    d.tick(key(-side));
    require(d.input.steer==0. && d.input.counterKey,"cancel pending lock on reversal");
    auto tap=d;
    for(int i=0;i<96;++i) {
        const double previous=side*tap.car.steering;
        tap.tick(key(0.));
        require(side*tap.car.steering<=previous && side*tap.car.steering>=0. &&
                !tap.input.counterKey,"one-tick countersteer cannot restore old command");
    }
    int rack=0,yaw=0;
    for(int i=2;i<=60;++i) {
        const double previous=d.car.steering;
        d.tick(key(-side));
        require(std::abs(previous-d.car.steering)<=3.2*Vehicle::dt+1.e-12,"rack rate limit on reversal");
        if(!rack && d.car.steering*side<=0.)rack=i;
        if(!yaw && d.car.yawRate*side<=0.)yaw=i;
    }
    require(rack>=10 && rack<=30 && yaw>rack && yaw<=46,"bounded rack and yaw reversal");
    if(side>0.)std::printf("opposite key setup %d %.0f m/s rack %.1f ms yaw %.1f ms\n",
            setup,speed,rack*1000.*Vehicle::dt,yaw*1000.*Vehicle::dt);
}
}
int main() {
    contact();
    combinedSlip();
    for(int i=0;i<3;++i)for(double speed:{12.,45.,75.})for(double side:{-1.,1.})reverse(i,speed,side);
    std::puts("PASS: tyre compliance, slip saturation, contact release and countersteer");
}
