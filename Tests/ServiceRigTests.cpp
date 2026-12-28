// Without UE, exercise the exact rig used in the live dynamic section update.
// The component retains its very first index buffers for all subsequent poses.
#include "../Source/Shanghai/Sim/TyreProfile.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {
using int32=int;
constexpr double UE_DOUBLE_PI=3.141592653589793;
struct FVector {
    double X,Y,Z;
    FVector()=default;
    FVector(double x,double y,double z):X(x),Y(y),Z(z){}
    static const FVector UpVector;
    FVector operator+(FVector v)const{return {X+v.X,Y+v.Y,Z+v.Z};}
    FVector operator-(FVector v)const{return {X-v.X,Y-v.Y,Z-v.Z};}
    FVector operator-()const{return {-X,-Y,-Z};}
    FVector operator*(double k)const{return {X*k,Y*k,Z*k};}
    double SizeSquared()const{return X*X+Y*Y+Z*Z;}
    double Size()const{return std::sqrt(SizeSquared());}
    static FVector CrossProduct(FVector a,FVector b){
        return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};
    }
    static double DotProduct(FVector a,FVector b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}
    FVector GetSafeNormal(double eps=1.e-8)const{return SizeSquared()>eps?*this*(1./Size()):FVector(0,0,0);}
};
const FVector FVector::UpVector{0,0,1};
namespace FMath {
    double Sin(double x){return std::sin(x);}
    double Cos(double x){return std::cos(x);}
    double Abs(double x){return std::abs(x);}
    double Max(double x,double y){return std::max(x,y);}
    double Sqrt(double x){return std::sqrt(x);}
    double Clamp(double x,double a,double b){return std::clamp(x,a,b);}
    double SmoothStep(double a,double b,double x){
        const double t=Clamp((x-a)/(b-a),0.,1.);
        return t*t*(3.-2.*t);
    }
    FVector Lerp(FVector a,FVector b,double t){return a+(b-a)*t;}
}
namespace ShanghaiMesh {
    template<class T> struct List: std::vector<T>{
        void Add(T x){this->push_back(x);}
        int Num()const{return static_cast<int>(this->size());}
        void Append(std::initializer_list<T> x){this->insert(this->end(),x);}
    };
    struct FSurface {
        List<FVector> Positions,Normals;
        List<int> Indices;
        // Wheels, fixtures and patches, as in the actual surface writer.
        void Quad(FVector a,FVector b,FVector c,FVector d,FVector out){
            FVector n=FVector::CrossProduct(d-a,b-a).GetSafeNormal(1.e-24);
            if(FVector::DotProduct(n,out)<0.){std::swap(d,b);n=-n;}
            int i=Positions.Num();
            for(auto p:{a,b,c,d}){Positions.Add(p*100.);Normals.Add(n);}
            Indices.Append({i,i+1,i+2,i,i+2,i+3});
        }
        void Box(FVector center,FVector half){
            const FVector x(half.X,0,0),y(0,half.Y,0),z(0,0,half.Z);
            for(double d:{-1.,1.}){
                auto p=center+x*d;
                Quad(p-y-z,p+y-z,p+y+z,p-y+z,x*d);
                p=center+y*d;
                Quad(p-x-z,p+x-z,p+x+z,p-x+z,y*d);
                p=center+z*d;
                Quad(p-x-y,p+x-y,p+x+y,p-x+y,z*d);
            }
        }
    };
}
#include "../Source/Shanghai/Private/ShanghaiCrewRig.inl"
void check(bool ok,int frame,int section,const char* message){
    if(!ok){std::fprintf(stderr,"Crew pose %d section %d: %s\n",frame,section,message);std::exit(1);}
}
#include "PortraitChecks.inl"
}

int main(){
    CheckPortraits();
    // Verify the UV2 pivot and the four guest actions in both stand frames.
    struct Rig {
        ShanghaiMesh::List<FVector> Positions;
        struct UV:std::vector<std::pair<double,double>>{
            void Emplace(double x,double y){emplace_back(x,y);}
        } LineUV;
    };
    for(double direction:{-1.,1.})for(int style=0;style<613;++style){
        const FVector right(direction,0,0),front(0,direction,0);
        const bool staff=style%17==0 && style%7!=4 && style%11!=6 && style%11!=0;
        const ShanghaiSpectators::FGuest guest({18.,27.,9.},right,front,style,true,false,staff);
        Rig rig;
        const auto centre=guest.Jaw*100.;
        rig.Positions.Add(centre+right*9.+FVector::UpVector*11.);
        rig.Positions.Add(centre+front*35.+right*7.+FVector::UpVector*39.);
        rig.Positions.Add(centre-FVector::UpVector*77.);
        guest.Rig(rig,0,front,right);
        const double role=guest.Phone?64.:guest.Clap?128.:guest.Cheer?192.:0.;
        check(rig.LineUV.size()==3 && rig.LineUV[0].first==direction*9. && rig.LineUV[0].second==0.,
              style,0,"neck pivot");
        check(rig.LineUV[1].first==(guest.Phone?role:direction*role) && rig.LineUV[1].second==(role?1.:0.) &&
              rig.LineUV[2].second==0.,style,0,"gesture mask");
    }
    using namespace ShanghaiService;
    // With the worker facing X, the two boot soles are either side of
    // Y=0. A stride must lift only the free boot, never the support foot.
    for(int step=-1;step<=1;++step){
        FSurface worker[NumParts];
        Mechanic(worker,{0,0,0},{.71,0,.6},.9,.95,.207,false,.6,step);
        double ground[2]={200.,200.};
        for(const FVector& v:worker[Carbon].Positions){
            const int side=v.Y>0.?1:0;
            ground[side]=std::min(ground[side],v.Z);
        }
        for(int side=0;side<2;++side){
            const bool raised=(side*2-1)==step;
            check(std::abs(ground[side]-(raised?7.6:.2))<.1,step,Carbon,"boot contact");
        }
    }
    std::array<std::vector<int>,NumParts> topology;
    int total=0,faces=0;
    for(int frame=0;frame<=75;++frame){
        const FStop stop(frame);
        FSurface parts[NumParts];
        for(double x:{1.84,-1.56})for(double s:{-1.,1.})stop.Corner(parts,x,.805*s);
        stop.Jack(parts,-1.);
        stop.Jack(parts,1.);
        total=faces=0;
        for(int j=0;j<NumParts;++j){
            const auto& p=parts[j];
            const auto& v=p.Positions;
            check(v.size()==p.Normals.size() && v.Num()>0,frame,j,"missing vertex stream");
            check(p.Indices.size()%3==0,frame,j,"broken triangle");
            if(frame==0)topology[j]=p.Indices;
            check(topology[j]==p.Indices,frame,j,"topology changed");
            for(auto n:p.Normals)check(std::abs(n.Size()-1.)<1.e-6,frame,j,"invalid normal");
            for(auto a:v)check(a.Z>=-.1 && a.Z<220. && std::abs(a.X)<610. && std::abs(a.Y)<400.,frame,j,"outside service apron");
            for(int k:p.Indices)check(k>=0 && k<v.Num(),frame,j,"invalid index");
            for(int k=0;k<p.Indices.Num();k+=3){
                const auto a=v[p.Indices[k]],b=v[p.Indices[k+1]],c=v[p.Indices[k+2]];
                const auto normal=FVector::CrossProduct(c-a,b-a);
                check(normal.Size()>1.e-7,frame,j,"collapsed facet");
            }
            total+=v.Num();faces+=p.Indices.Num()/3;
        }
        check(total<49000 && faces<65000,frame,-1,"dynamic mesh budget");
    }
    std::printf("PASS: 76 service poses, %d sections, %d vertices and %d triangles per stop pose\n",NumParts,total,faces);
}
