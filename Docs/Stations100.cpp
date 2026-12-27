// Generate the local samples embedded in Profile100.html, one point per 5 m.
// c++ -std=c++17 -O2 -ISource/Shanghai/Sim Docs/Stations100.cpp -o stations
#include "Drive.h"
#include <cstdio>
int main() {
    shsim::Drive d;
    d.reset(0,0);
    std::puts("[");
    for(int i=0;i<=1091;++i){
        const int s=std::min(5451,i*5);
        const auto p=d.track.at(s);
        const auto bed=shsim::surfaceAt(s);
        d.place(s,0.,43.);
        const auto f=shsim::contactAt(d.track,d.car,.55).forces;
        std::printf("[%d,%.1f,%.1f,%.3f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f]%s\n",
            s,p.x,p.y,bed.z,100.*bed.grade,100.*bed.bank,
            f.film(0),f.film(1),f.film(2),f.film(3),f.friction[0],f.friction[1],i==1091?"":",");
    }
    std::puts("]");
}