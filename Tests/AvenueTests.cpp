#include "../Source/Shanghai/Sim/Canopy.h"
#include "../Source/Shanghai/Sim/VenuePlan.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace {
void require(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"Avenue test failed: %s\n",why);std::exit(1);}
}
using Joint=shsim::TreeJoint;
double maxReplayError=0.;
double length(Joint a,Joint b){
    return std::hypot(std::hypot(a.x-b.x,a.y-b.y),a.z-b.z);
}
Joint interpolate(Joint a,Joint b,double t){
    return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t};
}
int check(int seed,double radius){
    const double phase=.7624*seed;
    const double h=radius*(2.56+.38*std::sin(phase*3.17));
    std::array<shsim::ArborFork,11> limbs{};
    int count=0;
    int byLeaf[2]={};
    unsigned sectors=0;
    auto emit=[&](const shsim::ArborFork& b){
        require(count<int(limbs.size()),"branch budget");
        limbs[count++]=b;
        const double level=b.stem.z/h;
        require(level>.24 && level<.58 && b.elbow.z>b.stem.z,"clear trunk");
        // Measure the attachment on the actual piecewise linear trunk,
        // not only on the analytical curve used to generate the fork.
        const double lo=level<=.279?.071:level<=.494?.279:.494;
        const double hi=level<=.279?.279:level<=.494?.494:.744;
        const auto trunk=interpolate(shsim::leader(h,radius,phase,lo),
                                     shsim::leader(h,radius,phase,hi),(level-lo)/(hi-lo));
        const double trunkRadius=(.039*radius+.027)*(1.13-1.25*level);
        require(length(trunk,b.stem)<.85*trunkRadius,"unattached branch collar");
        for(const auto& tip:{b.inside,b.outside}){
            require(tip.z>b.elbow.z && tip.z<h*.87,"ascending crown");
            require(std::hypot(tip.x,tip.y)<.89*radius,"reserved crown");
            require(length(b.elbow,tip)>.09*radius,"collapsed fork");
        }
        require(length(b.outside,b.inside)>.14*radius,"overlapping forks");
        require(b.light>=.55 && b.light<=1. && b.tile>=0 && b.tile<2,"leaf profile");
        ++byLeaf[b.tile];
        sectors|=1u<<((b.outside.x>b.stem.x?1:0)+(b.outside.y>b.stem.y?2:0));
    };
    shsim::avenueForks(h,radius,phase,emit);
    require(count>=10 && sectors==15 && byLeaf[0]>=3 && byLeaf[1]>=3,"open, balanced branch distribution");
    int replay=0;
    shsim::avenueForks(h,radius,phase,[&](const shsim::ArborFork& b){
        require(replay<count,"extra branch");
        const auto& original=limbs[replay];
        // Distinct emitters can compile to different libm sin/cos paths.
        // Measure all four joints in metres, including the trunk collar.
        require(original.tile==b.tile,"leaf identity changed");
        for(double error:{length(b.stem,original.stem),length(b.elbow,original.elbow),
                          length(b.outside,original.outside),length(b.inside,original.inside)}){
            if(!(error<=1.e-11)){
                std::fprintf(stderr,"seed %d branch %d error %.17g m\n",seed,replay,error);
                require(false,"unstable branch generation");
            }
            if(error>maxReplayError)maxReplayError=error;
        }
        ++replay;
    });
    require(replay==count,"unstable branch count");
    return count;
}
}
int main(){
    // Confirm all six Blender guides are routed to production. The
    // ordinary surveyed promenade has broad trees, so also probe narrow
    // trees and both fork counts across a synthetic windbreak.
    unsigned seen=0;
    for(int k=0;k<400;++k){
        const double phase=k*2.399963, h=10., r=k%3?3.:1.72;
        const int kind=2*int(shsim::crownShape(h,r,phase))+(std::sin(phase*1.47)>.03);
        seen|=1u<<kind;
        int n=0;
        shsim::avenueForks(h,r,phase,[&](const shsim::ArborFork& f){
            const auto* g=shsim::scaffold[kind]+n*3;
            require(g[0].z>0. && g[0].z<g[1].z && g[1].z<g[2].z,"invalid baked fork");
            require(std::abs(f.outside.z/h-g[1].z)<.019,"unexpected terminal height");
            const double span=std::hypot(f.outside.x-f.stem.x,f.outside.y-f.stem.y)/r;
            require(std::abs(span-std::hypot(g[1].x,g[1].y))<.075,"unexpected terminal offset");
            require(f.elbow.z>f.stem.z && f.outside.z>f.elbow.z && f.inside.z>f.elbow.z,"descending arm");
            ++n;
        });
        require(n==10+(kind%2),"wrong crown mesh");
    }
    require(seen==63u,"unused Blender growth guide");
    std::ifstream f("Content/Survey/Anting.sic",std::ios::binary);
    std::vector<std::uint8_t> raw((std::istreambuf_iterator<char>(f)),{});
    shsim::VenuePlan site;
    require(site.read(raw.data(),raw.size(),[](int,const auto*){}),"missing landscape survey");
    int trees=0,forks=0;
    site.forTrees([&](double x,double y,double r,int seed){
        if(y>=-80. || y<=-378. || x<=-250. || x>=370.)return;
        ++trees;forks+=check(seed,r);
    });
    require(trees>65 && forks<=1500,"promenade detail coverage");
    int samples=0;
    for(int seed=0;seed<4096;++seed)samples+=check(seed,1.+(seed%43)*.15);
    std::printf("PASS avenue %d forks on %d surveyed trees, %d additional fork samples, max drift %.17g m\n",
                forks,trees,samples,maxReplayError);
}
