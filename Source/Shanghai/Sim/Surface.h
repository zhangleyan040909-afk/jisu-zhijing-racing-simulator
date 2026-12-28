#pragma once

#include "Circuit.h"
#include <algorithm>
#include <cmath>

namespace shsim {

// Metres. Grade rises along the lap, bank rises to the driver's right.
// Curb relief is sampled separately from the large-scale road gradient.
struct Surface {
    double z, grade, bank, halfWidth, kerb;
};

namespace profile {
inline double station(double s) {
    if (s >= 0. && s < Circuit::Length) return s;
    const double r = std::fmod(s, Circuit::Length);
    return r < 0. ? r + Circuit::Length : r;
}

struct Knot { double s, value; };
struct Sample { double value, slope; };

template<std::size_t N>
inline Sample interpolate(double s, const Knot (&points)[N]) {
    for (std::size_t i = 1; i < N; ++i) {
        const auto& a = points[i-1];
        const auto& b = points[i];
        if (s > b.s) continue;
        const double t = (s-a.s)/(b.s-a.s), span = b.value-a.value;
        return {a.value + span*t*t*(3.-2.*t), span*6.*t*(1.-t)/(b.s-a.s)};
    }
    return {points[N-1].value, 0.};
}

// Relative metres and dz/ds. The grade-constrained fit uses the vertical
// trends of the 2024 Shanghai qualifying position stream. The control line
// and pit lane share a level datum. See Docs/Circuit.md for exclusions.
struct Vertical {double s,z,g;};
inline constexpr Vertical elevation[] = {
    {0,0,0},{440,0,0},{470,0,0},{500,.45,.030},{690,6.15,.030},
    {750,7.05,0},{797,6.204,-.036},{824,4.638,-.080},{854,2.238,-.080},
    {905,.198,0},{980,.12,0},{1100,.085,0},{1210,.31,.0075},
    {1310,1.77,.008},{1390,2.06,0},{1510,1.15,-.012},
    {1620,.22,0},{1680,.26,.003},{1790,1.59,0},{1920,.55,-.011},
    {2010,.083,0},{2100,.125,0},{2190,.884,.016},{2320,2.58,0},
    {2380,2.45,-.0065},{2470,.91,-.019},{2550,.21,0},
    {2760,.182,0},{2940,.146,0},{3050,.22,.0018},{3110,.61,.013},
    {3210,2.91,.009},{3260,3.33,0},{3340,2.81,-.0084},
    {3460,1.88,-.0067},{3560,1.21,-.0051},{3680,.76,-.004},
    {3860,.094,-.0019},{3990,-.145,-.0015},{4280,-.35,0},
    {4550,-.115,.0018},{4770,.286,0},{4900,.20,0},{4990,.13,-.0008},
    {5050,0,0},{Circuit::Length,0,0}
};
inline Sample centreline(double s){
    s=station(s);
    int lo=0,hi=int(sizeof(elevation)/sizeof(Vertical))-1;
    while(hi-lo>1){
        const int mid=(lo+hi)/2;
        if(elevation[mid].s<=s)lo=mid;
        else hi=mid;
    }
    const auto a=elevation[lo],b=elevation[hi];
    const double l=b.s-a.s, t=(s-a.s)/l, d=(b.z-a.z)/l;
    const double p=3.*d-2.*a.g-b.g,q=a.g+b.g-2.*d;
    return {a.z+l*t*(a.g+t*(p+t*q)),a.g+t*(2.*p+3.*t*q)};
}
inline constexpr Knot camber[] = {
    {0,0}, {340,0}, {580,-.046}, {748,-.058}, {810,-.031}, {908,.036},
    {1040,.015}, {1150,0}, {1346,-.014}, {1430,0}, {1580,-.026},
    {1720,0}, {2023,.033}, {2170,0}, {2354,-.034}, {2547,.024}, {2655,.019},
    {2750,0}, {3020,0}, {3141,.035}, {3230,-.035}, {3410,-.065}, {3500,-.06},
    {3680,0}, {4650,0}, {4796,-.028}, {4880,-.012}, {5000,0}, {Circuit::Length,0}
};
inline constexpr Knot widths[] = {
    {0,8}, {240,8}, {535,8.2}, {845,7.65}, {1010,7.3}, {1350,7.1}, {1580,8.1},
    {1800,7.2}, {2340,7.3}, {2610,7.0}, {3141,8.1}, {3438,7.55}, {3710,7.1},
    {4500,7.1}, {4796,8.2}, {4950,7.65}, {5050,8}, {Circuit::Length,8}
};
struct KerbBand { double start, end; int side; };
inline constexpr KerbBand kerbs[] = {
    {410,545,-1}, {498,836,1}, {862,1030,-1}, {1015,1140,1}, {1300,1390,1},
    {1460,1560,-1}, {1558,1610,1}, {1622,1705,-1}, {1920,2120,-1}, {2250,2430,1},
    {2510,2585,-1}, {2620,2700,-1}, {2680,2790,1}, {3025,3120,1}, {3115,3175,-1},
    {3190,3275,1}, {3310,3500,1}, {3505,3610,-1}, {4625,4770,-1}, {4770,4825,1},
    {4830,4940,-1}, {5120,5200,-1}
};
} // namespace profile

inline double kerbZone(double s, int side) {
    s = profile::station(s);
    for (const auto& band : profile::kerbs) {
        if (s < band.start) break;
        if (s > band.end || band.side != side) continue;
        const double t = std::clamp((std::min)(s-band.start,band.end-s)/6.,0.,1.);
        return t*t*(3.-2.*t);
    }
    return 0.;
}

inline bool pitPavement(double s) { return s>=5049. || s<231.; }

namespace profile {
inline constexpr KerbBand runoffs[]={
    {438.,751.,-1}, {846.,1110.,1}, {1515.,1671.,-1}, {2511.,2598.,1},
    {3060.,3189.,1}, {3198.,3498.,-1}, {4710.,4905.,-1}
};
}

inline bool hasRunoff(double s, int side) {
    for(const auto& band:profile::runoffs)
        if(side==band.side && s>=band.start && s<band.end)return true;
    return false;
}

// Estimated crown heights in metres, not laser measurements. A shallow
// approach, raised inside and flatter exit share the same tapered edges.
// The road mesh, skid plane and footprint all use this profile.
inline double kerbCrown(double s,int side) {
    if(s>=4625. && s<=4940.)return side>0?.048:(s<4770.?.027:.031);
    if(s<1140.)return side>0?.040:.033;
    if(s<1800.)return side>0?.045:.030;
    if(s<2800.)return side>0?.036:.042;
    if(s<3700.)return side>0?.038:.034;
    return .032;
}

inline Surface surfaceAt(double station, double d = 0.) {
    const double s = profile::station(station);
    const auto h = profile::centreline(s);
    const auto tilt = profile::interpolate(s,profile::camber);
    const double width = profile::interpolate(s,profile::widths).value;
    const double t = (std::abs(d)-width)/1.10;
    const double k = (t>0. && t<1.) ? kerbZone(s,d>0.?1:-1)*4.*t*(1.-t) : 0.;
    const double lateral = std::clamp(d,-10.,10.);
    return {h.value + lateral*tilt.value + kerbCrown(s,d>0.?1:-1)*k, h.slope + lateral*tilt.slope,
            std::abs(d)<10. ? tilt.value : 0., width, k};
}
} // namespace shsim
