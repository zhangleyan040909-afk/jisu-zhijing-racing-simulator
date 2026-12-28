#pragma once
#include "../Source/Shanghai/Sim/RaceControl.h"

namespace grid_test {
using namespace shsim;
// End-to-end race check using steering and pedals only. Look farther ahead
// on straights and reduce speed before the first tight corner in view.
inline DriverInput pilot(const Drive& d) {
    const auto& c=d.car;
    const auto aim=d.track.at(d.road.s+4.+c.speed*.52);
    const double dx=aim.x-c.x, dy=aim.y-c.y;
    const double turn=2.*(dy*std::cos(c.yaw)-dx*std::sin(c.yaw))/(std::max)(dx*dx+dy*dy,1.);
    const double steer=std::atan((c.setup.frontArm+c.setup.rearArm)*turn)/
        (.010+.479/(1.+c.speed*c.speed/360.));
    double desired=57.;
    for (int ahead=0;ahead<=240;ahead+=8) {
        const double s=d.road.s+ahead+c.speed*.24;
        const double angle=d.track.at(s+5.).yaw-d.track.at(s-5.).yaw;
        const double curve=std::abs(std::atan2(std::sin(angle),std::cos(angle)))/10.;
        desired=(std::min)(desired,std::sqrt(8./(std::max)(curve,.001)+ahead*12.));
    }
    const double error=desired-c.speed;
    return {std::clamp(.07+.2*error,0.,1.),std::clamp(-.11*error,0.,.65),std::clamp(steer,-1.,1.)};
}
}
