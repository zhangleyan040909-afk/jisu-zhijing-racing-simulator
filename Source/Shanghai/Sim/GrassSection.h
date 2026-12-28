#pragma once
#include "Surface.h"

namespace shsim::sward {
inline constexpr bool active(double s){return s>=282. && s<5181.;}
// The wide outside terrace folds over at these inner hairpins.
inline constexpr bool active(double s,int side){
    return active(s) && !((s>=1545. && s<1608. && side>0) ||
                          (s>=3111. && s<3165. && side<0) ||
                          (s>=4761. && s<4827. && side>0));
}

// Same units and station intervals as the rendered soil bands. Use the
// exact wheel projection only on the outboard turf strips.
inline double toeWidth(double s,int side) {
    const double a=s+side*61.3;
    const double m=.5+.24*std::sin(a*.229)+.17*std::sin(a*.743)+.088*std::cos(a*1.842);
    return .085+.294*m;
}
inline double fraction(double toe,int i,bool inner,bool afterKerb) {
    const double narrow[]={0.,toe,1.};
    const double run[]={0.,toe,.49+.63*toe,1.-toe*1.42,1.};
    const double wide[]={0.,.5,1.-toe*1.42,1.};
    return inner?narrow[i]:afterKerb?run[i]:wide[i];
}
template<class Point> void reproject(const Circuit& circuit,Point& p) {
    const auto road=circuit.project(p.X,p.Y);
    p.Z=surfaceAt(road.s,road.offset).z;
}
}
