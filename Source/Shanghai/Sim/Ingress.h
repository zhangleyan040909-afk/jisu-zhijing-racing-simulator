#pragma once
#include <algorithm>
#include <cmath>

namespace shsim::ingress {
// All coordinates are local centimetres. Phase is absolute on the film clock,
// so scrubbing, a skipped cut and a low frame rate use the same path.
inline double ease(double t,double a,double b) {
    const double s=std::clamp((t-a)/(b-a),0.,1.);
    return s*s*s*(10.+s*(-15.+6.*s));
}
struct Point { double x,y,z; };
struct Leg { Point ankle,knee,hip; double pitch; };
inline Leg step(double t,int foot) {
    const double time=t-(foot==0?0.:.48);
    const double side=foot==0?1.:-1.;
    const double over=ease(time,27.81,28.48);
    const double down=ease(time,28.29,28.99);
    const double pass=ease(time,28.86,29.65);
    const double tuck=ease(time,28.73,29.47);
    const double across=ease(time,28.27,28.78);
    // Keep the boot sole above the rail until the full boot is inboard.
    // Ankle height falls first, then the feet feed into the pedal tunnel.
    const Point ankle={-26.+5.*down+58.*pass,-82.+(82.+side*7.8)*over,
        113.+12.*std::sin(over*3.141592653589793)-70.*down+4.*pass};
    const double hipDown=ease(t,28.91,29.84);
    const double tilt=.14+.25*across+.87*tuck;
    const Point knee={ankle.x-42.*std::sin(tilt),
        ankle.y+(1.-tuck)*(-3.+side*1.8),ankle.z+42.*std::cos(tilt)};
    // Keep the femur length constant even at the apex of the swing.
    const Point aim={-43.+3.*hipDown-knee.x,side*8.6-23.*(1.-across)-knee.y,29.-46.*hipDown};
    const double scale=42./std::sqrt(aim.x*aim.x+aim.y*aim.y+aim.z*aim.z);
    return {ankle,knee,{knee.x+scale*aim.x,knee.y+scale*aim.y,knee.z+scale*aim.z},
            -11.*over+61.*tuck};
}
struct Coupling { double x,y,z,roll,pitch; };
inline Coupling column(double t) {
    if(t>=31.82)return {};
    const double raise=ease(t,30.54,31.29);
    const double lock=ease(t,31.26,31.72);
    const double snap=ease(t,31.67,31.73)*(1.-ease(t,31.73,31.82));
    return {-9.8+1.5*raise+8.3*lock+.26*snap,2.7*(1.-raise),-13.1*(1.-raise),
            8.6*(1.-raise)-2.1*(1.-lock),12.*(1.-raise)-.68*snap};
}
} // namespace shsim::ingress
