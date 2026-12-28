#pragma once
#include "ControlLine.h"
namespace shsim::garden {
constexpr int hz=30,frames=1200,warmup=30;
constexpr double start=355.,speed=18.;
inline DriverInput command(const Drive& d){
    const auto& car=d.car;
    const auto guide=d.track.at(d.road.s+10.4);
    const double dx=guide.x-car.x,dy=guide.y-car.y;
    const double k=2.*(dy*std::cos(car.yaw)-dx*std::sin(car.yaw))/(std::max)(4.,dx*dx+dy*dy);
    const double wheel=std::atan(k*(car.setup.frontArm+car.setup.rearArm));
    // QA cruise driver, not a player assist. Match the steady wheel-side
    // demand at 18 m/s with the eight-speed engine's closed-throttle drag.
    const double t=.125+.33*(speed-car.speed);
    return {std::clamp(t,0.,.68),std::clamp(-.35*t,0.,.23),
        std::clamp(wheel/car.steeringRange(SteeringSource::Generic),-1.,1.)};
}
}
