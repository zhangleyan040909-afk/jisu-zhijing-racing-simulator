#pragma once
#include <algorithm>
#include <cmath>

namespace shsim::daylight {
// Art calibration relative to the engine sky asset. Both direct and diffuse
// light are affected, including the real-time sky capture used by bodywork.
struct Air {float scattering, absorption, direction;};
inline Air aerosol(int preset,float film){
    const float x=std::clamp(film,0.f,1.f);
    const float cloud=x*x*(3.f-2.f*x);
    const float low=std::clamp(preset,0,2)*.5f;
    return { .0048f+.0021f*low+.009f*cloud,
             .00053f+.00019f*low+.00038f*cloud,
             .786f+.038f*low-.107f*cloud };
}
struct Meter {float ev,shoulder,highlight,shadow,bloom,local,blue;};
// Dot product is between camera axis and direction TO the sun. Use a
// broad lobe, avoiding a step in perceived exposure when the sun enters
// the picture. No per-frame accumulators or shot history.
inline Meter meter(float sun,float film,int preset){
    const float w=std::clamp(film,0.f,1.f);
    const float x=std::clamp((sun-.26f)/.74f,0.f,1.f);
    const float glint=x*x*(3.f-2.f*x)*(1.f-w);
    const float low=.5f*std::clamp(preset,0,2);
    // A highlight should roll into the sky rather than lifting the asphalt.
    // Retain soft shadow detail under a garage roof as the sun gets lower.
    return {-.102f-.187f*glint+.096f*w+.026f*low,
            .326f+.057f*glint+.023f*low,
            .686f-.145f*glint-.052f*w,.899f-.082f*glint-.051f*w,
            .093f+.097f*glint+.018f*w,
            1.055f-.032f*w-.034f*glint, .982f-.032f*low+.019f*w};
}
}
