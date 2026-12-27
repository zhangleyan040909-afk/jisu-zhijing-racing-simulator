#include "CasingShape.h"
#include "WheelDynamics.h"
#include <cassert>
#include <cstdio>

namespace {
using shsim::treadview::CasingShape;
using shsim::WheelState;
constexpr double r=CasingShape::radius;

double separation(const CasingShape& shape,double x,double loss=0.) {
    const double c=std::sqrt(1.-(x/r)*(x/r));
    const double d=(r-loss)*c;
    const auto slice=shape.section(c,x/r);
    const auto delta=shape.displacement(slice,CasingShape::profile(r),0.,loss,d);
    return shape.support-(d-delta.up);
}
void sweep(bool front,double load,double psi) {
    WheelState w;
    w.load=load;
    w.pressure=psi;
    const auto tyre=shsim::coachwork::TyreProfile::fitted(front);
    const auto f=CasingShape::fromWheel(w,front);
    const double half=w.patchHalfLength(tyre.halfTread)*100.;
    assert(std::abs(f.half-half)<1.e-10);
    assert(std::abs(r-f.support-100.*shsim::footprint::deflectionM(load,psi,front))<1.e-10);
    assert(f.reach>half && f.reach<r);
    double prev=0.;
    for(int i=0;i<=1000;++i){
        const double x=.03*i;
        const double gap=separation(f,x);
        assert(gap>=prev-1.e-10);
        assert(std::abs(gap-separation(f,-x))<1.e-9);
        if(x<=half)assert(std::abs(gap)<1.e-9);
        prev=gap;
    }
    assert(separation(f,half+.1)>0.);
    // The front and rear of the loaded patch leave the plane tangentially.
    constexpr double e=.0001;
    for(double x:{f.half,f.reach}) {
        const double left=(separation(f,x)-separation(f,x-e))/e;
        const double right=(separation(f,x+e)-separation(f,x))/e;
        assert(std::abs(left-right)<.001);
    }
    // Roll a finite mesh over the seam. The hub height must not oscillate
    // with which polygon happens to be directly under the axle.
    for(int frame=0;frame<=144;++frame) {
        double low=1.e6;
        int active=0;
        for(int row=0;row<144;++row){
            const double a=(row+frame/144.)*6.283185307179586/144.;
            const double c=std::cos(a),s=std::sin(a);
            const auto slice=f.section(c,s);
            if(!slice.active)continue;
            ++active;
            for(double radial:{CasingShape::seam,31.94,32.1,33.4,35.,36.}){
                const auto d=f.displacement(slice,CasingShape::profile(radial),1.,0.,c*radial);
                assert(radial*c-d.up<=f.support+1.e-9);
                if(radial==CasingShape::seam)assert(d.up==0. && d.forward==0. && d.right==0.);
                if(radial==r)low=std::min(low,f.support-(r*c-d.up));
            }
        }
        assert(active<48);
        if(half>r*std::sin(3.141592653589793/144.))assert(std::abs(low)<1.e-9);
    }
}
}
int main() {
    for(bool front:{true,false})for(double psi:{17.,22.,29.})
        for(double load:{240.,1850.,3900.,7400.,11500.,16500.})sweep(front,load,psi);
    WheelState w;
    w.load=8100.; w.pressure=22.;
    const auto neutral=CasingShape::fromWheel(w,true);
    const auto side=CasingShape::profile(33.55);
    const auto centre=neutral.section(1.,0.);
    const auto left=neutral.displacement(centre,side,-1.,0.,33.55);
    const auto right=neutral.displacement(centre,side,1.,0.,33.55);
    assert(right.right>.5 && left.right==-right.right);
    w.longitudinalForce=-6800.;
    w.lateralForce=7100.;
    const auto braking=CasingShape::fromWheel(w,true);
    const auto tread=braking.displacement(centre,CasingShape::profile(r),0.,0.,r);
    assert(tread.forward<0. && tread.right>0.);
    w.lateralForce*=-1.;
    const auto counter=CasingShape::fromWheel(w,true);
    assert(tread.right==-counter.shearY);
    // A used tread must still reach the support without interpenetration.
    w.wearPatch[1].fill(.6);w.flatDepth.fill(.7);w.blisterPatch[1].fill(.4);
    const auto used=CasingShape::fromWheel(w,true);
    assert(used.support<neutral.support);
    for(double loss:{0.,.18,.40}){
        for(double x:{0.,used.half,-used.half})assert(std::abs(separation(used,x,loss))<1.e-9);
        for(double x=0.;x<r;x+=.1)assert(separation(used,x,loss)>=-1.e-9);
    }
    const auto jack=CasingShape::fromWheel(w,true,true);
    w.load=0.;
    const auto free=CasingShape::fromWheel(w,true);
    for(const auto& f:{jack,free}){
        assert(f.travel==0. && f.half==0. && f.shearX==0. && f.shearY==0.);
        assert(!f.section(1.,0.).active);
    }
    std::printf("PASS 36 load/pressure sweeps, 8.1kN front: travel %.2f mm, patch %.2f mm, bulge %.2f mm\n",
                neutral.travel*10.,neutral.half*20.,right.right*10.);
}
