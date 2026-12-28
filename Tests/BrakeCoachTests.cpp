#include "BrakeCoach.h"
#include <cassert>
#include <cstdio>
int main(){
    using Coach=shsim::BrakeCoach;
    for(int frames:{30,60,120,240}){
        Coach c;
        for(int i=0;i<frames*10;++i){
            const double t=double(i)/frames;
            c.sample(Coach::entry-10.+50.*t,t,50.,t>3.?.8:0.,t>3.&&t<=3.5?.9:0.,0.);
        }
        assert(std::abs(c.split-8.3)<1e-7 && !c.invalid && c.apexKph==180. && c.exitKph==180.);
        assert(c.brakeAt<=160. && c.brakeAt>=158. && std::abs(c.lockSeconds-.5)<1.e-7);
    }
    Coach c;
    c.sample(Coach::entry-1.,0.,25.,0.,0.,0.);
    c.sample(Coach::entry+1.,.08,25.,0.,0.,0.);
    c.sample(Coach::entry+2.,.12,25.,0.,0.,8.1);
    assert(c.invalid);
    std::puts("PASS T14 gates, first application, lock duration and track limits");
}
