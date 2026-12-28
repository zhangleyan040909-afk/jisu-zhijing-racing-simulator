#pragma once
#include <algorithm>

namespace shsim::daylight {

// Scene-linear art settings for Shanghai's existing exposure range, not a
// lux measurement. Keep them independent of frame rate and previous weather.
struct Colour {float r,g,b;};
struct Sky {
    Colour sun, fill, ground, air, forward;
    float beam, ambient, sourceDegrees;
    float density, lowDensity, startCm, opacity;
    float falloff, forwardExponent, forwardStartCm;
};

inline Sky sample(int preset,float water,bool opening=false)
{
    const float w=std::clamp(water,0.f,1.f);
    const auto mix=[](Colour a,Colour b,float t){
        return Colour{a.r+(b.r-a.r)*t,a.g+(b.g-a.g)*t,a.b+(b.b-a.b)*t};
    };
    constexpr Colour storm={.78f,.845f,1.f},grey={.68f,.742f,.84f};
    constexpr Colour damp={.049f,.053f,.061f},rain={.36f,.432f,.506f};
    // The prologue has a locked grade and a separate sun direction. Reset
    // both extra scattering terms on re-entry from a wet race.
    if(opening) return {
        mix({1.f,.692f,.401f},storm,w),mix({.772f,.861f,1.f},grey,w),
        mix({.083f,.089f,.071f},damp,w),mix({.363f,.407f,.496f},rain,w),{},
        8.16f*(1.f-.88f*w),1.42f+.77f*w,1.55f+5.15f*w,
        .0175f+.037f*w+.012f*w*w,0.f,2250.f*(1.f-.74f*w),.68f+.155f*w,
        .2f,4.f,10000.f
    };

    // Optical depth near the ground follows the water film. Cloud cover
    // approaches saturation sooner, so a damp track can still catch the sun.
    const float t=std::clamp(w/.90f,0.f,1.f);
    const float cover=t*t*(3.f-2.f*t);
    struct Day {
        Colour direct, diffuse, horizon;
        float key, sky, angle, haze, glow;
    };
    constexpr Day days[]={
        {{1.f,.936f,.826f},{.813f,.907f,1.f},{.363f,.443f,.556f},5.86f,1.34f,.57f,.0082f,.043f},
        {{1.f,.799f,.582f},{.798f,.894f,1.f},{.434f,.458f,.502f},7.24f,1.46f,.74f,.0116f,.058f},
        {{1.f,.635f,.388f},{.795f,.859f,1.f},{.467f,.345f,.257f},7.12f,1.63f,.92f,.0146f,.079f}
    };
    const Day& d=days[std::clamp(preset,0,2)];
    const float glow=d.glow*(1.f-cover);
    // Thin, cool upper haze keeps roof silhouettes legible. A second layer
    // pools around the low straight and decays faster up the raised corners.
    return {
        mix(d.direct,storm,cover),mix(d.diffuse,grey,cover),
        mix({.086f,.089f,.079f},damp,w),mix(d.horizon,rain,cover),
        {d.direct.r*glow,d.direct.g*glow,d.direct.b*glow},
        d.key*(1.f-.848f*cover),d.sky+.96f*cover,d.angle+4.63f*cover,
        d.haze+.023f*w,.0017f+.009f*w+.014f*w*w,
        5600.f-3890.f*w,.704f+.176f*w,.128f,22.f-14.f*cover,14300.f-7300.f*w
    };
}
} // namespace shsim::daylight
