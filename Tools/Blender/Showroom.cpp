// Record actual high-resolution game components in their parked assembly.
// No UE SDK or art interchange libraries needed. See Sections.py.
#include <vector>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <array>
#include <iomanip>
#include <string>

using int32=int;
constexpr double UE_DOUBLE_PI=3.141592653589793;
#define UE_ARRAY_COUNT(X) (sizeof(X)/sizeof(*(X)))
#define TEXT(X) X
constexpr int INDEX_NONE=-1;
struct FVector {
    double X=0,Y=0,Z=0;
    FVector()=default;
    FVector(double x,double y,double z):X(x),Y(y),Z(z){}
    static const FVector ZeroVector,UpVector;
    FVector operator*(double t)const{return {X*t,Y*t,Z*t};}
    FVector operator+(FVector p)const{return {X+p.X,Y+p.Y,Z+p.Z};}
    FVector operator-(FVector p)const{return {X-p.X,Y-p.Y,Z-p.Z};}
    FVector operator-()const{return {-X,-Y,-Z};}
    FVector& operator-=(FVector p){return *this=*this-p;}
    double Size()const{return std::sqrt(X*X+Y*Y+Z*Z);}
    FVector GetSafeNormal(double eps=1.e-8)const{return Size()*Size()>eps?*this*(1./Size()):ZeroVector;}
    static FVector CrossProduct(FVector a,FVector b){return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};}
    static double DotProduct(FVector a,FVector b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}
};
const FVector FVector::ZeroVector(0,0,0), FVector::UpVector(0,0,1);
struct FVector2D {
    double X,Y;
    FVector2D(double x,double y):X(x),Y(y){}
    FVector2D operator*(double t)const{return {X*t,Y*t};}
    FVector2D operator+(FVector2D p)const{return {X+p.X,Y+p.Y};}
    FVector2D operator-(FVector2D p)const{return {X-p.X,Y-p.Y};}
    double Size()const{return std::hypot(X,Y);}
    FVector2D GetSafeNormal()const{return *this*(1./Size());}
};
namespace FMath {
    double Cos(double t){return std::cos(t);}
    double Sin(double t){return std::sin(t);}
    double Abs(double t){return std::abs(t);}
    double Square(double t){return t*t;}
    double Pow(double x,double y){return std::pow(x,y);}
    template<class T>T Lerp(T a,T b,double t){return a+(b-a)*t;}
    template<class T>T Min(T a,T b){return std::min(a,b);}
    template<class T>T Max(T a,T b){return std::max(a,b);}
    int CeilToInt(double p){return int(std::ceil(p));}
}
template<class T> void Swap(T& a,T& b){std::swap(a,b);}
template<class T> struct TArray:std::vector<T>{
    void Add(const T& value){this->push_back(value);}
    template<class... A>void Emplace(A... a){this->emplace_back(a...);}
    int Num()const{return static_cast<int>(this->size());}
    void Append(std::initializer_list<T> args){this->insert(this->end(),args);}
    void Append(const TArray<T>& args){this->insert(this->end(),args.begin(),args.end());}
};
struct FLinearColor {
    float r,g,b;
    FLinearColor(float R,float G,float B):r(R),g(G),b(B){}
};
struct FRotator{enum {ZeroRotator};};
struct UMaterialInterface{};
struct FProcMeshTangent{};
struct UMaterialInstanceDynamic{
    template<class... Args>static auto* Create(Args...){static UMaterialInstanceDynamic instance; return &instance;}
    template<class... Args>void SetTextureParameterValue(Args...){}
    template<class... Args>void SetScalarParameterValue(Args...){}
};
template<class T>T* Cast(T* p){return p;}
struct Section {
    int slot;
    FLinearColor color;
    float layer,rough,metal;
    bool tyre;
    TArray<FVector> pos,normals;
    TArray<int> indices;
};
struct UProceduralMeshComponent {
    FVector origin;
    std::vector<Section> sections;
    void SetRelativeLocation(FVector v){origin=v;}
    void SetRelativeLocationAndRotation(FVector v,int){origin=v;}
    auto* GetMaterial(int){return UMaterialInstanceDynamic::Create();}
    void SetMaterial(int,UMaterialInstanceDynamic*){}
    void CreateMeshSection_LinearColor(int slot,const TArray<FVector>& p,const TArray<int>& ix,
        const TArray<FVector>& n,const TArray<FVector2D>&,const TArray<FLinearColor>&,
        const TArray<FProcMeshTangent>&,bool,bool){
        sections.push_back({slot,{.35f,.4f,.5f},0,.11f,.95f,false,p,n,ix});
    }
    void write(std::ofstream& out,std::string name){
        for (auto& s:sections) {
            if(s.indices.empty())continue;
            if(s.pos.size()!=s.normals.size())throw std::runtime_error("normal stream mismatch");
            auto c=s.color;
            out << name <<' '<<s.slot<<' '<<c.r<<' '<<c.g<<' '<<c.b<<' '<<s.layer<<' '<<s.rough<<' '
                <<s.metal<<' '<<s.tyre<<' '<<s.pos.size()<<' '<<s.indices.size()<<'\n';
            auto vec=[&](FVector a){
                float xyz[]={float(a.X),float(-a.Y),float(a.Z)};
                out.write(reinterpret_cast<const char*>(xyz),sizeof(xyz));
            };
            for(auto p:s.pos)vec((p+origin)*.01);
            for(auto n:s.normals)vec(n);
            out.write(reinterpret_cast<const char*>(s.indices.data()),s.indices.size()*sizeof(int));
        }
    }
    UProceduralMeshComponent* Get(){return this;}
    operator UProceduralMeshComponent*(){return this;}
};
namespace ShanghaiMesh {
struct FSurface {
    TArray<FVector> Positions,Normals;
    TArray<int> Indices,QuadStarts;
    #include "Methods.inl"
    void Upload(UProceduralMeshComponent* obj,int slot,UMaterialInterface*,FLinearColor color,
                float layer=0,float rough=.56f,float metal=0,bool tyre=false)const{
        obj->sections.push_back({slot,color,layer,rough,metal,tyre,Positions,Normals,Indices});
    }
};
}
struct AShanghaiCar {
    struct {
        int paint;
        struct {struct {double frontArm=1.84,rearArm=1.56,track=1.61;} setup;} car;
        struct {double clock=0;} run;
    } Drive;
    TArray<UProceduralMeshComponent> Wheels,Deflectors,Calipers,Rotors;
    UProceduralMeshComponent chassis,flap,ram,RearFeed,RightMirrorFeed;
    UProceduralMeshComponent *Body=&chassis,*RearFlap=&flap,*FlapRam=&ram;
    UMaterialInterface *Paint=nullptr,*CoachPaint=nullptr,*MirrorPaint=nullptr;
    double FlapPosition{},FlapClock{};
    int ShownCompound{};
    void BuildCar(bool);
    void actuator(int team);
    void record(int team,std::string name){
        Wheels.resize(4);Deflectors.resize(2);Calipers.resize(4);Rotors.resize(4);
        Drive.paint=team;
        BuildCar(false);
        std::ofstream out(".local/v70/"+name+".mesh",std::ios::binary);
        out<<std::setprecision(7);
        chassis.write(out,"Body");flap.write(out,"DRS");
        actuator(team);
        ram.write(out,"Actuator");
        for(int i=0;i<4;++i){
            if(i<2)Deflectors[i].write(out,"Blade"+std::to_string(i));
            Wheels[i].write(out,"Wheel"+std::to_string(i));
            Rotors[i].origin=Calipers[i].origin=Wheels[i].origin;
            Calipers[i].write(out,"Caliper"+std::to_string(i));
            Rotors[i].write(out,"Rotor"+std::to_string(i));
        }
        if(!out)throw std::runtime_error("mesh stream failed");
    }
};
#include "Builder.inl"

// Reconstruct the parked hydraulic ram from its moving local coordinates.
void AShanghaiCar::actuator(int team){
    using namespace ShanghaiCoachwork;
    const auto& tail=shsim::coachwork::profiles[team].tail;
    const auto root=RamRoot(tail), stroke=RamEye(tail,0.)-root;
    const auto x=stroke.GetSafeNormal(), y=FVector::CrossProduct(FVector::UpVector,x).GetSafeNormal();
    const auto z=FVector::CrossProduct(x,y);
    const double stretch=stroke.Size()/.2;
    ram.origin=root*100.;
    for(auto& mesh:ram.sections){
        for(auto& p:mesh.pos)p=x*(p.X*stretch)+y*p.Y+z*p.Z;
        for(auto& n:mesh.normals)n=(x*(n.X/stretch)+y*n.Y+z*n.Z).GetSafeNormal(1.e-18);
    }
}
int main(){
    int i=0;
    for(auto name:{"RB20","W15","SF24"})AShanghaiCar{}.record(i++,name);
}
