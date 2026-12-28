// Record actual high-resolution game components in their parked assembly.
// No UE SDK or art interchange libraries needed. See Sections.py.
#include <vector>
#include <memory>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <array>
#include <iomanip>
#include <string>
#include <random>
#include <stdexcept>
#include <cstdio>
#include "Sim/Vehicle.h"
#include "Sim/CasingShape.h"

using TCHAR=char;
using FName=const char*;

using int32=int;
constexpr double UE_DOUBLE_PI=3.141592653589793;
#define UE_ARRAY_COUNT(X) (sizeof(X)/sizeof(*(X)))
#define TEXT(X) X
constexpr int INDEX_NONE=-1;
struct FVector {
    double X=0,Y=0,Z=0;
    FVector()=default;
    FVector(double x,double y,double z):X(x),Y(y),Z(z){}
    static const FVector ZeroVector,UpVector,ForwardVector;
    static double DistSquared(FVector a,FVector b){const auto d=a-b;return DotProduct(d,d);}
    bool Equals(FVector p,double eps)const{return (*this-p).Size()<=eps;}
    friend FVector operator*(double k,FVector v){return v*k;}
    FVector operator*(double t)const{return {X*t,Y*t,Z*t};}
    FVector operator+(FVector p)const{return {X+p.X,Y+p.Y,Z+p.Z};}
    FVector operator-(FVector p)const{return {X-p.X,Y-p.Y,Z-p.Z};}
    FVector operator-()const{return {-X,-Y,-Z};}
    FVector& operator+=(FVector p){return *this=*this+p;}
    FVector& operator-=(FVector p){return *this=*this-p;}
    double Size()const{return std::sqrt(X*X+Y*Y+Z*Z);}
    FVector GetSafeNormal(double eps=1.e-8)const{return Size()*Size()>eps?*this*(1./Size()):ZeroVector;}
    FVector GetSafeNormal(double eps,FVector fallback)const{return Size()*Size()>eps?*this*(1./Size()):fallback;}
    static FVector CrossProduct(FVector a,FVector b){return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};}
    static double DotProduct(FVector a,FVector b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}
};
const FVector FVector::ZeroVector(0,0,0), FVector::UpVector(0,0,1),FVector::ForwardVector(1,0,0);
struct FVector2D {
    double X,Y;
    FVector2D()=default;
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
    int Abs(int n){return std::abs(n);}
    double Sqrt(double x){return std::sqrt(x);}
    int RoundToInt(double x){return int(std::round(x));}
    double Clamp(double x,double low,double high){return std::clamp(x,low,high);}
    double SmoothStep(double low,double high,double x){
        const double t=Clamp((x-low)/(high-low),0.,1.);
        return t*t*(3.-2.*t);
    }
    double Pow(double x,double y){return std::pow(x,y);}
    template<class T>T Lerp(T a,T b,double t){return a+(b-a)*t;}
    template<class T>T Min(T a,T b){return std::min(a,b);}
    template<class T>T Max(T a,T b){return std::max(a,b);}
    int CeilToInt(double p){return int(std::ceil(p));}
}
template<class T> void Swap(T& a,T& b){std::swap(a,b);}
template<int> struct TInlineAllocator{};
template<class T,class Allocator=void> struct TArray:std::vector<T>{
    void SetNum(int k){this->resize(k);}
    void SetNumUninitialized(int k){this->resize(k);}
    const T& Last()const{return this->back();}
    void Reserve(int count){this->reserve(count);}
    void Reset(){this->clear();}
    void Init(T value,int count){this->assign(count,value);}
    bool IsEmpty()const{return this->empty();}
    void Add(const T& value){this->push_back(value);}
    template<class... A>void Emplace(A... a){this->emplace_back(a...);}
    int Num()const{return static_cast<int>(this->size());}
    void Append(std::initializer_list<T> args){this->insert(this->end(),args);}
    void Append(const TArray<T>& args){this->insert(this->end(),args.begin(),args.end());}
};
struct FColor {FColor(int,int,int,int){}};
struct FLinearColor {
    static const FLinearColor Black;
    float r,g,b;
    FLinearColor(float R,float G,float B):r(R),g(G),b(B){}
};
const FLinearColor FLinearColor::Black(0,0,0);
struct FRotator{enum {ZeroRotator};};
struct UMaterialInterface{};
struct FProcMeshTangent{FProcMeshTangent()=default;FProcMeshTangent(FVector,bool){}};
// Seeded only to construct the hidden pickup and gravel sections. A fresh
// parked tread does not export either of these random meshes.
struct FRandomStream {
    std::minstd_rand gen;
    explicit FRandomStream(int seed):gen(seed){}
    double FRand(){return std::generate_canonical<double,24>(gen);}
};
template<class T>T* LoadObject(void*,const char*){return nullptr;}
struct UMaterialInstanceDynamic{
    template<class... Args>static auto* Create(Args...){static UMaterialInstanceDynamic instance; return &instance;}
    float K2_GetScalarParameterValue(const char*)const{return 3.f;}
    template<class... Args>void SetVectorParameterValue(Args...){}
    template<class... Args>void SetTextureParameterValue(Args...){}
    template<class... Args>void SetScalarParameterValue(Args...){}
};
template<class T>T* Cast(T* p){return p;}
#include "ShanghaiPanelMap.h"
struct Section {
    int slot;
    FLinearColor color;
    float layer,rough,metal;
    bool tyre;
    TArray<FVector> pos,normals;
    TArray<int> indices;
    bool visible=true;
    std::vector<ShanghaiPanel::FPatch> charts{};
};
template<class T>auto MakeShared(){return std::make_shared<T>();}
struct UProceduralMeshComponent {
    // The showroom is parked straight ahead, so the upright has translation only.
    struct Transform {FVector origin;FVector TransformPosition(FVector p)const{return origin+p;}};
    Transform GetRelativeTransform()const{return {origin};}
    struct Vertex {FVector Position;};
    struct SectionView {TArray<Vertex> ProcVertexBuffer;};
    SectionView view;
    const SectionView* GetProcMeshSection(int index){
        view.ProcVertexBuffer.Reset();
        for(auto p:section(index).pos)view.ProcVertexBuffer.Add(Vertex{p});
        return &view;
    }
    int GetNumSections()const{
        int count=0;
        for(const auto& item:sections)count=std::max(count,item.slot+1);
        return count;
    }
    FVector origin;
    std::vector<Section> sections;
    void SetRelativeLocation(FVector v){origin=v;}
    void SetRelativeLocationAndRotation(FVector v,int){origin=v;}
    auto* GetMaterial(int){return UMaterialInstanceDynamic::Create();}
    void SetMaterial(int,UMaterialInstanceDynamic*)const{}
    const UProceduralMeshComponent* operator->()const{return this;}
    Section& section(int slot){
        for(auto& s:sections)if(s.slot==slot)return s;
        throw std::runtime_error("unregistered component slot");
    }
    void CreateMeshSection(int slot,const TArray<FVector>& p,const TArray<int>& ix,
        const TArray<FVector>& n,const TArray<FVector2D>&,const TArray<FColor>&,
        const TArray<FProcMeshTangent>&,bool){
        // Linkage binds the dry carbon instance after its initial upload.
        if(slot==0 && sections.empty()){
            sections.push_back({slot,{.018f,.021f,.025f},1.f,.383f,0.f,false,p,n,ix});
            return;
        }
        // The same dry rubber as the sidewall. Copy before vector growth.
        const auto& side=section(0);
        sections.push_back({slot,side.color,side.layer,side.rough,side.metal,true,p,n,ix});
    }
    void SetMeshSectionVisible(int slot,bool visible){section(slot).visible=visible;}
    void UpdateMeshSection(int slot,const TArray<FVector>& p,const TArray<FVector>& n,
        const TArray<FVector2D>&,const TArray<FColor>&,const TArray<FProcMeshTangent>&){
        auto& s=section(slot);
        if(s.pos.size()!=p.size())throw std::runtime_error("topology changed during casing update");
        s.pos=p; s.normals=n;
    }
    void CreateMeshSection_LinearColor(int slot,const TArray<FVector>& p,const TArray<int>& ix,
        const TArray<FVector>& n,const TArray<FVector2D>&,const TArray<FLinearColor>&,
        const TArray<FProcMeshTangent>&,bool,bool){
        sections.push_back({slot,{.35f,.4f,.5f},0,.11f,.95f,false,p,n,ix});
    }
    // Preserve the original mesh stream. A sidecar stores sparse,
    // per-corner coordinates in metres before Blender welds vertices.
    void writeCharts(std::ofstream& out,const std::string& name)const{
        for(const auto& s:sections){
            if(!s.visible || s.charts.empty())continue;
            out<<name<<' '<<s.slot<<' '<<s.pos.size()<<' '<<s.indices.size()<<' '<<s.charts.size()<<'\n';
            for(const auto& chart:s.charts){
                out.write(reinterpret_cast<const char*>(&chart.First),sizeof(int32));
                for(auto uv:chart.Corner){
                    const float xy[]={float(.01*uv.X),float(.01*uv.Y)};
                    out.write(reinterpret_cast<const char*>(xy),sizeof(xy));
                }
            }
        }
    }
    void write(std::ofstream& out,std::string name){
        for (auto& s:sections) {
            if(!s.visible || s.indices.empty())continue;
            if(s.indices.size()%3)throw std::runtime_error("incomplete triangle");
            for(int i:s.indices)if(i<0 || i>=s.pos.Num())throw std::runtime_error("index outside mesh");
            for(auto p:s.pos)if(!std::isfinite(p.Size()))throw std::runtime_error("invalid position");
            for(auto n:s.normals)if(!(std::abs(n.Size()-1.)<1.e-5))throw std::runtime_error("invalid normal");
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
    ShanghaiPanel::FLayout Layout;
    #include "Methods.inl"
    void Upload(UProceduralMeshComponent* obj,int slot,UMaterialInterface*,FLinearColor color,
                float layer=0,float rough=.56f,float metal=0,bool tyre=false)const{
        Layout.Apply(Positions,Normals,[&](int index,FVector2D uv,FVector t,bool){
            if(!(std::abs(t.Size()-1.)<.00001 && std::abs(FVector::DotProduct(t,Normals[index]))<.00001
                  && std::isfinite(uv.X) && std::isfinite(uv.Y)))
                throw std::runtime_error("invalid coachwork chart");
        });
        obj->sections.push_back({slot,color,layer,rough,metal,tyre,Positions,Normals,Indices});
        obj->sections.back().charts=Layout.Patches;
    }
};
}
#include "Casing.inl"

struct AShanghaiCar {
    FShanghaiCasing Casings[4];
    struct {
        int paint;
        double wetness=0.;
        struct {shsim::VehicleSetup setup;} car;
        struct {double clock=0;} run;
    } Drive;
    TArray<UProceduralMeshComponent> Wheels,Deflectors,Calipers,Rotors;
    UProceduralMeshComponent chassis,flap,ram,RearFeed,RightMirrorFeed;
    UProceduralMeshComponent *Body=&chassis,*RearFlap=&flap,*FlapRam=&ram;
    UMaterialInterface *Paint=nullptr,*CoachPaint=nullptr,*MirrorPaint=nullptr;
    double FlapPosition{},FlapClock{};
    int ShownCompound{};
    std::shared_ptr<struct FShanghaiLinkage> Linkage;
    UProceduralMeshComponent links,*Wishbones=&links;
    void UpdateLinkage();
    bool CheckLinkage()const;
    void BuildCar(bool);
    void actuator(int team);
    void park(){
        // Static axle balance on level ground. Use the game's own load ->
        // shape -> normal update and hub drop. No wheel spin or slip.
        const auto& cfg=Drive.car.setup;
        for(int i=0;i<4;++i){
            auto& wheel=Wheels[i];
            shsim::WheelState tyre{};
            tyre.load=.5*cfg.mass*9.81*(i<2?cfg.rearArm:cfg.frontArm)/(cfg.frontArm+cfg.rearArm);
            const double drop=Casings[i].Update(&wheel,i,tyre,false);
            wheel.origin.Z-=drop;
            if(i<2){
                Deflectors[i].origin=wheel.origin;
                // UE binds the body's carbon instance after this guard
                // is created. Copy the same finish into the baked stream.
                auto& guard=Deflectors[i].section(0);
                const auto& carbon=chassis.section(1);
                guard.color=carbon.color; guard.layer=carbon.layer;
                guard.metal=carbon.metal; guard.rough=carbon.rough;
                auto& flash=Deflectors[i].section(1);
                const auto& trim=chassis.section(2);
                flash.color=trim.color; flash.layer=trim.layer;
                flash.metal=trim.metal; flash.rough=trim.rough;
            }
            const auto& crown=wheel.section(4);
            if(!crown.visible || crown.pos.empty() || wheel.section(5).visible || wheel.section(6).visible)
                throw std::runtime_error("inconsistent fresh tyre visibility");
            double low=1000.;
            for(auto p:crown.pos)low=std::min(low,p.Z+wheel.origin.Z);
            if(!(drop>0. && std::abs(low)<.015))throw std::runtime_error("wheel not seated on ground");
        }
    }
    void record(int team,std::string name,const std::string& folder){
        Wheels.resize(4);Deflectors.resize(2);Calipers.resize(4);Rotors.resize(4);
        Drive.paint=team;
        BuildCar(false);
        park();
        for(int k=0;k<4;++k)Calipers[k].origin=Wheels[k].origin;
        UpdateLinkage();
        if(!CheckLinkage())throw std::runtime_error("parked suspension not seated");
        std::ofstream out(folder+"/"+name+".mesh",std::ios::binary);
        out<<std::setprecision(7);
        chassis.write(out,"Body");flap.write(out,"DRS");
        links.write(out,"Linkage");
        actuator(team);
        ram.write(out,"Actuator");
        for(int i=0;i<4;++i){
            if(i<2)Deflectors[i].write(out,"Blade"+std::to_string(i));
            Wheels[i].write(out,"Wheel"+std::to_string(i));
            Rotors[i].origin=Calipers[i].origin=Wheels[i].origin;
            Calipers[i].write(out,"Caliper"+std::to_string(i));
            Rotors[i].write(out,"Rotor"+std::to_string(i));
        }
        out.close();
        if(!out)throw std::runtime_error("mesh stream failed");
        std::ofstream charts(folder+"/"+name+".paneluv",std::ios::binary);
        charts<<"ShanghaiPanel1 "<<name<<'\n';
        chassis.writeCharts(charts,"Body");
        flap.writeCharts(charts,"DRS");
        charts.close();
        if(!charts)throw std::runtime_error("panel coordinates failed");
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
int main(int argc,char** argv){
    const std::string folder=argc>1?argv[1]:".local/v70";
    int i=0;
    try{
        for(auto name:{"RB20","W15","SF24"}){
            AShanghaiCar{}.record(i++,name,folder);
            std::printf("PASS %s parked assembly, all four contact patches\n",name);
        }
    }catch(const std::exception& e){
        std::fprintf(stderr,"Export failed: %s\n",e.what());
        return 1;
    }
}
