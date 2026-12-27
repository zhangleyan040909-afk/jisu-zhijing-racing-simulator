#pragma once
#include <cmath>

namespace shsim::ambient {
// World metres. Use the same origin for all four corners, including at the
// phase wrap, so the GPU never interpolates the long way through a branch.
inline double phase(double x,double y,double seed) {
    return std::remainder(.32*x+.114*y+.26*std::sin(seed),6.283185307179586);
}
inline double exposure(double x,double y,double branch) {
    return .68*std::sin(.173*x-.119*y)+.32*std::cos(.42*y+.91*branch);
}
inline double audience(double x,double y,int style) {
    // A ripple along the seats. The fractional delay differs person to
    // person. Never assign separate phases to a hand and a phone.
    return std::remainder(.19*x+.155*y+.64*std::sin(style*2.367),6.283185307179586);
}
inline double sway(int style) {
    const bool phone=style%7==4 || style%11==6 || style%11==0;
    return phone?.32:style%4==3?1.16:style%3==2?.57:.82;
}
}
