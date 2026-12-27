#pragma once
#include <cmath>
#include <algorithm>

namespace shsim::treadview {
// Visual compliance in cm. Limit travel before the bead and wheel fairing
// intersect. These are game tuning constants, independent of the force solver.
inline double crush(double load,double psi,bool front) {
    const double stiffness=(front?3450.:3900.)*std::clamp(psi/22.,.72,1.35);
    const double linear=std::max(load,0.)/stiffness;
    return linear/(1.+linear/3.3);
}
// Soft maximum of zero and the amount protruding through the road.
// The quadratic shoulder keeps the normal continuous without allowing
// the crown to cross the plane of contact.
inline double flatten(double depth,double travel) {
    const double over=depth-(36.-travel);
    return over>.18?over:over<-.18?0.:(over+.18)*(over+.18)/.72;
}
struct Sector {
    int cell;
    double blend;
};
inline Sector sector(double angle,int count) {
    const double u=(angle/6.283185307179586+.25)*count;
    const auto bin=static_cast<int>(std::floor(u));
    return {(bin%count+count)%count,u-bin};
}
// Mix side-specific crown and shoulder samples in tyre-local coordinates.
// Quantise only the optical channels. Radial loss uses the original value.
struct Scar {
    double wear,flat,blister;
    double lossCM()const{return .16*wear+.26*flat+.041*blister;}
    static unsigned char channel(double value) {
        return static_cast<unsigned char>(.5+255.*std::clamp(value,0.,1.));
    }
};
template<class Tyre>
inline Scar scars(const Tyre& tyre,int cell,double blend,double band) {
    const int next=(cell+1)%Tyre::sectors;
    const auto mix=[&](const auto& ring) {
        return ring[cell]+(ring[next]-ring[cell])*blend;
    };
    const auto across=[&](const auto& grid) {
        const double centre=mix(grid[1]);
        return centre+(mix(grid[band<0.?0:2])-centre)*std::abs(band);
    };
    return {across(tyre.wearPatch),mix(tyre.flatDepth),across(tyre.blisterPatch)};
}
inline double bulge(double depth) {
    const double t=std::clamp((depth-25.)/8.,0.,1.);
    return t*t*(3.-2.*t);
}
inline double grind(double watts) {
    return std::sqrt(std::clamp(watts/42000.,0.,1.));
}
inline double thump(double phase,double angular,double flat,double load) {
    const double rotation=std::clamp(std::abs(angular)/37.,0.,1.);
    return flat*rotation*std::clamp(load/3000.,0.,1.)*std::max(0.,(.5+.5*std::cos(phase)));
}
}
