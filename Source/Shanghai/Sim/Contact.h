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

// Parabolic normal pressure across the tread. Use the same half-widths
// as the wheel meshes. The longitudinal footprint remains a point sample.
struct TreadFootprint {
    double centre, half;

    // Fraction of the vertical load carried beyond a boundary.
    double beyond(double boundary) const {
        const double u=std::clamp(.5+.5*(centre-boundary)/half,0.,1.);
        return u*u*(3.-2.*u);
    }

    double kerbHeightFactor(double width,double zone) const {
        constexpr double span=1.10;
        if(zone==0. || centre+half<=width || centre-half>=width+span)return 0.;
        // Clip to the painted arc, then integrate the quartic pressure
        // times kerb height exactly with three Gauss-Legendre samples.
        const double low=(std::max)(-1.,(width-centre)/half);
        const double high=(std::min)(1.,(width+span-centre)/half);
        const double mid=.5*(low+high), extent=.5*(high-low);
        const double shift=.7745966692414834*extent;
        const auto relief=[&](double x) {
            const double t=(centre-width+half*x)/span;
            return .75*(1.-x*x)*4.*t*(1.-t);
        };
        return zone*extent*(5.*(relief(mid-shift)+relief(mid+shift))+8.*relief(mid))/9.;
    }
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
        bed[i] = tyre.z - .04*tyre.kerb;
        const double d = std::abs(p.offset);
        const TreadFootprint tread{d,i<2?.153:.192};
        const bool pit = pitPavement(p.s) && p.offset>0. && p.offset<=18.5;
        if (!pit && d+tread.half>tyre.halfWidth) {
            const int side = p.offset>0. ? 1 : -1;
            const bool outside = hasRunoff(p.s,side);
            const double zone=kerbZone(p.s,side);
            const double kerb=tread.kerbHeightFactor(tyre.halfWidth,zone);
            const double edge=tyre.halfWidth+1.1;
            const double looseEdge=outside?14.:(zone>.06?10.:edge);
            const double offRoad=tread.beyond(tyre.halfWidth);
            const double pastKerb=tread.beyond(edge);
            const double loose=tread.beyond(looseEdge);
            const double apron=pastKerb-loose;
            result.forces.friction[i] = (1.-offRoad)+.96*(offRoad-pastKerb)
                    - (.17+.21*result.forces.wetness)*kerb + .78*apron + (outside?.40:.47)*loose;
            result.forces.resistance += (.025*apron+(outside?1.08:.78)*loose)*.25;
            result.forces.bump[i]=.04*kerb;
            result.onKerb += kerb*.5;
            result.loose += loose*(outside?.25:.11);
        }
        result.wheelZ[i] = bed[i]+result.forces.bump[i];
        body[i] = result.wheelZ[i] - car.wheels[i].compression;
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
