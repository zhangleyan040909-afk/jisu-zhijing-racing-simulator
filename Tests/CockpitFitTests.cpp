#include "../Source/Shanghai/Sim/CockpitFit.h"
#include <cstdio>
#include <cstdlib>
#include <iterator>

using namespace shsim::cockpit;
static void check(bool ok,const char* label) {
    if(!ok){std::fprintf(stderr,"FAIL %s\n",label);std::exit(EXIT_FAILURE);}
}

int main() {
    double clearance=1.;
    for(int k=0;k<int(std::size(seat));++k) {
        const auto& r=seat[k];
        check(!k || r.x>seat[k-1].x,"insert folds backwards");
        check(r.width>.100 && r.width<well[4].y,"invalid width");
        if(k<=buckle) check(r.web>.022 && r.web+.022<r.width,"belt outside insert");
        for(int j=0;j<=100;++j){
            const double y=r.width*j*.01;
            int i=1;
            while(well[i].y<y)++i;
            const auto a=well[i-1],b=well[i];
            const double floor=a.z+(b.z-a.z)*(y-a.y)/(b.y-a.y);
            const double z=surface(r,y);
            check(z==surface(r,-y) && std::isfinite(z),"asymmetric insert");
            clearance=std::min(clearance,z-floor);
        }
    }
    check(clearance>.015 && seat[buckle].z<.325 && well[5].z-seat[buckle].z>.3,
          "insufficient clearance or shallow recess");

    // Evaluate the visible motion at a low frame rate and the fastest
    // test cadence. A skip to power-complete must always leave zero offsets.
    for(int rate:{24,60,144,240})for(int k=0;k<rate*5;++k) {
        const double t=26.+double(k)/rate;
        const auto pose=brace(t);
        check(pose.out>=0. && pose.out<=1. && pose.curl>=0. && pose.curl<=1.,"brace bounds");
        if(t>=27.65 && t<=28.86)check(pose.out==0.,"hand drifts on halo");
        if(t>=27.78 && t<=28.74)check(pose.curl==1.,"incomplete finger hold");
        if(t<=26.90 || t>=29.77)check(pose.out==1. && pose.curl==0.,"offscreen reset");
    }
    double peak=0.;
    for(int rate:{24,30,60,144,240})for(int hand:{0,1}) {
        auto p=reach(30.,hand);
        for(int k=1;k<=8*rate;++k) {
            const double t=30.+double(k)/rate;
            auto v=reach(t,hand);
            check(v.forward>=p.forward && v.rise>=-10.61 && v.rise<=1.61,"approach bounds");
            check((hand==0?v.across<=0.:v.across>=0.) && std::abs(v.across)<8.,"lateral bounds");
            peak=std::max(peak,std::hypot(p.forward-v.forward,p.across-v.across,p.rise-v.rise)*rate);
            if(t>=(hand==0 ? 31.50 : 31.67))
                check(v.forward==0. && v.across==0. && v.rise==0. && v.roll==0.,"grip registration");
            p=v;
        }
    }
    check(peak<40. && reach(31.,0).rise>reach(31.,1).rise,"arrival order and speed");
    std::printf("Cockpit PASS  insert clearance %.1f mm   peak approach %.1f cm/s\n",clearance*1000.,peak);
}
