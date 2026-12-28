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
    double X=0.,Y=0.,Z=0.;
    FVector()=default;
    static FVector CrossProduct(FVector a,FVector b){
        return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};
    }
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
    bool roof=false,recess=false;
    int endSign=0,standEnd=0,pitEnd=0;
    shsim::TrackPoint bayOrigin{};
    void Quad(FVector a,FVector b,FVector c,FVector d,FVector n){
        const auto u=b-a,v=d-a;
        const double dot=(u.Y*v.Z-u.Z*v.Y)*n.X+(u.Z*v.X-u.X*v.Z)*n.Y+(u.X*v.Y-u.Y*v.X)*n.Z;
        check(std::isfinite(dot) && std::abs(dot)>1.e-7,"degenerate panel");
        for(auto pt:{a,b,c,d,(a+b+c+d)*.25}){
            const auto p=circuit.project(pt.X,pt.Y);
            const double dz=pt.Z-shsim::surfaceAt(p.s,p.offset).z;
            check(std::isfinite(dz) && dz>0.,"below grade");
            if(roof) {
                check(p.offset>17.54 && dz>7.1,"roof or service plant headroom");
                ++courtyard;
                continue;
            }
            check(p.offset< -14.95 || p.offset>19.02,"pit or road intrusion");
            // The terminal returns sit outside the 13 m bay. Count them
            // separately so no extra frame can conceal a missing shutter.
            const double along=(pt.X-bayOrigin.x)*std::cos(bayOrigin.yaw)
                              +(pt.Y-bayOrigin.y)*std::sin(bayOrigin.yaw);
            const bool terminal=endSign*along>6.5;
            if(p.offset<0.){
                if(terminal)++standEnd;
                else ++stand;
                continue;
            }
            // Rear wall and floor of the player garage span from -22.65
            // to +16.65 m relative to the pit station. Add half a metre.
            const double s=p.s-shsim::Session::boxS+(p.s<250.?shsim::Circuit::Length:0.);
            // The recessed piers share the exact jambs of modules 8..10.
            // Keep the extra 50 cm setback for the original outer facades.
            if(recess) {
                // The six doors extend 3 + 2.49 m from each bay centre.
                // Test their full clear span in the straight workshop frame.
                const auto origin=circuit.at(shsim::Session::boxS);
                const double x=(pt.X-origin.x)*std::cos(origin.yaw)+(pt.Y-origin.y)*std::sin(origin.yaw);
                check(std::abs(x+3.)>13.+3.+2.49,"recess crosses player door");
            }
            else check(s< -23.15 || s>17.15 || dz>8.2,"player workshop");
            if(terminal) ++pitEnd;
            else if(p.offset>31.) ++courtyard;
            else ++shutters;
        }
    }
};
#include "../Source/Shanghai/Private/ShanghaiStraightModels.inl"
#include "../Source/Shanghai/Private/ShanghaiPitShell.inl"
#include "../Source/Shanghai/Private/ShanghaiStraight.inl"
}

int main(){
    const shsim::Circuit circuit;
    int samples=0,returns=0;
    for(int bay=0;bay<31;++bay){
        FSurface skin{circuit};
        const auto station=circuit.at(-221.+13.*bay);
        skin.bayOrigin=station;
        skin.endSign=bay==0?-1:bay==30?1:0;
        ShanghaiStraight::Facades(station,bay,skin,skin,skin,skin,skin,skin);
        check(skin.stand>=120 && skin.courtyard>=85,"missing terrace or service elevation");
        const bool open=bay>=8 && bay<=10;
        const int expected=open ? 0 : bay==ShanghaiPitShell::StudioBay ? 70 : ((bay%2==0 || bay==15) ? 115 : 160);
        check(skin.shutters==expected,"unexpected shutter coverage");
        const int endSamples=skin.standEnd+skin.pitEnd;
        const int expectedEnd=skin.endSign?int(sizeof(StraightBake::EndFrameFaces)/sizeof(StraightBake::FFace))*5:0;
        check(endSamples==expectedEnd,"missing terminal panels or incorrect placement");
        if(skin.endSign)check(skin.standEnd>0 && skin.pitEnd>0,"missing stand or pit return");
        returns+=endSamples;
        samples+=skin.stand+skin.courtyard+skin.shutters;
        // Also test the centres of the new overhead and recessed panels.
        // Keep independent counters so they cannot hide a missing facade.
        FSurface deck{circuit}, garage{circuit};
        deck.roof=true;
        garage.recess=true;
        ShanghaiPitShell::Deck(station,bay,deck,deck,deck,deck);
        check(deck.courtyard>0,"empty roof bay");
        ShanghaiPitShell::Build(station,bay,garage,garage,garage,garage,garage,garage);
        check((garage.shutters==0)==open,"wrong player workshop recess");
    }
    check(samples<=13000,"main straight facade budget");
    std::printf("PASS: %d facade and %d end-frame samples, 31 bays, three clear garage openings\n",samples,returns);
}
