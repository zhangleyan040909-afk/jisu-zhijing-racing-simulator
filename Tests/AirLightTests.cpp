#include "AirLight.h"
#include <cassert>
#include <iostream>
int main(){
    using namespace shsim::daylight;
    for(int p=0;p<3;++p){
        auto a=aerosol(p,0);
        for(int i=0;i<=100;++i){
            const float film=i*.01f;
            const auto b=aerosol(p,film);
            assert(b.scattering>=a.scattering && b.direction<=a.direction);
            assert(b.scattering<.02f && b.direction>.6f);
            a=b;
            auto m=meter(-1,film,p);
            for(int j=-100;j<=100;++j){
                auto n=meter(.01f*j,film,p);
                assert(m.ev>=n.ev && m.ev-n.ev<.004f);
                assert(n.bloom>=m.bloom && n.shoulder>=m.shoulder);
                assert(n.highlight<n.shadow && n.local<=1.1f);
                if(i==100)assert(n.ev==m.ev);
                m=n;
            }
        }
    }
    std::cout<<"PASS atmosphere and sun-facing exposure across 60903 directions and weather settings\n";
}
