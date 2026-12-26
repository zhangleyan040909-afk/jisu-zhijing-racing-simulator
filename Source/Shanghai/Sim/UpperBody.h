#pragma once
#include "BodyProfiles.h"

namespace shsim::coachwork {

// Distinguish the nominal slick tread from the inflated casing. Rear wheel dish
// keeps the outboard fastener just inside one metre on the project's common axle.
struct TyreProfile {
    double halfWidth, halfTread, dish;
    static constexpr double radius=.36, shoulder=.321;
    constexpr double inner() const { return halfWidth+dish; }
    constexpr double outer() const { return halfWidth-dish; }
    static constexpr TyreProfile fitted(bool front) {
        return front ? TyreProfile{.175,.1525,0.} : TyreProfile{.220,.2025,.033};
    }
    struct Point { double y,r; };
    Point corner(double t) const {
        const double a=1.5707963267948966*t;
        return {halfTread+(halfWidth-halfTread)*std::sin(a),
                shoulder+(radius-shoulder)*std::cos(a)};
    }
};

// Narrow the rear floor around the inboard edge of the wider casing before
// sweeping out to the floor fence. Keep control points shared with the mesh.
struct FloorGuide {
    static constexpr double rear=.522, transition=.533, exit=.538;
    static constexpr double endX=-1.182;
};

struct SkinPoint { double x,y,z; };

// Swept waist, raised cooling shoulders and low keel. Width, arc and rise are
// study curves shaped to the three 2024 launch cars, not factory coordinates.
struct EngineDeck {
    struct Ring { double x,z,w,h,p; };
    static constexpr int subdivisions=5, count=8*subdivisions+1, around=64;
    std::array<Ring,count> stations{};
    double valley, peakShift;
    explicit EngineDeck(const BodyProfile& style) {
        const bool blue=style.number==1, silver=style.number==44;
        valley=blue?.036:silver?.019:.012;
        peakShift=blue?.23:silver?.30:.36;
        const Ring key[]={
            {-2.089,.417,.121,.108,.59},
            {-1.905,.436,blue?.141:.154,blue?.135:.144,.69},
            {-1.668,.478,silver?.218:.201,blue?.154:silver?.191:.177,.65},
            {-1.424,.523,silver?.253:.234,blue?.191:silver?.227:.209,.65},
            {-1.191,.594,blue?.245:silver?.261:.267,style.shoulder-.496,.71},
            {-1.031,.631,blue?.231:silver?.248:.259,.36,.81},
            {-.928,.677,.219,.409,.78},
            {-.789,.693,.187,.374,.69},
            {-.738,.680,.165,.263,.62}};
        for(int i=0;i<8;++i)for(int j=0;j<subdivisions;++j) {
            const double t=double(j)/subdivisions,dx=key[i+1].x-key[i].x;
            auto sample=[&](double Ring::*m) {
                auto rate=[&](int k){return (key[k+1].*m-key[k].*m)/(key[k+1].x-key[k].x);};
                auto limit=[](double a,double b){return a*b<=0.?0.:2.*a*b/(a+b);};
                const double d=rate(i);
                const double a=i==0?d:limit(rate(i-1),d), b=i==7?d:limit(d,rate(i+1));
                return key[i].*m+dx*t*(d*t*(3.-2.*t)+(1.-t)*((1.-t)*a-t*b));
            };
            stations[i*subdivisions+j]={key[i].x+dx*t,sample(&Ring::z),sample(&Ring::w),sample(&Ring::h),sample(&Ring::p)};
        }
        stations.back()=key[8];
    }
    SkinPoint sample(int k,double arc) const {
        const Ring& r=stations[k];
        const double a=arc*6.283185307179586/around;
        const double u=std::sin(a),v=std::cos(a);
        auto shape=[&](double f){return std::copysign(std::pow(std::abs(f),r.p),f);};
        const double rise=std::sin(3.141592653589793*k/(count-1));
        const double q=(std::abs(u)-peakShift)/.21;
        return {r.x,r.w*shape(u),r.z+r.h*shape(v)-valley*rise*std::max(v,0.)*std::exp(-q*q)};
    }
};

// Horizontal profile through the chin, visor, forehead and crown, with a
// slightly forward-swept chin bar. Adjacent shell, trim and lens share samples.
struct HelmetShell {
    static constexpr int rows=24, around=64, eyeLower=9, eyeUpper=14;
    static SkinPoint sample(double row,double column) {
        const double t=row/rows,a=column*6.283185307179586/around;
        const double c=std::cos(a),s=std::sin(a),front=std::max(c,0.);
        const double taper=std::pow(std::sin(.32+t*2.77),.61);
        const double jaw=std::exp(-std::pow((t-.25)/.21,2));
        const double lens=std::clamp(std::min(row-eyeLower,eyeUpper-row),0.,1.);
        const double wrap=lens*std::min(1.,front*5.);
        return {-.486+.161*taper*c+.048*jaw*front*front+.004*wrap,
                (.139*taper+.002*wrap)*s,
                .725+.302*t-.018*front*jaw+.011*front*std::sin(t*3.141592653589793)};
    }
};

} // namespace shsim::coachwork
