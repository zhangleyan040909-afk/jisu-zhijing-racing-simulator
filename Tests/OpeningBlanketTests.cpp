#include "../Source/Shanghai/Sim/OpeningBlanket.h"
#include <cstdio>
#include <cstdlib>
using shsim::boarding::Removal;
static void require(bool ok,const char *reason){
    if(!ok){ std::fprintf(stderr,"FAIL crew: %s\n",reason);std::exit(EXIT_FAILURE); }
}
static void checkDynamics(bool front,bool right){
    using shsim::boarding::BlanketResponse;
    const BlanketResponse light(front,right,0.), loaded(front,right);
    const auto& mid=loaded.pose[138]; // both hems clear
    require(mid.sag>.55 && light.pose[138].sag==0.,"mass responds to gravity after release");
    require(loaded.pose[90].sag==0. && loaded.pose[61].trail<-.008,"tyre support and inertial lag");
    double maxTravel=0.;
    for(int k=1;k<=Removal::frames;++k) {
        const auto& p=loaded.pose[k];
        const auto& prior=loaded.pose[k-1];
        maxTravel=std::max(maxTravel,std::abs(p.bounce));
        require(std::isfinite(p.sag+p.trail+p.bounce) && std::abs(p.trail)<.074,"bounded damped motion");
        require(std::abs(p.sag-prior.sag)<.17 && std::abs(p.trail-prior.trail)<.011,"no one-frame pop");
    }
    const auto& end=loaded.pose.back();
    require(maxTravel>.002 && std::abs(end.trail)+std::abs(end.bounce)<.0004,"damped ringdown");
    // Seeking backwards, skipping and replay must address the same samples.
    for(int k:{263,51,117,216,160,51,288,117,34}){
        const auto early=Removal::clothPose(k);
        const auto& exact=Removal::dynamics(front,right,early.clothFrame());
        require(std::abs(exact.trail-loaded.pose[k].trail)<1.e-10 &&
            std::abs(exact.sag-loaded.pose[k].sag)<1.e-10,"seek matches fixed-step playback");
    }
}
int main(){
    for(bool front:{false,true})for(bool right:{false,true})checkDynamics(front,right);
    require(Removal(.61,0).curl(-1.)>Removal(.61,0).curl(1.),"independent leading hand");
    require(Removal(42.,0).clothFrame()==Removal::frames,"skip to end");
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
            if(r.time<0. || r.time>6.05)continue;
            const auto shape=Removal::clothPose(r.clothFrame());
            for(int i=0;i<=Removal::arcs;++i)
                for(int j=0;j<=Removal::lanes;++j) {
                    auto p=shape.sample(front,i,j);
                    require(p.z+r.lift()+.36>.008,"floor clearance");
                    if(std::abs(p.y+r.clothY())<tyre.halfWidth+.001)
                        require(std::hypot(p.x+r.rootX(),p.z+r.lift())>tyre.radius+.003,"tread clearance");
                    if(front && r.clothY()<.28 && std::abs(std::atan2(p.x,p.z))<1.01)
                        require(p.y+r.clothY()>-.117,"deflector and lining clearance");
                    if(i==Removal::arcs || j==Removal::lanes) continue;
                    auto q=shape.sample(front,i+1,j),s=shape.sample(front,i,j+1);
                    const double ax=q.x-p.x,ay=q.y-p.y,az=q.z-p.z;
                    const double bx=s.x-p.x,by=s.y-p.y,bz=s.z-p.z;
                    require(std::hypot(ay*bz-az*by,az*bx-ax*bz,ax*by-ay*bx)>1.e-5,"regular cloth grid");
                }
        }
    }
    std::puts("PASS boarding: inertial lag, release under gravity, damping, skips, reach, clearance and topology");
}
