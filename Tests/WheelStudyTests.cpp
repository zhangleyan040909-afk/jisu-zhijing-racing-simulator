// Execute the actual player-only mesh builders with a small, metre-based
// recorder. The generic duct and loft code has its own shape checks.
#include "../Source/Shanghai/Sim/BrakeStudy.h"
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {
using int32=int;
namespace Study=shsim::coachwork::wheelstudy;
constexpr double UE_DOUBLE_PI=Study::pi;
#define UE_ARRAY_COUNT(x) (sizeof(x)/sizeof((x)[0]))
struct FVector {
    double X{},Y{},Z{};
    static const FVector ZeroVector;
    FVector()=default;
    FVector(double x,double y,double z):X(x),Y(y),Z(z){}
    FVector operator-(FVector p)const{return {X-p.X,Y-p.Y,Z-p.Z};}
    FVector operator+(FVector p)const{return {X+p.X,Y+p.Y,Z+p.Z};}
    FVector operator*(double s)const{return {X*s,Y*s,Z*s};}
    double dot(FVector p)const{return X*p.X+Y*p.Y+Z*p.Z;}
    FVector GetSafeNormal(double eps=1.e-24)const {
        return dot(*this)>eps ? *this*(1./std::sqrt(dot(*this))) : FVector{};
    }
};
const FVector FVector::ZeroVector{};
namespace FMath { using std::sin; using std::cos;
    double Cos(double t){return cos(t);}
    double Sin(double t){return sin(t);}
}
void check(bool good,const char* why){
    if(!good){std::fprintf(stderr,"Wheel geometry failed: %s\n",why);std::exit(EXIT_FAILURE);}
}
struct PositionsList:std::vector<FVector>{
    int Num()const{return static_cast<int>(size());}
    void Add(FVector p){push_back(p);}
};
struct IndexList:std::vector<int>{void Append(std::initializer_list<int> l){insert(end(),l);}};
FVector cross(FVector a,FVector b){
    return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};
}
struct FSurface {
    PositionsList Positions,Normals;
    IndexList Indices;
    void Quad(FVector a,FVector b,FVector c,FVector d,FVector normal){
        for(auto p:{a,b,c,d})Positions.Add(p*100.);
        for(auto t:{cross(b-a,c-a),cross(c-a,d-a)})
            check(std::abs(t.dot(normal.GetSafeNormal()))>1.e-12,"degenerate or tangential quad");
    }
};
struct FRing {double x,y,z,w,h,p,taper;};
void envelope(FRing r){
    check(std::hypot(std::abs(r.x)+.011,std::abs(r.z)+r.h)<.21,"duct clears spinning barrel");
}
void Loft(FSurface&,std::initializer_list<FRing> list,FSurface*,int,bool){
    for(auto r:list)envelope(r);
}
void Duct(FSurface&,FSurface&,FSurface&,FRing mouth,double depth){
    envelope(mouth);
    check(depth>0. && depth<mouth.x,"clear duct return");
}
void Tube(FSurface&,FVector a,FVector b,double radius){
    check((a-b).dot(a-b)>1.e-10 && radius>.001,"zero link");
}
#include "../Source/Shanghai/Private/ShanghaiWheelStudy.inl"

void validateRings(const FSurface& mesh,Study::Rotor rotor,double side){
    check(mesh.Positions.size()==mesh.Normals.size(),"normal count");
    for(auto n:mesh.Normals)check(std::abs(n.dot(n)-1.)<1.e-8,"normalized vent normal");
    for(auto p:mesh.Positions) {
        const double radius=std::hypot(p.X,p.Z)*.01;
        check(radius<=rotor.pack.discRadius+1.e-10 &&
              radius>=rotor.pack.discRadius-rotor.depth-1.e-10,"vent radial envelope");
        check(std::abs(side*p.Y*.01-rotor.pack.center)<=rotor.pack.halfDepth+1.e-10,"vent depth envelope");
    }
    for(int i:mesh.Indices)check(i>=0 && i<mesh.Positions.Num(),"bounded vent index");
    for(size_t i=0;i<mesh.Indices.size();i+=3){
        const auto& q=mesh.Indices;
        const auto& p=mesh.Positions;
        const auto a=p[q[i]], b=p[q[i+1]], c=p[q[i+2]];
        const auto unit=FVector(a.X,0,a.Z).GetSafeNormal();
        check(cross(c-a,b-a).dot(unit)>.0001,"inverted or degenerate mirrored vent");
    }
}

// Verify sector joins in both directions, including the 2-pi seam, and
// the boundary between the hot disc and the separate shadow material.
void joins(const FSurface& disc,const FSurface& slots,const Study::Rotor& rotor){
    auto same=[](FVector a,FVector b) {
        const auto d=a-b;
        return d.dot(d)<1.e-18;
    };
    for(int i=0;i<rotor.columns;++i)for(int row=0;row<rotor.rows;++row) {
        int cell=i*rotor.rows+row;
        const auto* a=&disc.Positions[12*cell];
        const auto* b=&disc.Positions[12*(((i+1)%rotor.columns)*rotor.rows+row)];
        check(same(a[0],b[1]) && same(a[3],b[2]),"circumferential seam");
        if(row+1<rotor.rows)
            check(same(a[0],a[15]) && same(a[1],a[14]),"axial seam");
        for(int j=0;j<8;++j)
            check(same(a[4+j],slots.Positions[cell*9+j]),"vent lip continuity");
    }
}
void sample(bool front,double side) {
    FSurface disc,slots,rubber,mount,casting,hardware;
    auto rotor=Study::rotor(front);
    check(rotor.columns*rotor.rows==(front?1040:900),"radial cooling port count");
    check(std::min(rotor.pitch()*rotor.pack.discRadius,rotor.longitudinalPitch())>
          2.*rotor.holeRadius+.001,"minimum land between bores");
    WheelStudy::VentWall(disc,slots,front,side);
    validateRings(disc,rotor,side);
    validateRings(slots,rotor,side);
    check(disc.Positions.Num()==12*rotor.columns*rotor.rows,"indexed carbon cells");
    check(slots.Positions.Num()==9*rotor.columns*rotor.rows,"indexed vent inserts");
    joins(disc,slots,rotor);
    const auto tri=(disc.Indices.size()+slots.Indices.size())/3;
    check(tri==size_t(rotor.columns*rotor.rows)*20 && tri<=21000,"cooling mesh budget");
    const auto cap=shsim::coachwork::TyreProfile::fitted(front);
    check(std::abs(Study::sidewall[0].radius-cap.shoulder)<1.e-9,"shoulder continuity");
    for(int i=1;i<static_cast<int>(UE_ARRAY_COUNT(Study::sidewall));++i){
        check(Study::sidewall[i].radius<Study::sidewall[i-1].radius,"bead profile inversion");
    }
    auto ray=[](int i){return FVector(std::cos(i*Study::pi/72.),0.,std::sin(i*Study::pi/72.));};
    for(int i=0;i<144;++i)WheelStudy::Bead(rubber,ray(i),ray(i+1),{0.,side,0.},cap.halfWidth,i);
    for(auto p:rubber.Positions){
        const double y=p.Y*.01*side;
        check(y>=cap.halfWidth-.0111 && y<=cap.halfWidth+1.e-10,"bead width");
    }
    FSurface land;
    for(int i=0;i<144;++i)WheelStudy::Bead(land,ray(i),ray(i+1),{0.,side,0.},cap.halfWidth,i,true);
    const auto seam=Study::sidewall[Study::flexibleBands];
    int joined=0;
    for(const auto& p:land.Positions){
        const double r=std::hypot(p.X,p.Z)*.01;
        check(r<=seam.radius+1.e-10,"fixed land must not overlap the flexible sidewall");
        if(std::abs(r-seam.radius)<1.e-10){
            check(std::abs(p.Y*side*.01-(cap.halfWidth-seam.recess))<1.e-10,"bead seam height");
            ++joined;
        }
    }
    check(joined==2*144,"both ends of every flexible sidewall slice are stitched");
    FSurface spindle,bore;
    WheelStudy::Spindle(spindle,bore,front,side);
    const double end=rotor.pack.outer-.018;
    double extent=-1.;
    for(auto p:spindle.Positions){
        extent=std::max(extent,side*p.Y*.01);
        check(std::hypot(p.X,p.Z)*.01<.0351,"spindle clears bell bolts");
    }
    check(std::abs(extent-end)<1.e-10 && extent<cap.outer()-.017,"thread tip clears cover");
    int centres=0;
    for(auto p:bore.Positions)if(std::hypot(p.X,p.Z)<1.e-8){
        check(std::abs(side*p.Y*.01-end+.033)<1.e-10,"shaft socket depth");
        ++centres;
    }
    check(centres==18,"closed spindle bore");
    WheelStudy::Cooling(mount,casting,hardware,front,side);
    for(auto* layer:{&mount,&casting,&hardware})for(auto p:layer->Positions){
        check(std::hypot(p.X,p.Z)*.01<rotor.pack.barrel-.01,"barrel clearance");
        const double clearance=std::abs(p.Y*.01*side-rotor.pack.center)-rotor.pack.halfDepth;
        check(clearance>.003,"caliper vs disc");
    }
}
}
int main(){
    for(bool front:{false,true})for(double side:{-1.,1.})sample(front,side);
    std::puts("PASS: 3880 recessed rotor bores, 77600 vent triangles, mirrored winding, spindle caps, caliper and bead clearances");
}
