#include "Ingress.h"
#include <cstdio>
#include <cstdlib>
using namespace shsim::ingress;
static void check(bool ok,const char* message){ if(!ok){std::puts(message);std::exit(1);} }
static double span(Point a,Point b) {
    return std::sqrt((a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y)+(a.z-b.z)*(a.z-b.z));
}
int main(){
    for(int hz:{24,30,60,90,120,240}) {
        for(int side=0;side<2;++side){
            for(int i=0;i<=4*hz;++i){
                const double t=27.+double(i)/hz;
                const auto leg=step(t,side);
                check(std::abs(span(leg.knee,leg.hip)-42.)<1.e-6,"thigh length");
                check(std::abs(span(leg.ankle,leg.knee)-42.)<.3,"shin length");
                check(leg.hip.x<leg.knee.x-35.,"pelvis behind knee");
                if(leg.ankle.y>-39 && leg.ankle.y<-17)
                    check(leg.ankle.z>112.,"boot crosses above rail");
                if(leg.ankle.z<76.)check(std::abs(leg.ankle.y)<10.,"foot in tub before descent");
            }
        }
        for(int i=0;i<3*hz;++i){
            const auto c=column(30.+double(i)/hz);
            check(c.x>=-10 && c.x<=.27 && c.z<=0. && c.z>=-13.11,"spindle range");
        }
    }
    const auto parked=column(31.82);
    check(!parked.x&&!parked.y&&!parked.z&&!parked.pitch&&!parked.roll,"flush spline");
    check(step(28.34,0).ankle.y>0 && step(28.34,1).ankle.y<-40,"one boot at a time");
    std::puts("PASS two boot arcs, rail clearance, fixed lengths and column seating");
}
