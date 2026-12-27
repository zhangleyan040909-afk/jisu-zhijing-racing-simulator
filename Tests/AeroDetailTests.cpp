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
    int samples=0,flaps=0;
    const double clearance=shsim::VehicleSetup{}.frontArm+std::hypot(.36,TyreProfile::fitted(true).inner());
    for(const auto& style:profiles){
        const auto& inlet=style.side;
        for(int k=0;k<=AeroLip::span;++k){
            const double u=k*2./AeroLip::span-1.;
            for(int j=0;j<=AeroLip::sections;++j){
                const auto p=AeroLip::sample(style,u,j);
                check(p.x>inlet.x-.151 && p.x<inlet.x+.106 && p.y>.30 && p.y<.85 && p.z>.31 && p.z<.58,"lip envelope");
                if(k) check(p.y>AeroLip::sample(style,u-2./AeroLip::span,j).y,"lip span order");
                if(j) {
                    const auto q=AeroLip::sample(style,u,j-1);
                    check(j<=4?p.x>q.x:p.x<q.x,"pressure and return surfaces");
                }
                ++samples;
            }
        }
        for(int k=0;k<=280;++k){
            const double u=k/280.;
            const auto a=frontFlap(style,u,3,false),b=frontFlap(style,u,3,true);
            check(a.x>b.x && a.z<b.z && b.z<.42,"upper flap chord and incidence");
            check(b.x>clearance,"upper flap clears steered tyre");
            const auto edge=style.front.sample(u,3,true);
            if(k==280)check(edge.x==b.x && edge.z==b.z,"root meets endplate");
            if(k==0 && style.number==44)check(a.x-b.x<style.front.chord*.25,"thin inboard W15 section");
            ++flaps;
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
    std::printf("Aero detail PASS  %d lip points, %d flap stations, %d lock segments\n",samples,flaps,WheelCover::steps);
}
