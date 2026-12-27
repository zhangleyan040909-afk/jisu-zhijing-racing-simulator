#include "../Source/Shanghai/Sim/Circuit.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
static void require(bool Ok,const char* Name){
    if(!Ok){std::fprintf(stderr,"Periphery QA failed %s\n",Name);std::exit(1);}
}
using int32=int;
struct FVector{
    double X,Y,Z;
    FVector(double x,double y,double z):X(x),Y(y),Z(z){}
    FVector operator+(FVector B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
    FVector operator-(FVector B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
    FVector operator*(double S)const{return {X*S,Y*S,Z*S};}
    static const FVector UpVector;
};
const FVector FVector::UpVector{0,0,1};
struct FSurface{
    int Count=0;
    double X,Y,W,D;
    bool Foundation;
    void Check(FVector P){
        require(std::abs(P.X-X)<=W && std::abs(P.Y-Y)<=D && P.Z<70.,"lot envelope");
        if(P.Z<=-7.6) Foundation=true;
    }
    void Box(FVector C,FVector B){
        require(B.X>0 && B.Y>0 && B.Z>0,"positive extents");
        Check(C-B);Check(C+B);Count+=6;
    }
    void Quad(FVector A,FVector B,FVector C,FVector D0,FVector Out){
        Check(A);Check(B);Check(C);Check(D0);
        auto Facing=[&](FVector P,FVector Q){
            P=P-A;Q=Q-A;
            return (P.Y*Q.Z-P.Z*Q.Y)*Out.X+(P.Z*Q.X-P.X*Q.Z)*Out.Y+(P.X*Q.Y-P.Y*Q.X)*Out.Z;
        };
        require(Facing(B,C)*Facing(C,D0)>1.e-10,"nondegenerate coherent quad");
        ++Count;
    }
};
static void VenueBrace(FSurface& M,FVector A,FVector B,double){M.Check(A);M.Check(B);M.Count+=4;}
#include "../Source/Shanghai/Private/ShanghaiPeriphery.inl"
int main(){
    shsim::Circuit Circuit;
    const auto Plots=ShanghaiPeriphery::Plan(Circuit);
    FSurface M{};
    int Halls=0,Inner=0,Before=0;
    double Margin=10000.;
    for(const auto& P:Plots){
        M.X=P.X;M.Y=P.Y;M.W=P.HalfX;M.D=P.HalfY;M.Foundation=false;
        const double R=std::hypot(M.W,M.D);
        const double Belt=ShanghaiPeriphery::Radius(M.X,M.Y);
        Margin=std::min(Margin,std::abs(Circuit.project(M.X,M.Y).offset)-R);
        require(Belt+R/810.<=.91 || Belt-R/810.>=1.255,"shelterbelt");
        if(P.Hall)++Halls;
        if(Belt<.91)++Inner;
        for(const auto& Q:Plots)if(&Q!=&P){
            require(std::abs(Q.X-M.X)>=M.W+Q.HalfX+6. || std::abs(Q.Y-M.Y)>=M.D+Q.HalfY+6.,"service alley");
        }
        ShanghaiPeriphery::Build(P,M,M,M,M);
        require(M.Foundation,"floor coverage");
    }
    for(int I=0;I<89;++I){
        const int Floors=I%4 ? 6+(I*23)%13 : 3;
        Before+=24+2*(Floors-1+5)+(I%4==1?20:0);
    }
    std::printf("Periphery %zu lots, %d halls (%d inner), %.1f m buffer, %d quads vs %d, delta %d verts %d triangles\n",
        Plots.size(),Halls,Inner,Margin,M.Count,Before,4*(M.Count-Before),2*(M.Count-Before));
    require(Margin>130. && Halls>=75 && Inner>=3 && Plots.size()-Halls>=55,"district mix and clearance");
    require(M.Count-Before<=11250,"mesh budget");
}
