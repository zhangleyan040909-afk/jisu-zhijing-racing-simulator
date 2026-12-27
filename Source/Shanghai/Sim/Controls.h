#pragma once
#include "Vehicle.h"
namespace shsim {
inline double axisCurve(double value,double dead,double power) {
    if(!std::isfinite(value))return 0;
    const double a=std::clamp((std::abs(value)-dead)/(1.-dead),0.,1.);
    return std::copysign(std::pow(a,power),value);
}
inline double pedal(double v) {return std::clamp(axisCurve(v,.035,1.18),0.,1.);}
inline DriverInput combineInput(DriverInput digital,DriverInput pad,DriverInput wheel) {
    const double stick=axisCurve(pad.steer,.075,1.43);
    const double rim=axisCurve(wheel.steer,.018,1.);
    const double gas=(std::max)(pedal(pad.throttle),pedal(wheel.throttle));
    const double brake=(std::max)(pedal(pad.brake),pedal(wheel.brake));
    DriverInput out;
    out.throttle=(std::max)(digital.throttle,gas);
    out.brake=(std::max)(digital.brake,brake);
    out.axisThrottle=gas>0. && gas>=digital.throttle;
    out.digitalThrottle=digital.throttle>0. && !out.axisThrottle;
    out.axisBrake=brake>0. && brake>=digital.brake;
    out.digitalBrake=digital.brake>0. && !out.axisBrake;
    out.throttleFloor=gas;
    out.pedalFloor=brake;
    if(std::abs(digital.steer)>.01) {
        out.steeringSource=SteeringSource::Keys;
        out.steer=digital.steer;
    } else if (std::abs(rim)>std::abs(stick)) {
        out.steeringSource=SteeringSource::Rim;
        out.steer=rim;
    } else {
        out.steeringSource=stick==0.?SteeringSource::Neutral:SteeringSource::Stick;
        out.steer=stick;
    }
    return out;
}
} // namespace shsim
