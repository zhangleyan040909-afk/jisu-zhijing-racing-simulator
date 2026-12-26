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
    const double over=ease(time,27.69,28.26);
    const double down=ease(time,28.11,28.75);
    const double pass=ease(time,28.42,29.46);
    const double tuck=ease(time,28.47,29.40);
    // Keep the boot sole above the rail until the full boot is inboard.
    // Ankle height falls first, then the feet feed into the pedal tunnel.
    const Point ankle={-27.+4.*down+60.*pass,-82.+(82.+side*7.8)*over,
        112.+7.*std::sin(over*3.141592653589793)-65.*down-34.*(1.-ease(time,27.69,28.02))};
    const double hipDown=ease(t,28.84,29.82);
    const double tilt=-.24+.18*down+1.32*tuck;
    const Point knee={ankle.x-42.*std::sin(tilt),
        ankle.y+(1.-tuck)*(-1.6+side*.7),ankle.z+42.*std::cos(tilt)};
    // The pelvis leads the torso, behind both knees. Avoid singularities
    // near a vertical shin where the view can otherwise pass inside a thigh.
    const Point aim={-38.,-8.*(1.-down)+side*1.,5.+14.*down-36.*hipDown};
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
