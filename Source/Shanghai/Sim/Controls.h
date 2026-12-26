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
    const double rim=axisCurve(wheel.steer,.018,1.03);
    const double steer=std::abs(digital.steer)>.01 ? digital.steer :
        (std::abs(rim)>std::abs(stick)?rim:stick);
    return {(std::max)({digital.throttle,pedal(pad.throttle),pedal(wheel.throttle)}),
            (std::max)({digital.brake,pedal(pad.brake),pedal(wheel.brake)}),steer};
}
} // namespace shsim
