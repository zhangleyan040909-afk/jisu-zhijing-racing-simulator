#pragma once
#include "Surface.h"
#include "Vehicle.h"

namespace shsim {
struct Contact {
    GroundForces forces;
    std::array<double,4> wheelZ{};
    double onKerb = 0., loose = 0.;
    double z = 0., pitch = 0., roll = 0.; // m and radians, UE pitch / roll signs
};

// The four contact heights define a support plane. Gravity uses the gradient
// of the continuous road bed so a curb cannot inject a spurious steep ramp.
inline Contact contactAt(const Circuit& track, const Vehicle& car, double wetness = 0.) {
    Contact result;
    const auto& setup = car.setup;
    result.forces.wetness = std::clamp(wetness, 0., 1.);
    std::array<double,4> bed{}, body{};
    const double forwardX = std::cos(car.yaw), forwardY = std::sin(car.yaw);
    for (int i=0; i<4; ++i) {
        const double x = i<2 ? setup.frontArm : -setup.rearArm;
        const double y = setup.track*(i%2==0 ? -.5 : .5);
        const auto p = track.project(car.x + forwardX*x - forwardY*y,car.y + forwardY*x + forwardX*y);
        const auto tyre = surfaceAt(p.s,p.offset);
        result.wheelZ[i] = tyre.z;
        result.forces.bump[i] = .04*tyre.kerb;
        bed[i] = tyre.z - result.forces.bump[i];
        body[i] = tyre.z - car.wheels[i].compression;
        const double d = std::abs(p.offset);
        const bool pit = pitPavement(p.s) && p.offset>8. && p.offset<=18.5;
        if (pit || d<=tyre.halfWidth) continue;
        const int side = p.offset>0. ? 1 : -1;
        const bool outside = hasRunoff(p.s,side);
        if (d<=tyre.halfWidth+1.1) {
            // The flat paved shoulder continues where raised kerbs end.
            result.forces.friction[i] = .96 - (.17 + .21*result.forces.wetness)*tyre.kerb;
            result.onKerb += tyre.kerb*.5;
        } else if ((outside && d<14.) || (d<10. && kerbZone(p.s,side)>.06)) {
            result.forces.friction[i] = .78;
            result.forces.resistance += .025*.25;
        } else {
            result.forces.friction[i] = outside ? .40 : .47;
            result.forces.resistance += (outside ? 1.08 : .78)*.25;
            result.loose += outside ? .25 : .11;
        }
    }
    // Wheel centres stay on the road while the cockpit and floor follow
    // sprung height. These visual angles never feed back into road gravity.
    const auto& h = body;
    const double front = .5*(h[0]+h[1]), rear = .5*(h[2]+h[3]);
    const double length = setup.frontArm + setup.rearArm;
    // Fit in the car's axes so the inside of a tight turn and off-axis travel
    // use the physical wheelbase, independent of the centreline arc length.
    result.forces.uphill = (bed[0]+bed[1]-bed[2]-bed[3])/(2.*length);
    result.forces.riseRight = (bed[1]-bed[0]+bed[3]-bed[2])/(2.*setup.track);
    result.z = (front*setup.rearArm + rear*setup.frontArm)/length;
    result.pitch = std::atan2(front-rear,length);
    result.roll = std::atan2(h[0]-h[1]+h[2]-h[3],2.*setup.track);
    return result;
}
} // namespace shsim
