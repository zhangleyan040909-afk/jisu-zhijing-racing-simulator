#pragma once
#include <algorithm>

namespace shsim::coachwork::wing {
// The Blender mould stores the right-hand half, in vehicle space. 20 µm
// position steps. The top and underside share a single nose vertex.
inline constexpr int rows=41, around=29, back=14;
struct Node {
    short x,y,z,nx,ny,nz;
    unsigned char finish;
    constexpr double forward()const {return 2.5+x*.00002;}
    constexpr double outward()const {return .5+y*.00002;}
    constexpr double height()const {return z*.00002;}
};
inline constexpr int stations=33,rim=24;
struct PlateNode {
    short x,y,z;
    unsigned char finish;
    constexpr double forward()const{return 2.5+x*.00002;}
    constexpr double outward()const{return 1.+y*.00002;}
    constexpr double height()const{return z*.00002;}
};
#include "WingSkinData.inl"
using Blade=const Node[rows][around];

// Attach moving-flap hardware to the rendered edge, not an idealized chord.
struct Mount {double x,y,z;};
inline Mount attach(const Blade& blade,double span,int edge){
    const double pos=std::clamp(span,0.,1.)*(rows-1);
    const int k=std::min(rows-2,static_cast<int>(pos));
    const Node& a=blade[k][edge];
    const Node& b=blade[k+1][edge];
    const double u=pos-k;
    return {a.forward()+(b.forward()-a.forward())*u,
            a.outward()+(b.outward()-a.outward())*u,
            a.height()+(b.height()-a.height())*u};
}
} // namespace shsim::coachwork::wing
