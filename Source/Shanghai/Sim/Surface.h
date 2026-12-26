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

// See Docs/Circuit.md. Only total relief, extrema neighbourhoods and maximum
// gradients are public constraints. These control points are authored estimates.
inline constexpr Knot elevation[] = {
    {0,0}, {240,0}, {590,.4}, {790,4.4}, {880,-.4}, {1090,-1.1},
    {1490,.8}, {1700,-.65}, {2060,.6}, {2340,1.2}, {2610,-.85},
    {3005,.35}, {3170,-1.15}, {3440,2.1}, {3710,-.5}, {4280,-3.},
    {4750,-1.05}, {4930,.25}, {5050,0}, {Circuit::Length,0}
};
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

inline Surface surfaceAt(double station, double d = 0.) {
    const double s = profile::station(station);
    const auto h = profile::interpolate(s,profile::elevation);
    const auto tilt = profile::interpolate(s,profile::camber);
    const double width = profile::interpolate(s,profile::widths).value;
    const double t = (std::abs(d)-width)/1.10;
    const double k = (t>0. && t<1.) ? kerbZone(s,d>0.?1:-1)*4.*t*(1.-t) : 0.;
    const double lateral = std::clamp(d,-10.,10.);
    return {h.value + lateral*tilt.value + .04*k, h.slope + lateral*tilt.slope,
            std::abs(d)<10. ? tilt.value : 0., width, k};
}
} // namespace shsim
