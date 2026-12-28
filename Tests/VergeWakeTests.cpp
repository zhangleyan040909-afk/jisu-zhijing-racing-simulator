#include "../Source/Shanghai/Sim/VergeSegment.h"
#include <cassert>
#include <cstdio>
int main()
{
    using namespace shsim::field;
    for(int p=0;p<3;++p){
        auto dry=front(p,0,false),cloud=dry;
        for(int i=1;i<=100;++i){
            const auto next=front(p,i*.01f,false);
            assert(next.coverage>=cloud.coverage && next.extinction>=cloud.extinction);
            assert(next.baseKm<=cloud.baseKm && next.baseKm>.7 && next.depthKm<5.);
            assert(next.direct<=cloud.direct && next.diffuse>=cloud.diffuse);
            cloud=next;
        }
        assert(cloud.coverage>dry.coverage && front(p,1,true).coverage==-.2f);
    }
    for(int rate:{30,60,120}){
        Wake w;
        for(int i=0;i<=rate;++i)w.update(30.*i/rate,5.,double(i)/rate);
        assert(w.strength(2)>.9 && w.tail[2].x<w.tail[1].x && w.tail[1].x<w.tail[0].x);
        w.update(600.,100.,1.01);
        for(int i=0;i<3;++i)assert(w.strength(i)==0 && w.tail[i].x==600.);
        for(int i=0;i<=4*rate;++i)w.update(600.,100.,1.02+double(i)/rate);
        assert(w.strength(0)==0.);
        for(auto p:w.tail)assert(p.x==600. && p.y==100.);
        w.update(0.,0.,0.);
        assert(w.strength(0)==0.);
    }
    Wake slow;
    slow.update(0.,0.,0.);
    for(int k=1;k<=180;++k){
        slow.update(.005*k,0.,k/60.);
        for(int j=0;j<3;++j){
            const auto& a=j?slow.tail[j-1]:slow.head;
            const auto& b=slow.tail[j];
            if(std::abs(a.x-b.x)<.0499)assert(projectedStrength(slow,j)==0);
            else if(std::abs(a.x-b.x)>.0501)assert(projectedStrength(slow,j)==slow.strength(j));
        }
    }
    assert(projectedStrength(slow,0)>0.f);
    puts("PASS 0.30 m/s at 60 Hz, suppress degenerate links without losing next segment");
    puts("PASS 303 sky states, 30/60/120 Hz tyre trail, teleport and time reset");
}
