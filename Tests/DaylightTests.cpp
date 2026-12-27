#include "../Source/Shanghai/Sim/Daylight.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
void check(bool ok,const char* why)
{
    if(!ok){std::fprintf(stderr,"Daylight failure: %s\n",why);std::exit(1);}
}
}

int main()
{
    using shsim::daylight::sample;
    for(int preset=0;preset<3;++preset)
    {
        const auto dry=sample(preset,0.f);
        const auto rain=sample(preset,1.f);
        check(dry.sun.r>dry.sun.b && dry.fill.r<dry.fill.b,"warm key and cool skylight");
        check(dry.forward.r>0.f && rain.forward.r==0.f,"sun lobe under total cloud");
        check(dry.beam>5.f && rain.beam>0.f && rain.beam<.17f*dry.beam,"direct range");
        check(rain.ambient>dry.ambient && rain.ambient<3.f,"bounded cloud compensation");
        check(dry.sourceDegrees>=.5f && rain.sourceDegrees<6.f,"light source spread");
        check(dry.lowDensity>0.f && rain.lowDensity>10.f*dry.lowDensity,"low mist response");
        check(sample(preset,-.1f).density==dry.density &&
              sample(preset,1.1f).density==rain.density,"water clamp");
        auto prev=dry;
        for(int n=0;n<=100;++n)
        {
            const auto now=sample(preset,n*.01f);
            for(auto c:{now.sun,now.fill,now.ground,now.air,now.forward})
                for(float value:{c.r,c.g,c.b})
                    check(std::isfinite(value) && value>=0.f && value<=1.f,"finite linear colour");
            check(now.beam<=prev.beam && prev.beam-now.beam<.11f,"beam stepping");
            check(now.ambient>=prev.ambient && now.sourceDegrees>=prev.sourceDegrees,
                  "shadow transition");
            check(now.startCm<=prev.startCm && now.startCm>=1500.f &&
                  now.forwardStartCm>now.startCm,"visibility at the braking board");
            check(now.density>=prev.density && now.lowDensity>=prev.lowDensity &&
                  now.density+now.lowDensity<.064f,"mist transition");
            check(now.opacity>=prev.opacity && now.opacity<.9f,"distant silhouette");
            const auto opening=sample(preset,n*.01f,true);
            check(opening.lowDensity==0.f && opening.forward.r==0.f &&
                  opening.beam==8.16f*(1.f-.88f*(n*.01f)),"prologue grade");
            prev=now;
        }
    }
    check(sample(0,0.f).air.b>sample(2,0.f).air.b,"day and sunset separation");
    std::puts("PASS: 303 race lighting states, prologue reset and wetness limits");
}
