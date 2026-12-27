#include "../Source/Shanghai/Sim/Drive.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>

namespace {
void check(bool ok,const char* message) {
    if(!ok){ std::fprintf(stderr,"pavement failed %s\n",message);std::exit(1); }
}
}
int main(){
    using namespace shsim;
    using namespace shsim::paving;
    for(double s:{-121.,-73.,-5.,0.,72.,219.,5451.}){
        const double t=s+Circuit::Length;
        check(lineFraction(s)==lineFraction(t) && ripple(s,1.)==ripple(t,1.) &&
              sample(s,1.,8.,.7).grip==sample(t,1.,8.,.7).grip,"grid and start line wrap");
    }
    double peak=0.,maxStep=0.,maxChord=0.,least=1.,most=1.,previous=-40.;
    for(const auto& z:settlements) {
        check(z.centre-previous>30.,"ordered, separate repairs");
        previous=z.centre;
        for(double d:{-6.,-3.,0.,3.,6.}){
            const double mid=z.centre+z.phase*d;
            check(std::abs(ripple(mid,d))>.0005,"displaced lane");
            for(double edge:{mid-z.halfSpan,mid+z.halfSpan})
                check(std::abs(ripple(edge+.001,d)-ripple(edge-.001,d))<1.e-12,"smooth ends");
        }
    }
    for(int j=0;j<54510;++j){
        const double s=j*.1,w=surfaceAt(s).halfWidth;
        const double centre=lineFraction(s)*w;
        const auto dry=sample(s,centre+.82,w,0.);
        const auto rain=sample(s,centre+.82,w,.7);
        const auto unused=sample(s,centre+(centre<0.?2.2:-2.2),w,.7);
        check(dry.grip>1. && dry.grip<1.02 && rain.grip>.91 && rain.grip<.96 && unused.grip==1.,"lane response");
        check(sample(s,14.,w,.7).grip==1. && ripple(s,14.)==0.,"pit lane");
        least=(std::min)(least,rain.grip);
        most=(std::max)(most,dry.grip);
        for(double d:{-6.,-2.5,0.,2.5,6.}){
            const double h=ripple(s,d),a=3.*std::floor(s/3.);
            peak=(std::max)(peak,std::abs(h));
            maxStep=(std::max)(maxStep,std::abs(h-ripple(s+.1,d)));
            maxChord=(std::max)(maxChord,std::abs(h-(ripple(a,d)*(a+3.-s)+ripple(a+3.,d)*(s-a))/3.));
        }
    }
    check(peak<.0023 && maxStep<.00003 && maxChord<.00012,"relief and mesh chord");
    Drive drive;
    drive.reset();
    drive.place(128.,0.,40.);
    auto c=contactAt(drive.track,drive.car,.8);
    check(c.onKerb==0. && c.wheelZ[0]>.0018 && c.forces.bump[0]>.0018,"settlement is not kerb");
    check(c.forces.friction[0]<.96 && c.forces.friction[1]>.99,"split grip from line");
    check(std::abs(sample(0.,-.85,8.,.68).grip-sample(Circuit::Length,-.85,8.,.68).grip)<1.e-12,"timing seam");
    std::printf("PASS pavement zones %zu peak %.3f mm step %.4f mm chord %.3f mm dry %.5f wet %.5f\n",
        sizeof(settlements)/sizeof(Zone),peak*1000.,maxStep*1000.,maxChord*1000.,most,least);
}
