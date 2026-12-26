#include "../Source/Shanghai/Sim/Canopy.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
static void require(bool condition,const char* label){
    if(!condition){std::fprintf(stderr,"Canopy QA failed %s\n",label);std::exit(1);}
}
int main(){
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
