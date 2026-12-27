#include "AtmosphereMotion.h"
#include <iostream>
#include <cassert>
int main() {
    using namespace shsim::ambient;
    for(int k=-900;k<900;k++){
        double x=k*.8,y=k*-.27;
        const double p=phase(x,y,k);
        assert(std::abs(p)<3.142);
        assert(std::abs(exposure(x,y,k))<=1.);
        assert(std::abs(std::sin(p)-std::sin(phase(x+.04,y,k)))<.013);
        // No discontinuity when either spatial wave rolls over.
        const double seat=audience(x,y,k);
        assert(std::abs(std::sin(seat)-std::sin(audience(x,y+.04,k)))<.0063);
    }
    for(int k=0;k<613;++k){
        assert(sway(k)>=.32 && sway(k)<=1.16);
        if(k%7==4 || k%11==6)assert(sway(k)<.4);
    }
    std::cout<<"Spatial wind, audience phase continuity and camera stability passed\n";
}
