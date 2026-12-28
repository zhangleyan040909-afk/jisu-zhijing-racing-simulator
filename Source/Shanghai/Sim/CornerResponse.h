#pragma once
#include <algorithm>
#include <cmath>

namespace shsim {
// Force at the centre of pressure rather than a torque proportional to the
// lateral speed at the CG. Power spent in yaw must come out of side-slip.
struct Crossflow {
    double lateral, moment;
    static Crossflow at(double longitudinal,double side,double yawRate){
        constexpr double x=-.82;
        const double local=side+x*yawRate;
        const double force=-1.5*local*std::hypot(longitudinal,local);
        return {force,x*force};
    }
};

// Modulate only a digital driver's wind-on. Beyond peak side force, a held
// key adds more scrub, not useful cornering. Sense the contact most loaded
// in the commanded direction, and allow a quicker hand reversal when the
// rear steps out. No target path and no generated steering with keys up.
struct CornerResponse {
    double wind, catchRate;
    template<class VehicleT>
    static CornerResponse read(const VehicleT& car,double demand) {
        if(demand==0. || car.speed<9.)return {1.,1.};
        const double sign=demand>0.?1.:-1.;
        auto ramp=[](double t){ t=std::clamp(t,0.,1.);return t*t*(3.-2.*t);};
        double axle[2]={};
        for(int i=0;i<2;++i) {
            double sum=0.,force=0.;
            for(int j=0;j<2;++j){
                const auto& tyre=car.wheels[2*i+j];
                if(tyre.load<150. || tyre.deflation()>.15)continue;
                // Front scrub opposes wind-on, rear slip assists the catch.
                const double angle=tyre.relaxedAngle*sign*(i?1.:-1.);
                force+=tyre.load*ramp((angle-(i?.047:.063))/.077)*
                       ramp((tyre.utilization-.72)/.26);
                sum+=tyre.load;
            }
            axle[i]=force/(std::max)(sum,2100.);
        }
        const double pace=ramp((car.speed-9.)/16.);
        const double catchSlide=pace*axle[1]*ramp((-sign*car.yawRate-.10)/.50);
        return {1.-.41*pace*axle[0]*(1.-catchSlide),1.+.56*catchSlide};
    }
};
} // namespace shsim
