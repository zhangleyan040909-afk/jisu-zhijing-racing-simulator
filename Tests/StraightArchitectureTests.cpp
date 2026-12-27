// Check the indexed Blender export before it is instanced on the circuit.
// VenueTests traces all doors, roof apertures and access routes in world space.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <utility>

namespace {
using int32=int;
#include "../Source/Shanghai/Private/ShanghaiStraightBake.inl"
using namespace StraightBake;

void expect(bool ok,const char* why) {
    if (!ok) {
        std::fprintf(stderr,"Straight architecture: %s\n",why);
        std::exit(1);
    }
}
struct V {
    double x,y,z;
    V cross(V b) const {return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
    double dot(V b) const {return x*b.x+y*b.y+z*b.z;}
};
V delta(FNode b,FNode a) {
    return {double(b.X-a.X),double(b.Y-a.Y),double(b.Z-a.Z)};
}

template<class N,class F>
int check(const N& vertices,const F& faces,int copies) {
    expect(std::size(vertices)<=2048,"scratch buffer");
    for(const auto& f:faces) {
        for(auto i:{f.A,f.B,f.C,f.D})expect(i<std::size(vertices),"bad panel index");
        expect(f.Finish<6,"unknown cladding");
        const auto& a=vertices[f.A];
        const auto b=delta(vertices[f.B],a);
        const auto c=delta(vertices[f.C],a);
        const auto d=delta(vertices[f.D],a);
        const auto n=d.cross(b);
        expect(n.dot(n)>1. && c.cross(b).dot(d.cross(c))>1.,"folded or degenerate face");
    }
    return int(std::size(faces))*copies;
}
}
int main() {
    int quads=check(GrandEaveNodes,GrandEaveFaces,27)+check(LanternNodes,LanternFaces,18)
             +check(PitTerraceNodes,PitTerraceFaces,31)+check(GarageNodes,GarageFaces,56)
             +check(ShutterNodes,ShutterFaces,42)+check(EndFrameNodes,EndFrameFaces,2);
    expect(quads>30000 && quads<=41500,"module detail or budget");
    for(const auto& v:LanternNodes) {
        double r=std::hypot(v.X,v.Y);
        expect(r>=1000. && r<1130. && v.Z<0,"lantern bore or sidewall obstructed");
    }
    for(const auto& v:GrandEaveNodes)
        expect(v.Z>24000 && v.Y< -10000 && std::abs(v.X)<7000,"roof pitch or side");
    for(const auto& v:PitTerraceNodes)
        expect(v.Y>17540 && v.Z>7100,"pit balcony clearance");
    for(const auto& v:GarageNodes)
        expect(v.Y>19020 && (v.Z>3750 || std::abs(v.X)>2420),"garage opening");
    for(const auto& v:ShutterNodes)
        expect(v.Y>20180 && v.Y<20750,"shutter depth");
    for(const auto& v:EndFrameNodes)
        expect(v.X>6500 && (v.Y< -14950 || v.Y>19020),"end frame datum");
    std::printf("PASS: 6 Blender modules, %d instanced panels and %d triangles\n",quads,2*quads);
}
