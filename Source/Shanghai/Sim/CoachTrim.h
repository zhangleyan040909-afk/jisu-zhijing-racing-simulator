#pragma once
#include "BodyProfiles.h"

namespace shsim::coachwork::trim {
// Dimensions fitted to the existing lens, chassis and intake planes. The
// rear glass stays fixed, including the camera feed's lens registration.
struct Mirror {
    double crest, rake, crown, roll, trailing, reach;
    struct Rib { double x,y,z, chord,thickness; };
    Rib point(double u) const {
        // A gently bowed return over the centre, with both radiused tips
        // folded down into the housing. Taper the lip towards each tip.
        const double f=u*u, edge=f*f, fold=edge*edge;
        return {.240+rake*u+.020*edge,.569+u*(.132-.043*fold),
            crest-roll*edge-(crest-.735-roll)*fold+crown*u,
            .042+trailing-.015*edge,.0056+.0016*edge};
    }
};
inline constexpr Mirror mirror(int number) {
    return number==1?Mirror{.795,.015,.004,.014,.003,.302}:
          number==44?Mirror{.787,-.007,-.004,.019,-.006,.315}:
                     Mirror{.800,.004,.000,.011,.010,.291};
}

inline double radius(double t) {
    return .0285+.011*std::pow(1.-t,16)+.003*std::pow(t,10);
}

// Small longitudinal fairing on the outside edge of the halo. Flush at
// both ends and tallest just behind the forward bend of the rail.
inline double fairing(int number,double u) {
    const double bell=4.*u*(1.-u);
    return number==1?.016*bell*(.8+.4*u):number==44?.010*bell:.019*bell*(1.1-.3*u);
}

struct Shield {
    double angle, radius, inside, outside, skirt;
    static constexpr int steps=36;
};
inline Shield deflector(int number,double t) {
    const double bow=4.*t*(1.-t);
    const double span=number==1?1.555:number==44?1.471:1.613;
    const double shoulder=number==1?.013:number==44?.005:.018;
    return {-.928+t*span,.380+.003*bow,-.024-.003*bow,
        .026+.012*bow+shoulder*(1.-t),.021+.019*bow};
}
struct Fence { double x,z,leading,span; };
inline constexpr Fence edgeGuide(int number) {
    return number==1?Fence{2.366,.151,.176,.019}:
           number==44?Fence{2.397,.147,.139,.014}:
                      Fence{2.341,.166,.212,.017};
}
} // namespace shsim::coachwork::trim
