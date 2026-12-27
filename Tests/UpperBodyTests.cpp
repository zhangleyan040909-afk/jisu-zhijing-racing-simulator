#include "../Source/Shanghai/Sim/UpperBody.h"
#include "../Source/Shanghai/Sim/Vehicle.h"
#include <cstdio>
#include <cstdlib>

using namespace shsim::coachwork;
static void check(bool ok,const char* message) {
    if(!ok){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(EXIT_FAILURE);}
}
static double distance(SkinPoint a,SkinPoint b){return std::hypot(a.x-b.x,a.y-b.y,a.z-b.z);}
static void bounded(SkinPoint p,SkinPoint q,SkinPoint r) {
    const double x=q.x-p.x,y=q.y-p.y,z=q.z-p.z;
    const double u=r.x-p.x,v=r.y-p.y,w=r.z-p.z;
    check(std::hypot(y*w-z*v,z*u-x*w,x*v-y*u)>1.e-8,"nonzero surface normal");
}
int main(){
    const shsim::VehicleSetup chassis;
    check(chassis.frontArm+chassis.rearArm<=3.600,"wheelbase envelope");
    const double track=chassis.track;
    constexpr double maxRadius=TyreProfile::radius;
    check(maxRadius*2.<=.725 && std::abs(maxRadius-.36)<1.e-10,"dry tyre OD");
    for(bool front:{true,false}){
        const auto tyre=TyreProfile::fitted(front);
        check(tyre.halfWidth*2.>=(front?.345:.440) && tyre.halfWidth*2.<=(front?.375:.470),"mounted tyre width");
        check(std::abs(tyre.halfTread*2.-(front?.305:.405))<1.e-9,"nominal tread");
        check(std::abs(tyre.outer()-brakes(front).outer)<1.e-9,"stub axle width");
        check(track*.5+tyre.outer()+.0078<1.,"static outer nut envelope");
        for(int j=1;j<=90;++j) {
            const auto a=tyre.corner((j-1)/90.),b=tyre.corner(j/90.);
            check(b.y>a.y && b.r<a.r && b.y<=tyre.halfWidth+1.e-9 && b.r>=.321,"elliptical shoulder");
        }
    }
    check(std::max({FloorGuide::rear,FloorGuide::transition,FloorGuide::exit})+.01 <
          track*.5-TyreProfile::fitted(false).inner(),"inner barrel clears rear floor");
    check(FloorGuide::endX > -chassis.rearArm+maxRadius+.01,"floor flares ahead of rear tyre");
    double minFlank=1.,minFront=1.;
    int engine=0,helmet=0,clearances=0;
    for(const auto& style:profiles){
        // At each steering angle, bound the whole front wheel by the
        // longitudinal projection of the enclosing tread rectangle.
        for(int a=-38;a<=38;++a){
            const double rad=a*3.141592653589793/180.;
            const double tip=chassis.frontArm+maxRadius*std::cos(rad)+TyreProfile::fitted(true).inner()*std::abs(std::sin(rad));
            for(int i=0;i<=100;++i)for(int blade=0;blade<4;++blade){
                const auto edge=style.front.sample(i/100.,blade,true);
                minFront=std::min(minFront,edge.x-tip);
            }
        }
        EngineDeck deck(style);
        for(int k=0;k<EngineDeck::count;++k){
            const auto& ring=deck.stations[k];
            if(k)check(ring.x>deck.stations[k-1].x,"monotone cowl stations");
            for(int j=0;j<EngineDeck::around;++j){
                const auto p=deck.sample(k,j);
                check(p.z>.17 && p.z<1.115 && std::abs(p.y)<.28,"cowl bounds");
                check(distance(p,deck.sample(k,j+EngineDeck::around))<1.e-8,"continuous perimeter");
                const auto q=deck.sample(k,-j);
                check(std::abs(p.y+q.y)<1.e-8 && std::abs(p.z-q.z)<1.e-8,"symmetric shoulders");
                if(k)bounded(p,deck.sample(k-1,j),deck.sample(k,j+1));
                ++engine;
            }
        }
        // At every longitudinal slice intersecting the rear wheel, intersect
        // the sidepod with a conservative swept cylinder (including wheel travel).
        const PodLoft flank(style);
        for(int k=0;k<int(flank.rings.size())-1;++k)for(int j=0;j<PodLoft::around;++j)for(int n=0;n<=13;++n){
            const auto p=flank.vertex(k,j),q=flank.vertex(k+1,j);
            const double tangent=-chassis.rearArm+maxRadius;
            if(n==13 && !(p.x<tangent && q.x>tangent))continue;
            const double t=n==13?(tangent-p.x)/(q.x-p.x):n/12.;
            const double x=p.x+t*(q.x-p.x), y=p.y+t*(q.y-p.y);
            if(std::abs(x+chassis.rearArm)<=maxRadius+1.e-10) {
                check(y<track*.5-TyreProfile::fitted(false).inner(),"rear wheel does not enter pod");
                minFlank=std::min(minFlank,track*.5-TyreProfile::fitted(false).inner()-y);
                ++clearances;
            }
        }
    }
    for(int j=0;j<HelmetShell::around;++j)for(int k=0;k<=HelmetShell::rows;++k) {
        const auto p=HelmetShell::sample(k,j);
        check(p.x>-.68 && p.x<-.245 && std::abs(p.y)<.151 && p.z>.701 && p.z<1.033,"helmet bounds");
        if(k){
            check(p.z>HelmetShell::sample(k-1,j).z,"helmet section order");
            bounded(p,HelmetShell::sample(k-1,j),HelmetShell::sample(k,j+1));
        }
        for(int a=0;a<=40;++a) {
            const auto q=HaloPoint::at(a/40.);
            check(distance(p,{q.x,std::copysign(q.y,p.y),q.z})>.061,"helmet to halo clearance");
        }
        ++helmet;
    }
    check(minFront>.01 && minFlank>.006,"static clearance margin");
    std::printf("PASS: rear pod %.2f mm, front wing %.2f mm minimum sampled gap\n",minFlank*1000.,minFront*1000.);
    std::printf("PASS: 350/440 mm tyre casing, 305/405 mm tread, %d cowl and %d helmet nodes, %d wheel clearance samples\n",engine,helmet,clearances);
}
