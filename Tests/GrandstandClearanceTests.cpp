// Exercise the actual main-straight architectural meshes in road metres.
// Only the renderer calls below are replaced. Road shape and projection are shared.
#include "../Source/Shanghai/Sim/Surface.h"
#include "../Source/Shanghai/Sim/Session.h"
#include <cstdio>
#include <cstdlib>
namespace {
using int32=int;
namespace FMath {
    double Cos(double x){return std::cos(x);}
    double Sin(double x){return std::sin(x);}
}
struct FVector {
    double X,Y,Z;
    static const FVector UpVector;
    FVector(double x,double y,double z):X(x),Y(y),Z(z){}
    FVector operator+(FVector b)const{return {X+b.X,Y+b.Y,Z+b.Z};}
    FVector operator-(FVector b)const{return {X-b.X,Y-b.Y,Z-b.Z};}
    FVector operator*(double k)const{return {X*k,Y*k,Z*k};}
    FVector operator-()const{return {-X,-Y,-Z};}
};
const FVector FVector::UpVector(0.,0.,1.);
FVector At(const shsim::TrackPoint& p,double d,double h){
    return {p.x-std::sin(p.yaw)*d,p.y+std::cos(p.yaw)*d,shsim::surfaceAt(p.station,d).z+h};
}
void check(bool pass,const char* name){
    if(!pass){std::fprintf(stderr,"Facade clearance failure: %s\n",name);std::exit(1);}
}
struct FSurface {
    const shsim::Circuit& circuit;
    int stand=0,courtyard=0,shutters=0;
    void Quad(FVector a,FVector b,FVector c,FVector d,FVector n){
        const auto u=b-a,v=d-a;
        const double dot=(u.Y*v.Z-u.Z*v.Y)*n.X+(u.Z*v.X-u.X*v.Z)*n.Y+(u.X*v.Y-u.Y*v.X)*n.Z;
        check(std::isfinite(dot) && std::abs(dot)>1.e-7,"degenerate panel");
        for(auto pt:{a,b,c,d,(a+b+c+d)*.25}){
            const auto p=circuit.project(pt.X,pt.Y);
            const double dz=pt.Z-shsim::surfaceAt(p.s,p.offset).z;
            check(std::isfinite(dz) && dz>0.,"below grade");
            check(p.offset< -14.95 || p.offset>19.02,"pit or road intrusion");
            if(p.offset<0.){++stand;continue;}
            // Rear wall and floor of the player garage span from -22.65
            // to +16.65 m relative to the pit station. Add half a metre.
            const double s=p.s-shsim::Session::boxS+(p.s<250.?shsim::Circuit::Length:0.);
            check(s< -23.15 || s>17.15 || dz>8.2,"player workshop");
            if(p.offset>31.) ++courtyard;
            else ++shutters;
        }
    }
};
#include "../Source/Shanghai/Private/ShanghaiPitShell.inl"
#include "../Source/Shanghai/Private/ShanghaiStraight.inl"
}

int main(){
    const shsim::Circuit circuit;
    int samples=0;
    for(int bay=0;bay<31;++bay){
        FSurface skin{circuit};
        const auto station=circuit.at(-221.+13.*bay);
        ShanghaiStraight::Facades(station,bay,skin,skin,skin,skin,skin,skin);
        check(skin.stand>=120 && skin.courtyard>=85,"missing terrace or service elevation");
        const bool open=bay>=8 && bay<=10;
        const int expected=open ? 0 : (bay%2==0 ? 115 : 160);
        check(skin.shutters==expected,"unexpected shutter coverage");
        samples+=skin.stand+skin.courtyard+skin.shutters;
    }
    check(samples<=13000,"main straight facade budget");
    std::printf("PASS: %d facade corner and centre samples, 31 bays, three clear garage openings\n",samples);
}
