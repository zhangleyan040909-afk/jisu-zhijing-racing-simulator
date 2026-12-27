#include "../Source/Shanghai/Sim/Circuit.h"
#include "../Source/Shanghai/Sim/VenuePlan.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

static void require(bool value,const char* label){
    if(!value){std::fprintf(stderr,"Site failure: %s\n",label);std::exit(1);}
}
int main(){
    std::ifstream f("Content/Survey/Anting.sic",std::ios::binary);
    require(bool(f),"missing Blender export");
    std::vector<std::uint8_t> raw((std::istreambuf_iterator<char>(f)),{});
    shsim::Circuit path;
    shsim::VenuePlan plan;
    double minimum=9000.,waterArea=0.;
    int triangles=0,byMaterial[12]={};
    auto probe=[&](int id,const shsim::VenuePlan::Corner* p){
        ++triangles;++byMaterial[id];
        double x=0,y=0;
        for(int i=0;i<3;++i){
            minimum=std::min(minimum,std::abs(path.project(p[i].x,p[i].y).offset));
            require(p[i].z>-10. && p[i].z<36.,"height");
            x+=p[i].x;y+=p[i].y;
        }
        minimum=std::min(minimum,std::abs(path.project(x/3.,y/3.).offset));
        const double a=p[1].x-p[0].x,b=p[1].y-p[0].y,c=p[1].z-p[0].z;
        const double d=p[2].x-p[0].x,e=p[2].y-p[0].y,g=p[2].z-p[0].z;
        require(std::hypot(b*g-c*e,c*d-a*g,a*e-b*d)>1.e-7,"collapsed triangle");
        if(id==7){
            require(a*e-b*d<0. && std::abs(p[0].z-.69)<1.e-5 && c==0. && g==0.,"pond winding and level");
            waterArea+=.5*(b*d-a*e);
        }
    };
    require(plan.read(raw.data(),raw.size(),probe),"bad site");
    std::printf("Anting: %d triangles, %zu setbacks, %.2f m road margin, %.0f m2 water\n",
        triangles,plan.zoneCount(),minimum,waterArea);
    require(triangles>64000 && triangles<=97000 && plan.zoneCount()>600,"detail or budget");
    require(waterArea>25000 && minimum>22.,"wetland or track clearance");
    for(int i:byMaterial)require(i>0,"empty finish");
    require(plan.reserved(154.,-387.,2.) && !plan.reserved(0.,0.,19.),"forecourt mask");
    int visible=0;
    const int candidates=plan.forTrees([&](double x,double y,double radius,int){
        require(radius>=1. && radius<=8. && plan.reserved(x,y,0.),"tree marker");
        if(!(std::abs(x)<260. && y>-80. && y<210.) && std::abs(path.project(x,y).offset)>=34.)++visible;
    });
    std::printf("Avenue: %d/%d planted after track clearance\n",visible,candidates);
    require(visible>850 && candidates<1550,"tree budget");
    const auto noPartial=[](int,const shsim::VenuePlan::Corner*){require(false,"partial publication");};
    require(!plan.read(raw.data(),raw.size()-1,noPartial),"truncated");
    raw[raw.size()-31]=255;
    require(!plan.read(raw.data(),raw.size(),noPartial),"out of range palette");
}
