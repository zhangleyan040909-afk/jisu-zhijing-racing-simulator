#pragma once
#include "Meadow.h"

namespace shsim::meadow {
// Under the taller seed heads, keep a continuous layer of much shorter cut
// blades. One jittered sample per cell avoids exposed strips between tufts.
// Only the 3x3 foreground has this density. The next ring keeps a subset at
// identical positions, so backing away does not reshuffle the whole field.
template<class Emit>
inline void understorey(const Atlas& map,Tile tile,int quality,Emit emit){
    if(tile.tier<2 || !map.mayGrow(tile.x,tile.y,Tile::size))return;
    const int n=quality==2?76:quality==1?56:30;
    const int stride=tile.tier==3?1:2;
    constexpr double side=Tile::size;
    const auto key=mix(std::uint32_t(tile.x)*138713341u+std::uint32_t(tile.y)*421081447u);
    for(int j=0;j<n;j+=stride)for(int i=0;i<n;i+=stride){
        Seeds rng{mix(key+std::uint32_t(j*n+i))};
        const double x=side*(tile.x+(i+.06+.88*rng.get())/n);
        const double y=side*(tile.y+(j+.06+.88*rng.get())/n);
        Hit g;
        if(!map.sample(x,y,g))continue;
        const bool edge=g.kind==Kind::Margin;
        const bool shortCut=edge || g.kind==Kind::Garden;
        const double h=(shortCut?.054:.094)*(.69+.57*rng.get());
        const double theta=rng.get()*6.283185307;
        const double w=(.122+.085*rng.get())*(shortCut?.77:1.);
        const double dx=w*std::cos(theta),dy=w*std::sin(theta);
        Hit a,b;
        if(!map.sample(x-dx,y-dy,a) || !map.sample(x+dx,y+dy,b))continue;
        const double mid=.5*(a.z+b.z);
        if(std::abs(a.z-b.z)>1.66*w || std::abs(mid-g.z)>.009)continue;
        // Compare the local tangent with both real end samples at cut banks.
        const double dz=(b.z-a.z)*.5;
        if(std::abs(dz-dx*g.dx-dy*g.dy)>.027)continue;
        const double patch=.19*std::sin(.84*x+.137*y)+.17*std::cos(.407*y-.184*x);
        const double tone=(g.shade?.445:.594)+patch*.29+.145*rng.get();
        emit(Clump{{x,y,mid-.011},{dx,dy,dz},h*(1.+patch*.51),tone,theta,
                    .07+.35*rng.get()+.73*patch,0,false});
    }
}
}
