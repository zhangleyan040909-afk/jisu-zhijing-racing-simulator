#pragma once
#include <algorithm>
#include <cmath>

namespace shsim::field {
struct Front {
    float coverage, extinction, baseKm, depthKm, direct, diffuse, penumbra;
};
inline Front front(int daylight,float wet,bool dawn)
{
    if(dawn)return {-.2f,.008f,1.7f,3.1f,1.f,1.f,0.f};
    const float t=std::clamp(wet*1.18f,0.f,1.f), cloud=t*t*(3.f-2.f*t);
    const float broken=daylight==0?-.103f:daylight==1?-.146f:-.183f;
    return {broken+.351f*cloud,.0105f+.009f*cloud,1.48f-.72f*cloud,3.8f+1.05f*cloud,
            .987f-.071f*cloud,1.04f+.19f*cloud,.12f+1.4f*cloud};
}

// A rolling polyline in circuit metres. Each old point ages independently
// even when the car stops. A reset removes the whole path, never bridging pits.
struct Wake {
    struct Point { double x=0,y=0,time=0; };
    Point head,tail[3];
    bool started=false;
    void update(double x,double y,double seconds)
    {
        const double dt=seconds-head.time;
        auto distance=[&](Point p){return std::hypot(p.x-x,p.y-y);};
        if(!started || dt<0 || dt>.45 || distance(head)>std::min(13.,.85+110.*dt)){
            started=true;
            for(auto& p:tail)p={x,y,seconds-10.};
        }else if(distance(tail[0])>2. || (distance(tail[0])>.32 && seconds-tail[0].time>.28)){
            tail[2]=tail[1]; tail[1]=tail[0]; tail[0]=head;
        }
        head={x,y,seconds};
    }
    float strength(int i) const
    {
        const double t=std::clamp(1.-(head.time-tail[i].time)/2.4,0.,1.);
        return float(t*t*(3.-2.*t));
    }
};
}
