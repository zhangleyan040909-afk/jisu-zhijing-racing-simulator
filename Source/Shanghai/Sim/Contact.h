#pragma once
#include "Pavement.h"
#include "Vehicle.h"

namespace shsim {
struct Contact {
    GroundForces forces;
    std::array<double,4> wheelZ{}, wheelS{}, wheelOffset{}, wheelX{}, wheelY{};
    std::array<double,3> skidZ{};
    std::array<bool,3> solidSkid{};
    double onKerb = 0., loose = 0.;
    double z = 0., pitch = 0., roll = 0.; // m and radians, UE pitch / roll signs
};

// Parabolic normal pressure across the tread. Use the same half-widths
// as the wheel meshes. Integrate longitudinal strips below.
struct TreadFootprint {
    double centre, half;

    // Fraction of the vertical load carried beyond a boundary.
    double beyond(double boundary) const {
        if(half<=0.)return centre==boundary?.5:centre>boundary?1.:0.;
        const double u=std::clamp(.5+.5*(centre-boundary)/half,0.,1.);
        return u*u*(3.-2.*u);
    }

    double band(double start,double end) const {
        return beyond(start)-beyond(end);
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

struct TreadSample {
    double friction=1., bump=0., loss=0., loose=0., gravel=0., grass=0.;
};

// Integrate the hard longitudinal material boundaries analytically, so
// crossing into runoff cannot flip the centre strip's weight in one jump.
inline double runoffCoverage(double s,double half,int side) {
    const TreadFootprint footprint{s,half};
    for(const auto& band:profile::runoffs)
        if(side==band.side && s+half>band.start && s-half<band.end)
            return footprint.beyond(band.start)-footprint.beyond(band.end);
    return 0.;
}

inline TreadSample treadStrip(double s,double offset,double halfWidth,double half,double water,
                              double outside) {
    if(pitPavement(s) && offset>0. && offset<=18.5)return {};
    const TreadFootprint tread{std::abs(offset),half};
    if(tread.centre+half<=halfWidth)return {};
    const int side=offset>0. ? 1 : -1;
    const double zone=kerbZone(s,side);
    const double kerb=tread.kerbHeightFactor(halfWidth,zone);
    const double edge=halfWidth+1.1;
    const double offRoad=tread.beyond(halfWidth);
    const double pastKerb=tread.beyond(edge);
    const double gravel=outside*tread.beyond(14.);
    const double grass=(1.-outside)*tread.beyond(zone>.06?10.:edge);
    const double apron=(std::max)(0.,pastKerb-gravel-grass);
    const double friction=(1.-offRoad)+.96*(offRoad-pastKerb)
        - (.17+.21*water)*kerb + .78*apron + .40*gravel + .47*grass;
    return {friction,kerbCrown(s,side)*kerb,.025*apron+1.08*gravel+.78*grass,.25*gravel+.11*grass,gravel,grass};
}

// The pit entry/exit dashes start on 3 m cell boundaries. A patch narrower
// than a cell can straddle only one boundary. Blend along the tyre there.
inline double lineCoverage(double s,double along,int side) {
    if(side<0)return 1.;
    const double boundary=3.*std::round(s/3.);
    const double after=TreadFootprint{s,along}.beyond(boundary);
    return (paving::edgePaint(boundary-.5,side)?1.-after:0.)+
           (paving::edgePaint(boundary+.5,side)?after:0.);
}

// Distinct contacts for a wide tread crossing a strip and a narrow one
// running along it. Use projected pressure widths (matching second moments)
// for longitudinal seams and edge paint, including a steering or yaw angle.
inline double pavementGrip(double s,double offset,double width,double water,
                           double length,double half,double angle,double base,
                           const paving::State* drained=nullptr) {
    const double d=std::abs(offset);
    if(d>width+.25)return base;
    const double c=std::cos(angle), sn=std::sin(angle);
    const TreadFootprint tread{d,std::hypot(half*c,length*sn)};
    if(d+tread.half>width-paving::stripeWidth) {
        const double painted=tread.band(width-paving::stripeWidth,width)
            *lineCoverage(s,std::hypot(length*c,half*sn),offset>0.?1:-1);
        // Gritted dry paint targets adjacent asphalt. A film on the
        // marking costs grip well before the tyre is fully on the verge.
        base-=painted*.34*paving::smooth(water);
    }
    if(d>=width)return base;
    // The retention pass already found this contact's rubber and repair
    // levels. Evaluate only their water response after drainage.
    const auto finish=drained?*drained:paving::sample(s,offset,width,water);
    const double grip=drained?paving::gripAt(finish.rubber,finish.repair,water):finish.grip;
    const double joint=paving::sealCentre(s);
    const double overlap=tread.band(joint-paving::sealHalf,joint+paving::sealHalf);
    // Sealant replaces the local surface, it does not inherit an extra
    // layer of dry or wet rubber. Binder-rich repairs retain a thicker film.
    const double sealed=.957-(.128+.065*finish.repair)*paving::smooth(water);
    return base*grip+overlap*(sealed-grip);
}

// Normal acceleration from the smooth elevation profile. A centred grade
// difference averages over short transitions between the authored knots.
// Camber, kerb relief and tread oscillations do not contribute here.
inline double verticalCurvature(double s) {
    constexpr double span=8.;
    const auto before=profile::centreline(s-span).slope;
    const auto after=profile::centreline(s+span).slope;
    return (after-before)/(2.*span);
}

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
        const double y = setup.contactTrack(i<2)*(i%2==0 ? -.5 : .5);
        result.wheelX[i]=car.x + forwardX*x - forwardY*y;
        result.wheelY[i]=car.y + forwardY*x + forwardX*y;
        const auto p = track.project(result.wheelX[i],result.wheelY[i]);
        result.wheelS[i]=p.s;
        result.wheelOffset[i]=p.offset;
        const auto tyre = surfaceAt(p.s,p.offset);
        bed[i] = tyre.z - kerbCrown(p.s,p.offset>0.?1:-1)*tyre.kerb;
        const double axis=car.yaw-track.at(p.s).yaw;
        const double along=car.speed*std::cos(axis)-car.lateralSpeed*std::sin(axis);
        result.forces.normalAccel+=.25*verticalCurvature(p.s)*along*along;
        const double half=coachwork::TyreProfile::fitted(i<2).halfTread;
        const double length=car.wheels[i].patchHalfLength(half);
        const double angle=axis+car.roadWheelAngle(i);
        if(std::abs(p.offset)+half+.13>tyre.halfWidth) {
            // Approximate area as normal load / gauge pressure. Project
            // three longitudinal strips into local road space. The central
            // parabolic-pressure weight is 2/3, each outer weight is 1/6.
            const double dx=.7745966692414834*length*std::cos(angle);
            const double dy=.7745966692414834*length*std::sin(angle);
            const double across=(std::max)(.001,half*std::abs(std::cos(angle)));
            const double longitudinal=std::hypot(length*std::cos(angle),half*std::sin(angle));
            const double runoff=runoffCoverage(p.s,longitudinal,p.offset>0.?1:-1);
            const auto slice=[&](double k) {
                const double s=profile::station(p.s+k*dx);
                return treadStrip(s,p.offset+k*dy,profile::interpolate(s,profile::widths).value,
                                  across,result.forces.wetness,runoff);
            };
            const auto a=slice(-1.),b=slice(0.),c=slice(1.);
            const auto blend=[](double u,double v,double w) { return v+((u-v)+(w-v))/6.; };
            result.forces.friction[i]=blend(a.friction,b.friction,c.friction);
            result.forces.bump[i]=blend(a.bump,b.bump,c.bump);
            result.forces.rollingLoss[i]=blend(a.loss,b.loss,c.loss);
            result.forces.resistance+=.25*result.forces.rollingLoss[i];
            result.onKerb+=12.5*result.forces.bump[i];
            result.loose+=blend(a.loose,b.loose,c.loose);
            result.forces.gravelCover[i]=blend(a.gravel,b.gravel,c.gravel);
            result.forces.grassCover[i]=blend(a.grass,b.grass,c.grass);
        }
        // Keep the absolute kerb signal separate from signed settlement.
        paving::Drainage field{};
        paving::State layer{};
        if(std::abs(p.offset)<tyre.halfWidth){
            const double bump=paving::ripple(p.s,p.offset);
            result.forces.bump[i]+=bump;
            layer=paving::sample(p.s,p.offset,tyre.halfWidth,result.forces.wetness);
            field=paving::drainage(p.offset,tyre,layer,bump);
            result.forces.filmCorrection[i]=field.wet(result.forces.wetness)-result.forces.wetness;
        }
        const double film=result.forces.film(i);
        result.forces.friction[i]=pavementGrip(p.s,p.offset,tyre.halfWidth,film,
                     length,half,angle,result.forces.friction[i],&layer)*(1.-(.038+.018*film)*field.debris);
        result.wheelZ[i] = bed[i]+result.forces.bump[i]+car.wheels[i].lift;
        // The rendered wheel is at the current sample. Suspension travel
        // belongs to the previous one and may be at a mechanical stop.
        // Reconstruct from the common body plane to avoid one-tick kerb pops.
        body[i] = bed[i] - car.body.travel(x,y);
    }
    // Wheels track the local surface or lift clear. Cockpit and floor follow
    // sprung height. These visual angles never feed back into road gravity.
    const auto& h = body;
    const double front = .5*(h[0]+h[1]), rear = .5*(h[2]+h[3]);
    const double length = setup.frontArm + setup.rearArm;
    // Fit in the car's axes so the inside of a tight turn and off-axis travel
    // use the physical wheelbase, independent of the centreline arc length.
    result.forces.uphill = (bed[0]+bed[1]-bed[2]-bed[3])/(2.*length);
    const double widthSum=setup.contactTrack(true)+setup.contactTrack(false);
    result.forces.riseRight = (bed[1]-bed[0]+bed[3]-bed[2])/widthSum;
    result.z = (front*setup.rearArm + rear*setup.frontArm)/length;
    // Locate each central slider on the actual pavement, relative to the
    // wheel-bed plane. Seed from the nearest axle (unwrap across the line)
    // and refine along the tangent to avoid three global searches per tick.
    const auto middle=[&](int i) {
        return result.wheelS[i]+.5*std::remainder(result.wheelS[i+1]-result.wheelS[i],Circuit::Length);
    };
    const double aft=middle(2), span=std::remainder(middle(0)-aft,Circuit::Length);
    result.forces.hasSkidSamples=true;
    for(int i=0;i<3;++i) {
        const double x=GroundForces::skidStations[i], t=(x+setup.rearArm)/length;
        const double wx=car.x+forwardX*x, wy=car.y+forwardY*x;
        const auto seed=track.at(aft+t*span);
        const auto at=track.at(seed.station+(wx-seed.x)*std::cos(seed.yaw)+(wy-seed.y)*std::sin(seed.yaw));
        const double d=(wy-at.y)*std::cos(at.yaw)-(wx-at.x)*std::sin(at.yaw);
        const auto sample=surfaceAt(at.station,d);
        const double plane=.5*((1.-t)*(bed[2]+bed[3])+t*(bed[0]+bed[1]));
        const bool pavedPit=pitPavement(at.station) && d>0. && d<=18.5;
        const double width=hasRunoff(at.station,d<0.?-1:1)?14.:
            (kerbZone(at.station,d<0.?-1:1)>.06?10.:sample.halfWidth+1.1);
        result.solidSkid[i]=std::abs(d)<width || pavedPit;
        result.skidZ[i]=sample.z+(std::abs(d)<sample.halfWidth?paving::ripple(at.station,d):0.);
        result.forces.skidRise[i]=result.skidZ[i]-plane;
    }
    result.pitch = std::atan2(front-rear,length);
    result.roll = std::atan2(h[0]-h[1]+h[2]-h[3],widthSum);
    return result;
}
} // namespace shsim
