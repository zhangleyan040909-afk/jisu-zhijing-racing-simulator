// Independent checks for the half-profiles baked by Blender. The existing
// VenueTests covers the transformed assemblies, skylights and road clearance.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iterator>

namespace {
using int32=int;
#include "../Source/Shanghai/Private/ShanghaiGalleryBake.inl"
using namespace GalleryBake;

void check(bool valid,const char* what) {
    if (!valid) {
        std::fprintf(stderr,"Gallery check failed: %s\n",what);
        std::exit(1);
    }
}

template <size_t N>
void profile(const FSection (&section)[N]) {
    for(size_t j=0;j<N;++j) {
        const auto& p=section[j];
        check(p.Radius>=0. && p.Radius<20. && std::isfinite(p.Z),"non-finite profile or invalid radius");
        check(p.Finish>=0 && p.Finish<5,"unknown gallery material");
        if(j==0)continue;
        const auto& last=section[j-1];
        check(std::hypot(last.Radius-p.Radius,last.Z-p.Z)>.01,"collapsed seam");
    }
}
}

int main() {
    profile(Wing);
    profile(Tower);
    profile(Lantern);
    check(Wing[0].Radius==0. && Wing[std::size(Wing)-1].Radius==0.,"open loft");
    for(int j:{11,15}) check(Wing[j].Finish==2,"span mullion misses glass");
    for(int j:{5,9,13}) check(Tower[j].Finish==2,"control room frame misses glass");
    constexpr size_t n=std::size(Rings)-1;
    check(n%2==0 && Rings[n].Y-Rings[0].Y==138.,"span datum");
    double minZ=100.;
    for(size_t i=0;i<=n;++i) {
        const auto& r=Rings[i];
        const auto& reflection=Rings[n-i];
        check(r.Width>0. && r.Height>0. && std::isfinite(r.Sweep),"invalid transform");
        check(r.Y==-reflection.Y && r.Width==reflection.Width && r.Rise==reflection.Rise &&
              r.Height==reflection.Height && r.Sweep==reflection.Sweep,"inconsistent opposite station");
        if(i)check(r.Y>Rings[i-1].Y,"folded span");
        if(i>0 && i<=n/2)check(r.Width>Rings[i-1].Width && r.Height>Rings[i-1].Height,"lost taper");
        for(const auto& p:Wing) {
            const double h=r.Rise+r.Height*p.Z;
            check(h>26.39 && h<38.1,"elevation envelope");
            if(h<minZ)minZ=h;
        }
    }
    std::printf("PASS: %zu gallery bays, 138 m span, local keel %.3f m\n",n,minZ);
}
