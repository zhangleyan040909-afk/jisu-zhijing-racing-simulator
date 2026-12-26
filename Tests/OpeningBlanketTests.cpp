#include "../Source/Shanghai/Sim/OpeningBlanket.h"
#include <cstdio>
#include <cstdlib>
using shsim::boarding::Removal;
static void require(bool ok,const char *reason){
    if(!ok){ std::fprintf(stderr,"FAIL crew: %s\n",reason);std::exit(EXIT_FAILURE); }
}
int main(){
    for(int wheel=0;wheel<4;++wheel) {
        bool front=wheel<2;
        const auto tyre=shsim::coachwork::TyreProfile::fitted(front);
        for(int frame=0;frame<=510;++frame){
            const Removal r(frame/60.,wheel);
            require(r.pull==0.||r.grip==1.,"secure grip before displacement");
            require(r.fold==0.||r.pull==1.,"blanket free before fold");
            if(frame>=330) require(r.fold==1. && r.operatorY()>1.85,"clear the car");
            for(double side:{-1.,1.}){
                const auto hand=r.grasp(side);
                const double a=r.lean(wheel), b=r.roll();
                const double shoulderY=.054-.161*std::cos(a)-.378*std::sin(a);
                const double shoulderZ=.532-.161*std::sin(a)+.378*std::cos(a);
                const double wristY=hand.y+.092*std::cos(b)-.034*std::sin(b);
                const double wristZ=hand.z+.092*std::sin(b)+.034*std::cos(b);
                const double length=std::hypot(hand.x-.172*side,wristY-shoulderY,wristZ-shoulderZ);
                require(length<.6059 && length>.19,"two-link reach");
                if(r.pull>0.) {
                    require(std::abs(r.curl(side))<1.e-6,"close fingers before pulling");
                    require(std::abs(hand.x-side*Removal::handle)<1.e-9 &&
                        std::abs(hand.y+r.operatorY()-r.clothY()-Removal::depth)<1.e-9 &&
                        std::abs(hand.z+.018-r.gripZ())<1.e-9,"glove centred on pull bar");
                }
            }
            if(r.time<0. || r.time>4.65)continue;
            const auto shape=Removal::clothPose(r.clothFrame());
            for(int i=0;i<=Removal::arcs;++i)
                for(int j=0;j<=Removal::lanes;++j) {
                    auto p=shape.sample(front,i,j);
                    require(p.z+r.lift()+.36>.008,"floor clearance");
                    if(std::abs(p.y+r.clothY())<tyre.halfWidth+.001)
                        require(std::hypot(p.x+r.rootX(),p.z+r.lift())>tyre.radius+.003,"tread clearance");
                    if(i==Removal::arcs || j==Removal::lanes) continue;
                    auto q=shape.sample(front,i+1,j),s=shape.sample(front,i,j+1);
                    const double ax=q.x-p.x,ay=q.y-p.y,az=q.z-p.z;
                    const double bx=s.x-p.x,by=s.y-p.y,bz=s.z-p.z;
                    require(std::hypot(ay*bz-az*by,az*bx-ax*bz,ax*by-ay*bx)>1.e-5,"regular cloth grid");
                }
        }
    }
    std::puts("PASS boarding: four tyre envelopes, floor, reach and folded cloth topology");
}
