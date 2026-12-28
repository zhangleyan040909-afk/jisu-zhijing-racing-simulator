// Record the same grass calls as the runtime generator, without the UE SDK.
#include "../Source/Shanghai/Sim/Canopy.h"
#include <cstdio>
#include <cstdlib>
#include <chrono>

namespace verge {
using int32=int;
struct FVector {
    double X=0.,Y=0.,Z=0.;
    FVector()=default;
    FVector(double x,double y,double z):X(x),Y(y),Z(z){}
    static const FVector UpVector;
    FVector operator+(FVector p)const{return {X+p.X,Y+p.Y,Z+p.Z};}
    FVector operator-(FVector p)const{return {X-p.X,Y-p.Y,Z-p.Z};}
    FVector operator*(double a)const{return {X*a,Y*a,Z*a};}
    double Size()const{return size();}
    double size()const{return std::sqrt(X*X+Y*Y+Z*Z);}
    FVector GetSafeNormal()const{return *this*(1./size());}
};
const FVector FVector::UpVector(0.,0.,1.);
struct Pair{double x,y; Pair(double a,double b):x(a),y(b){}};
struct Colour {float r,g,b,a;Colour(float R,float G,float B,float A):r(R),g(G),b(B),a(A){}};
template<class T>struct List:std::vector<T>{
    void Add(T v){this->push_back(v);}
    int Num()const{return int(this->size());}
    void Append(std::initializer_list<T> v){this->insert(this->end(),v);}
    template<class... A>void Emplace(A... v){this->emplace_back(v...);}
};
namespace FMath{
double Sin(double x){return std::sin(x);}
double Cos(double x){return std::cos(x);}
double SmoothStep(double a,double b,double x){
    const double u=std::clamp((x-a)/(b-a),0.,1.); return u*u*(3.-2.*u);
}
}
FVector At(const shsim::TrackPoint& p,double d,double lift){
    return {p.x-std::sin(p.yaw)*d,p.y+std::cos(p.yaw)*d,shsim::surfaceAt(p.station,d).z+lift};
}
void check(bool ok,const char* why){if(!ok){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
struct Recorder{
    List<FVector> Points,Normals;
    List<Pair> UV,Wind;
    List<Colour> Tint;
    List<int> Triangles;
    int cards=0;
    std::vector<FVector> bases;
    void Card(FVector base,FVector span,FVector tip,FVector,int tile,double,double,double,double,double){
        check(std::isfinite(base.Z) && span.size()>1.e-5 && tip.Z>.01 && tile==3,"invalid grass card");
        ++cards;
        bases.push_back(base);
    }
    #include "../Source/Shanghai/Private/ShanghaiGrass.inl"
};
// The integrated venue provides its production sward builder. Run it in
// this lightweight adapter and compare all four corners of every strip.
#if __has_include("../Source/Shanghai/Private/ShanghaiVergeRelief.inl")
constexpr double UE_DOUBLE_PI=3.141592653589793;
namespace PavingDetail {using FPatch=Recorder::FGrassCell::FStrip;}
struct FSurface {
    List<FVector> Positions;
    void Quad(FVector a,FVector b,FVector c,FVector d,FVector){
        Positions.Append({a*100.,b*100.,c*100.,d*100.});
    }
};
struct FTrackLayers {
    struct SoilData{int first;float data[4];};
    std::vector<SoilData> Soil;
};
#include "../Source/Shanghai/Private/ShanghaiVergeRelief.inl"
void checkTerrain(const shsim::Circuit& circuit){
    int vertices=0;
    for(int s=282;s<5181;++s)for(int side:{-1,1}){
        const Recorder::FGrassCell cell(circuit,s,side);
        if(!cell.Clear || !shsim::sward::active(cell.Start,side))continue;
        for(bool inner:{true,false}){
            const auto& band=inner?cell.Inner:cell.Outer;
            if(!band.Count)continue;
            FSurface surface;
            FTrackLayers layers;
            const auto left=circuit.at(cell.Start),right=circuit.at(cell.Start+cell.Step);
            const int block=s-s%3;
            const auto a=At(circuit.at(block),19.*side,0.),b=At(circuit.at(block+3),19.*side,0.);
            auto wall=[&](double x){const double u=(x-block)/3.;return a*(1.-u)+b*u;};
            const PavingDetail::FPatch patch{At(left,side*(inner?cell.KerbA:10.),0.),
                inner?At(left,side*10.,0.):wall(cell.Start),
                inner?At(right,side*10.,0.):wall(cell.Start+cell.Step),
                At(right,side*(inner?cell.KerbB:10.),0.)};
            ShanghaiVergeRelief::Sward(circuit,surface,layers,patch,int(cell.Start),int(cell.Step),side,
                                        inner,shsim::kerbZone(cell.Start+.5*cell.Step,side)>.06);
            check(surface.Positions.Num()==4*band.Count,"terrain strip count");
            int index=0;
            for(int j=0;j<band.Count;++j){
                const auto& g=band.Parts[j];
                for(auto p:{g.A,g.B,g.C,g.D}){
                    check((surface.Positions[index++]-p*100.).size()<1.e-6,"terrain interpolation mismatch");
                    ++vertices;
                }
            }
        }
    }
    check(vertices>8000,"missing terrain reference");
    std::printf("PASS %d terrain corner comparisons against Sward\n",vertices);
}
#endif

void run(){
    static_assert(!shsim::sward::active(281.) && shsim::sward::active(282.) &&
                  shsim::sward::active(5180.) && !shsim::sward::active(5181.));
    static_assert(!shsim::sward::active(1545.,1) && shsim::sward::active(1545.,-1) &&
                  !shsim::sward::active(3111.,-1) && shsim::sward::active(3111.,1) &&
                  !shsim::sward::active(4761.,1) && shsim::sward::active(4761.,-1));
    shsim::Circuit c;
#if __has_include("../Source/Shanghai/Private/ShanghaiVergeRelief.inl")
    checkTerrain(c);
#endif
    Recorder full,sliced;
    full.Tufts(c);
    int visits=0,expected=0,total=0,triangles=0;
    shsim::vergeClusters([&](const auto&){++expected;});
    for(int start=0;start<int(shsim::Circuit::Length);start+=144){
        sliced.Tufts(c,start,start+144);
        Recorder sector;
        sector.Grass(c,start,start+144);
        total+=sector.Points.Num();
        triangles+=sector.Triangles.Num()/3;
        shsim::vergeClusters([&](const auto& tuft){
            check(tuft.station>=start && tuft.station<start+144,"out-of-range tuft");
            ++visits;
        },start,start+144);
    }
    check(visits==expected && full.cards==sliced.cards,"144 metre partition");
    for(int i=0;i<full.cards;++i)check((full.bases[i]-sliced.bases[i]).size()<1.e-7,"tuft moved at cut");
    std::printf("PASS 144 m partition, %d clusters visited exactly once, %d cards\n",visits,full.cards);
    std::printf("full lap %d solid vertices / %d triangles\n",total,triangles);
    check(total>950000 && total<1210000,"full lap vertex budget");
    Recorder mesh;
    auto start=std::chrono::steady_clock::now();
    mesh.Grass(c,380,1060);
    const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    mesh.Tufts(c,380,1060);
    const int n=mesh.Points.Num();
    check(n>140000 && n<490000 && mesh.cards>900,"sample density and vertex budget");
    check(n==mesh.Normals.Num() && n==mesh.UV.Num() && n==mesh.Wind.Num() && n==mesh.Tint.Num(),
          "grass stream lengths");
    int stems=0,curved=0,shortCount=0,tallCount=0,dry=0;
    double last=0.;
    for(int i=0;i<n;++i){
        auto uv=mesh.UV[i];
        const auto colour=mesh.Tint[i];
        check(std::abs(mesh.Normals[i].size()-1.)<1.e-7,"non-unit normal");
        check(mesh.Wind[i].y>=0. && mesh.Wind[i].y<=.581 && std::isfinite(mesh.Wind[i].x),"invalid wind");
        if(uv.y==0.){
            check(mesh.Wind[i].y==0.,"wind must not lift roots");
            check(colour.g>colour.r && colour.g<.06,"unshaded or yellow basal sheath");
            last=mesh.Points[i].Z;
        }else if(uv.y==1.){
            ++stems;
            check(uv.x==.5 && mesh.Wind[i].y>.57,"tip not fully tapered");
            const double h=mesh.Points[i].Z-last;
            check(h>1. && h<20.,"blade height");
            shortCount+=h<5.;tallCount+=h>9.;dry+=colour.r>colour.g;
            curved+=mesh.UV[i-1].y>.7;
        }
    }
    check(shortCount>6000 && tallCount>2000 && dry>1000 && curved>10000,"growth variation");
    check(mesh.Triangles.Num()==3*(n-2*stems),"triangle count per continuous blade");
    for(int i:mesh.Triangles)check(i>=0 && i<n,"invalid triangle");
    for(int j=0;j<mesh.Triangles.Num();j+=3){
        const auto a=mesh.Points[mesh.Triangles[j]];
        const auto b=mesh.Points[mesh.Triangles[j+1]]-a;
        const auto d=mesh.Points[mesh.Triangles[j+2]]-a;
        check(std::hypot(b.X*d.Z-d.X*b.Z,b.Y*d.Z-d.Y*b.Z)>1.e-6,"collapsed blade");
    }
    // Splitting at a station boundary must leave all blade data in place.
    Recorder part;
    part.Grass(c,380,712);
    const int firstEnd=part.Points.Num();
    part.Grass(c,712,1060);
    check(firstEnd>0 && firstEnd<n && part.Points.Num()==n,"lost blade at cut");
    for(int i=0;i<n;++i)
        check((part.Points[i]-mesh.Points[i]).size()<1.e-7,"changed vertex after partition");

    for(int side:{-1,1}){
        const int s=side>0?665:934;
        Recorder shot;
        shot.GrassStrip(c,s,side);
        check(shot.Points.Num()>5000,"missing detailed grass by kerb");
        const Recorder::FGrassCell strip(c,s,side);
        check(strip.Clear && strip.Edge==10.,"camera station verge");
        const auto p=strip.Sample(s+.5,10.42);
        int mid=0,outer=0;
        for(int i=0;i<shot.Points.Num();i+=7){
            const auto root=(shot.Points[i]+shot.Points[i+1])*.005;
            const auto radial=(root-strip.Sample(s+.5,10.)).size();
            mid+=radial>1.2 && radial<2.7;
            outer+=radial>3.;
            double best=100.;
            for(int j=0;j<strip.Outer.Count;++j)for(int k=0;k<2;++k){
                const auto& field=strip.Outer.Parts[j];
                const auto b=(k?field.C:field.B)-field.A;
                const auto d=(k?field.D:field.C)-field.A;
                const auto r=root-field.A;
                const double det=b.X*d.Y-b.Y*d.X;
                const double u=(r.X*d.Y-r.Y*d.X)/det,v=(b.X*r.Y-b.Y*r.X)/det;
                if(u>=-1.e-7 && v>=-1.e-7 && u+v<=1.0000001)
                    best=std::min(best,std::abs(r.Z-u*b.Z-v*d.Z+.0027));
            }
            check(best<1.e-6,"root not seated 2.7 mm under bank triangle");
        }
        check(mid>120 && outer>40,"grass strip ends abruptly");
        std::printf("station %.1f offset %.2f ground (%.3f,%.3f,%.3f), %d vertices\n",
                    s+.5,side*10.42,p.X,p.Y,p.Z,shot.Points.Num());
    }
    for(int s:{4696,4861}){
        Recorder frame;
        frame.GrassStrip(c,s,1);
        int stems14=0;
        for(int i=0;i<frame.Points.Num();++i){
            if(frame.UV[i].y!=1.)continue;
            const auto t=frame.Points[i]*.01;
            auto p=c.project(t.X,t.Y);
            check(p.offset>8.9 && p.offset<19.,"T14 verge escaped grass");
            ++stems14;
        }
        check(stems14>300 && stems14<580,"T14 focused vegetation budget");
        std::printf("T14 sample at %d m: %d stems\n",s,stems14);
    }
    std::printf("PASS %d blades, %d dense, %d dry, %d cards, %d vertices, %d triangles, %.1f ms CPU\n",
                stems,curved,dry,mesh.cards,n,mesh.Triangles.Num()/3,ms);
}
}
int main(){verge::run();}
