// Build the production tree generator without an editor or a graphics device.
#include "../Source/Shanghai/Sim/Canopy.h"
#include "../Source/Shanghai/Sim/AtmosphereMotion.h"
#include <cstdio>
#include <cstdlib>

namespace {
using int32=int;
struct FMath {
    static double Abs(double x){return std::abs(x);}
    static double Sin(double x){return std::sin(x);}
    static double Cos(double x){return std::cos(x);}
    static double Clamp(double x,double a,double b){return std::clamp(x,a,b);}
    static double SmoothStep(double a,double b,double x){
        const double t=Clamp((x-a)/(b-a),0.,1.);return t*t*(3.-2.*t);
    }
};
struct FVector {
    double X,Y,Z;
    static const FVector UpVector;
    FVector(double x,double y,double z):X(x),Y(y),Z(z){}
    FVector operator+(FVector b)const{return {X+b.X,Y+b.Y,Z+b.Z};}
    FVector operator-(FVector b)const{return {X-b.X,Y-b.Y,Z-b.Z};}
    FVector operator*(double f)const{return {X*f,Y*f,Z*f};}
    static double DotProduct(FVector a,FVector b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}
    static FVector CrossProduct(FVector a,FVector b){
        return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};
    }
    double Size()const{return std::sqrt(DotProduct(*this,*this));}
    FVector GetSafeNormal()const{return *this*(1./std::max(Size(),1.e-12));}
};
const FVector FVector::UpVector(0.,0.,1.);
struct FVector2D {double X,Y;FVector2D(double x,double y):X(x),Y(y){}};
struct FLinearColor {float R,G,B,A;FLinearColor(float r,float g,float b,float a):R(r),G(g),B(b),A(a){}};
template<class T> struct TArray:std::vector<T>{
    int Num()const{return int(this->size());}
    void Add(T v){this->push_back(v);}
    template<class... Args>void Emplace(Args... a){this->emplace_back(a...);}
    void Append(std::initializer_list<T> l){this->insert(this->end(),l);}
};
struct FSurface;
struct FProcMeshTangent {};
struct UMaterialInterface {};
struct UProceduralMeshComponent {
    template<class... A>void CreateMeshSection_LinearColor(const A&...){}
    void SetMaterial(int,UMaterialInterface*){}
};
template<class T>T* LoadObject(void*,const char*){return nullptr;}
FVector At(const shsim::TrackPoint& p,double d,double z){return {p.x,p.y+d,z};}
#define TEXT(x) x
#define UE_LOG(...) ((void)0)
#include "../Source/Shanghai/Private/ShanghaiFoliage.inl"
#undef UE_LOG
#undef TEXT

struct Bank {double Height(double x,double y)const{return .14*x-.08*y;}};
int peakFaces=0,peakPoints=0;
void tree(int seed){
    auto check=[&](bool ok,const char* why){
        if(!ok){std::fprintf(stderr,"Tree %d: %s\n",seed,why);std::exit(1);}
    };
    FCanopyMesh m;
    int wood=0;
    std::vector<FVector> tips;
    const double r=1.65+(seed%47)*.079,h=r*(2.25+.061*(seed%47));
    m.Specimen({0.,0.,0.},h,r,seed*2.39996,Bank{},seed%2!=0,
        [&](FVector a,FVector b,double root,double tip,double angle,int n){
            check((b-a).Size()>.001 && root>tip && tip>0. && std::isfinite(angle) && n>=3,"woody taper");
            wood+=2*n; // two rings of vertices, two triangles per facet in AvenueWood
            tips.push_back(b*100.);
        });
    const int count=m.Points.Num();
    check(count==m.Normals.Num() && count==m.UV.Num() && count==m.Tint.Num() &&
          count==m.Wind.Num() && m.Triangles.Num()%3==0,"mesh channel lengths");
    peakPoints=std::max(peakPoints,wood+count);
    peakFaces=std::max(peakFaces,wood+m.Triangles.Num()/3);
    check(peakPoints<=1650 && peakFaces<=1400,"single tree budget");
    for(int j=0;j<count;++j){
        const auto uv=m.UV[j],wind=m.Wind[j];
        check(std::isfinite(m.Points[j].Size()) && std::abs(m.Normals[j].Size()-1.)<1.e-8,"normal");
        check(uv.X>0. && uv.Y>0. && uv.X<1. && uv.Y<1. && (uv.X<.5 || uv.Y<.5),"leaf atlas");
        check(std::abs(wind.X)<=3.142 && wind.Y>=0. && wind.Y<4.,"wind envelope");
        const auto c=m.Tint[j];
        for(float v:{c.R,c.G,c.B})check(v>.05f && v<1.4f,"foliage tint");
    }
    for(int j=0;j<m.Triangles.Num();j+=3){
        auto point=[&](int k){return m.Points.at(m.Triangles[j+k]);};
        check(FVector::CrossProduct(point(1)-point(0),point(2)-point(0)).Size()>.01,"collapsed face");
    }
    int curved=0;
    for(int j=0;j<count;){
        check(j+3<count && m.Wind[j].Y==0. && m.Wind[j+1].Y==0.,"fixed base");
        if(m.Wind[j+2].Y>0.){j+=4;continue;}
        check(j+8<count && m.Wind[j+4].Y>0. && m.Wind[j+7].Y>m.Wind[j+4].Y,"bent tip");
        // Undo the atlas root inset on the centreline and find its wood joint.
        const auto base=m.Points[j+1],tip=m.Points[j+7];
        const auto joint=base+(tip-base)*.004;
        check(std::any_of(tips.begin(),tips.end(),[&](FVector p){return (joint-p).Size()<1.e-6;}),
              "detached shoot");
        check(m.Points[j+4].Z>(base.Z+tip.Z)*.5,"flat shoot");
        ++curved;j+=9;
    }
    check(curved==m.BentSprays && curved>=40 && curved<=44,"branch coverage");
}
}
int main(){
    for(int i=0;i<1024;++i)tree(i);
    std::printf("PASS 1024 specimen trees, up to %d vertices and %d triangles\n",peakPoints,peakFaces);
}
