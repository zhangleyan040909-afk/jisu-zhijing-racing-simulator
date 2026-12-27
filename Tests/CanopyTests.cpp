#include "../Source/Shanghai/Sim/Canopy.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
static void require(bool condition,const char* label){
    if(!condition){std::fprintf(stderr,"Canopy QA failed %s\n",label);std::exit(1);}
}
static void checkEdges(){
    int peak=0,shrubs=0,leaves=0;
    for(int id=0;id<=3735;++id){
        const double seed=id*2.39996;
        const bool narrow=id%6==1 || id%11==4;
        const double h=10.8+3.3*std::sin(seed)+1.92*std::cos(id*.53)+(narrow?2.6:0.);
        const double spread=h*((narrow?.19:.31)+.047*std::cos(seed*1.71));
        for(double d:{32.,72.,82.,101.}){
            int n=0;
            shsim::crownEdge(h,spread,seed,d,[&](const shsim::Spray& b){
                require(b.lift>b.halfWidth*std::abs(b.tilt) && b.z+b.lift>.5,"upright edge growth");
                require(b.tile>=0 && b.tile<3 && std::abs(b.warmth)<1.,"edge hue and tile");
                require(std::hypot(b.x,b.y)+b.halfWidth*1.04+b.reach+.016*b.flex<d-17.,"edge road buffer");
                require(b.brightness>.3 && b.brightness<1. && b.flex>0. && b.flex<6.,"edge light or flex");
                if(b.z<0.)++shrubs;
                else ++leaves;
                ++n;
            });
            require(n<=(d<72.?15:d<82.?11:d<101.?8:4),"edge tiers");
            peak=std::max(peak,n);
        }
    }
    require(shrubs>1000 && leaves>100000,"missing shrub or paired branch layer");
    int tufts=0,fill=0;
    auto checkClearance=[](const shsim::GrassCluster& c){
        const int side=c.offset<0?-1:1;
        for(int end:{-1,1}){
            const double s=c.station+c.along*end;
            require(s>=0. && s<shsim::Circuit::Length,"station seam");
            require(!(side>0 && shsim::pitPavement(s)) && !shsim::hasRunoff(s,side),"paved grass");
            const double edge=shsim::kerbZone(s,side)>0.?10.:shsim::surfaceAt(s).halfWidth+1.1;
            const double r=std::abs(c.offset+c.lateral*end);
            require(r>edge+.21*c.height+.01 && r<13.,"mowing line clearance");
        }
        require(c.height>.039 && c.height<.16 && c.along>.08 && c.tone>.5,"grass cluster");
    };
    shsim::vergeClusters([&](const shsim::GrassCluster& c){
        checkClearance(c);
        require(c.height>.044,"primary cluster");
        shsim::GrassCluster patch;
        if(shsim::vergeFill(c,patch)){checkClearance(patch);++fill;}
        ++tufts;
    });
    // Fill cards replace 39,582 individual blade vertices at high detail.
    require(fill>8800 && 4*fill<39582,"verge fill budget");
    std::printf("PASS: %d angled grass clumps replacing sparse blades\n",fill);
    // Up to 650 trackside trees plus two 25-tree garden rows.
    const int vertices=4*(tufts+700*peak);
    require(tufts>17000 && vertices<=120000,"world vegetation vertex allowance");
    std::printf("PASS: %d edge sprays, %d shrubs, %d grass clumps, at most %d extra vertices\n",
                leaves,shrubs,tufts,vertices);
}
int main(){
    checkEdges();
    int count=0,tiles[3]={},nearCount=0,farCount=0;
    for(int id=0;id<650;++id){
        const double p=id*2.39996;
        const double h=10.8+3.3*std::sin(p)+1.92*std::cos(p*.29);
        const double w=h*((id%6==1?.19:.31)+.047*std::cos(p*1.71));
        for(double d:{34.,74.,110.}){
            double top=0.;
            shsim::foliage(h,w,p,d,[&](const shsim::Spray& b){
                require(b.tile>=0&&b.tile<3,"atlas region");
                ++tiles[b.tile];++count;
                require(std::isfinite(b.azimuth+b.reach+b.halfWidth+b.flex+b.phase+b.brightness),"non-finite attribute");
                require(b.halfWidth>.025 && b.lift>.2 && b.flex>0 && b.flex<6.,"degenerate spray or wind");
                require(std::hypot(b.x,b.y)+b.halfWidth+b.reach+.1<d-17.,"clear shoulder");
                require(b.brightness>.3 && b.brightness<1.,"colour range");
                if(d==34.)++nearCount;
                if(d==110.)++farCount;
                top=std::max(top,b.z+b.lift);
            });
            require(top>.98*h && top<1.29*h,"crown envelope");
        }
    }
    require(nearCount==650*42 && farCount==650*15,"detail tiers");
    require(*std::min_element(tiles,tiles+3)>10000,"missing leaf profile");
    std::printf("PASS canopy %d independent branch samples, primary near-tier planes %d vertices\n",count,nearCount*4);
}
