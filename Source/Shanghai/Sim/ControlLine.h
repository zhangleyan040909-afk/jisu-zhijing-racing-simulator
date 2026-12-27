#pragma once
#include "Drive.h"

namespace shsim::controlLine {
// A reproducible inspection drive. Every rendered step gets eight ordinary
// physics ticks. No pose, wheel speed, or grip overrides after placement.
constexpr int rate=30, frames=4*rate, lead=24;
inline double station(const Drive& d) {
    return d.road.s>Circuit::Length*.5?d.road.s-Circuit::Length:d.road.s;
}
inline DriverInput command(const Drive& d) {
    const auto& c=d.car;
    const auto aim=d.track.at(d.road.s+29.);
    const double dx=aim.x-c.x,dy=aim.y-c.y;
    const double lateral=dy*std::cos(c.yaw)-dx*std::sin(c.yaw);
    const double curvature=2.*lateral/(std::max)(dx*dx+dy*dy,1.);
    const double request=std::atan(curvature*(c.setup.frontArm+c.setup.rearArm));
    const double throttle=.231+.22*(50.-c.speed);
    return {std::clamp(throttle,0.,.65),0.,
        std::clamp(request/c.steeringRange(SteeringSource::Generic),-1.,1.)};
}
}
