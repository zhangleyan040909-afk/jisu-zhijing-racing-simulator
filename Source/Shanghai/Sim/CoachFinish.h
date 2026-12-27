#pragma once
#include <algorithm>
#include <cmath>

namespace shsim::coachwork {
// Optical estimates for the exposed films. Colour, base roughness and metal
// content of the livery still come from the Blender swatches in StudioSurface.
enum class FinishKind { paint, carbon, alloy, ink };
struct Lacquer {
    float coat, roughness;
    static Lacquer sample(int team, FinishKind kind, float water) {
        constexpr Lacquer body[] = {{.304f,.371f},{.766f,.196f},{.675f,.227f}};
        const Lacquer resin=team==0?Lacquer{.382f,.286f}:Lacquer{.428f,.265f};
        const Lacquer film = kind==FinishKind::carbon ? resin :
                             kind==FinishKind::alloy ? Lacquer{.06f,.287f} :
                             kind==FinishKind::ink ? Lacquer{.321f,.304f} :
                             body[std::clamp(team,0,2)];
        const float wet=std::clamp(water,0.f,1.f);
        return {film.coat+(.97f-film.coat)*wet,film.roughness+(.091f-film.roughness)*wet};
    }
};

// A quarter ellipse joins the upper and lower skins on the first 3.5% of
// each chord. Beyond the lip, the existing loft and the DRS locus are exact.
struct RolledFoil {
    static constexpr int steps=9;
    // The first arc point is mandatory on both levels of detail. On
    // steeply inclined foils, jumping to station 2 makes the first lower
    // chord face away from its shared leading-edge normal.
    static constexpr int station(int j,bool rival) {
        return rival && j>=2 ? j+2 : j;
    }
    static constexpr double start=.035;
    static constexpr double t(int j) {
        return j==0 ? 0. : j==1 ? .003 : j==2 ? .014 : j==3 ? start : (j-3)/6.;
    }
    struct Point {double u,z,du,dz;};
    static Point sample(int j,double side,double thickness) {
        constexpr double pi=3.141592653589793;
        const double u=t(j);
        if(!j) return {0.,0.,0.,side};
        const double d=std::max(0.,1.-u/start),edge=std::sqrt(1.-d*d);
        const double camber=side*.85-1.1;
        return {u,thickness*(side*.15*edge+camber*std::sin(pi*u)),1.,
                thickness*(side*.15*d/(start*edge)+camber*pi*std::cos(pi*u))};
    }
};

// Exhaust mouth, rolled lip, return and inner blacking. x increases into
// the pipe. The central beam opening stops outside the rolled metal rim.
struct ExhaustLip {
    static constexpr double cut=.083;
    struct Ring { double x, yRadius, zRadius; };
    inline static constexpr Ring profile[]={
        {-2.015,.061,.059},{-2.227,.067,.061},{-2.310,.071,.062},
        {-2.317,.072,.063},{-2.320,.0715,.0625},{-2.321,.070,.061},
        {-2.320,.0685,.0595},{-2.317,.068,.059},{-2.308,.067,.058},
        {-2.268,.064,.055},{-2.184,.060,.052}
    };
    static constexpr int count=sizeof(profile)/sizeof(profile[0]);
    static constexpr double axis(double x) { return .461-.017*(x+2.321); }
};
} // namespace shsim::coachwork
