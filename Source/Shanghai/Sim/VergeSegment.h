#pragma once
#include "VergeWake.h"

namespace shsim::field {
// The GPU clamps the reciprocal length at 20/m. Suppress sub-5 cm
// segments; the instantaneous contact mask already covers them. Retain
// both endpoints for the next link, including when stopped or reversing.
inline float projectedStrength(const Wake& wake,int i)
{
    const auto& a=i?wake.tail[i-1]:wake.head;
    const auto& b=wake.tail[i];
    const float dx=float(a.x)-float(b.x),dy=float(a.y)-float(b.y);
    return dx*dx+dy*dy>=.0025f?wake.strength(i):0.f;
}
}
