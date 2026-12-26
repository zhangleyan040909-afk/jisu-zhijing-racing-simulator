#include "../Source/Shanghai/Sim/AeroDetail.h"
#include "../Source/Shanghai/Sim/TyreProfile.h"
#include "../Source/Shanghai/Sim/Vehicle.h"
#include <cstdio>
#include <cstdlib>

using namespace shsim::coachwork;
static void check(bool ok,const char* purpose){
    if(!ok){std::fprintf(stderr,"FAIL: %s\n",purpose);std::exit(EXIT_FAILURE);}
}

int main(){
    const auto& inlet=profiles[0].side;
    int samples=0;
    for(int k=0;k<=AeroLip::span;++k){
        const double u=k*2./AeroLip::span-1.;
        for(int j=0;j<=AeroLip::sections;++j){
            const auto p=AeroLip::rb20(inlet,u,j);
            check(p.x>.3 && p.x<=.522 && p.y>.336 && p.y<.815 && p.z>.499 && p.z<.572,"brow envelope");
            if(k) check(p.y>AeroLip::rb20(inlet,u-2./AeroLip::span,j).y,"brow span order");
            if(j) {
                const auto q=AeroLip::rb20(inlet,u,j-1);
                check(j<=4?p.x>q.x:p.x<q.x,"pressure and return surfaces");
            }
            ++samples;
        }
    }
    for(bool front:{false,true}){
        const auto tyre=TyreProfile::fitted(front);
        const double axis=shsim::VehicleSetup{}.track*.5+tyre.outer();
        check(axis+WheelCover::height+WheelCover::paint<1.,"wheel lock projects beyond one metre");
    }
    for(int j=0;j<WheelCover::steps;++j){
        const double r=WheelCover::radius(j);
        check(r>=.029 && r<.033 && r==WheelCover::radius(j+4),"12-spline lock");
    }
    check(std::abs(WheelCover::face(.201)+.010)<1.e-9 && std::abs(WheelCover::face(.084)+.022)<1.e-9,"disc endpoints");
    std::printf("Aero detail PASS  %d lip points, %d lock segments\n",samples,WheelCover::steps);
}
