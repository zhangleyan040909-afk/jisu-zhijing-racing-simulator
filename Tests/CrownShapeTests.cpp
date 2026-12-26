// Sample every tree family and both sides of the material detail thresholds.
#include "../Source/Shanghai/Sim/Canopy.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>

static void check(bool pass,const char* item){
    if(!pass){std::fprintf(stderr,"Crown failure: %s\n",item);std::exit(1);}
}
int main(){
    int family[3]={}, probes=0, peakCards=0;
    double span[3]={},tip[3]={},warmth[3]={};
    for(int seed=0;seed<=3735;++seed){
        const double p=seed*2.39996;
        const bool narrow=seed%6==1 || seed%11==4;
        const double h=10.8+3.3*std::sin(p)+1.92*std::cos(seed*.53)+(narrow?2.6:0.);
        const double w=h*((narrow?.19:.31)+.047*std::cos(p*1.71));
        const int species=int(shsim::crownShape(h,w,p));
        for(double d:{32.,72.,85.,93.,101.}){
            int cards=0;
            double top=0.,radius=0.,phaseLo=100.,phaseHi=-100.,tone=0.;
            shsim::foliage(h,w,p,d,[&](const shsim::Spray& s){
                ++probes;
                cards+=s.crossed?2:1;
                check(std::abs(s.warmth)<1.,"leaf hue range");
                check(s.lift*.951>s.halfWidth*std::abs(s.tilt),"inverted branch");
                // Include the wind shader's worst-case tip displacement.
                const double bound=std::hypot(s.x,s.y)+s.halfWidth+s.reach+.016*s.flex;
                check(bound<d-17.,"road buffer");
                if(s.z<0.){check(s.z+s.lift>.5,"buried understory");return;}
                phaseLo=std::min(phaseLo,s.phase);
                phaseHi=std::max(phaseHi,s.phase);
                radius=std::max(radius,bound);
                top=std::max(top,s.z+s.lift);
                tone+=s.warmth;
            });
            check(phaseHi-phaseLo<.91,"incoherent crown sway");
            check(top>.98*h && top<1.29*h,"tree height");
            check(cards<=(d<72.?64:d<85.?49:d<93.?37:d<101.?24:15),"card budget");
            peakCards=std::max(peakCards,cards);
            if(d==32.){
                ++family[species];
                span[species]+=radius/h;
                tip[species]+=top/h;
                warmth[species]+=tone/34.;
            }
        }
    }
    for(int i=0;i<3;++i){
        check(family[i]>650,"missing profile");
        span[i]/=family[i];tip[i]/=family[i];warmth[i]/=family[i];
    }
    check(span[0]<.65*span[1] && span[0]<.65*span[2],"spire breadth");
    check(tip[0]>tip[2]+.07 && tip[1]>tip[2]+.012,"fork and fan silhouette");
    check(warmth[0]<warmth[1] && warmth[1]<warmth[2],"palette order");
    std::printf("PASS %d branch samples. Spire/fork/fan %d/%d/%d. Max %d cards per tree.\n",
         probes,family[0],family[1],family[2],peakCards);
}
