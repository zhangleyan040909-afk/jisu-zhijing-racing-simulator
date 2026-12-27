#include "../Source/Shanghai/Sim/CoachFinish.h"
#include "../Source/Shanghai/Sim/AeroDetail.h"
#include <cstdio>
#include <cstdlib>

int main() {
    using namespace shsim::coachwork;
    auto check=[](bool ok,const char* desc) {
        if(!ok){std::fprintf(stderr,"FAIL: %s\n",desc);std::exit(1);}
    };
    int samples=0,edges=0;
    auto checkLip=[&](double chord,double rise,double thickness) {
        // Unit +X is the shared leading-edge normal. For each side, the
        // projected normal of the first face must stay in the same hemisphere.
        for(bool rival:{false,true}) for(double side:{-1.,1.}) {
            const auto p=RolledFoil::sample(RolledFoil::station(1,rival),side,thickness);
            const double dx=chord*p.u,dz=rise*p.u+p.z;
            check(side*dz/std::hypot(dx,dz)>.15,"rolled lip normal facing away from first face");
            ++edges;
        }
    };
    for(int team=0;team<3;++team) {
        for(FinishKind kind:{FinishKind::paint,FinishKind::carbon,FinishKind::alloy,FinishKind::ink}) {
            auto prev=Lacquer::sample(team,kind,-1.f);
            for(int i=0;i<=50;++i) {
                const auto p=Lacquer::sample(team,kind,i/50.f);
                check(p.coat>=prev.coat && p.coat<=1.f && p.roughness<=prev.roughness
                    && p.roughness>.08f,"water film must smoothly narrow the coat lobe");
                prev=p;
            }
            check(std::abs(prev.coat-.97f)<.00001f && std::abs(prev.roughness-.091f)<.00001f,
                  "continuous film over all dry finishes");
        }
        const auto& car=profiles[team];
        for(int k=0;k<=28;++k) for(int blade=0;blade<car.front.blades;++blade) {
            const auto a=frontFlap(car,k/28.,blade,false),b=frontFlap(car,k/28.,blade,true);
            const double h=blade==0?.008:.005;
            checkLip(a.x-b.x,b.z-a.z,h);
            double last=-1.;
            for(int j=0;j<=RolledFoil::steps;++j) {
                const auto up=RolledFoil::sample(j,1.,h),down=RolledFoil::sample(j,-1.,h);
                check(up.u>last && up.u<=1. && down.u==up.u && a.x>b.x,"ordered foil chord");
                if(!j) check(up.z==down.z && up.du==0. && up.dz==-down.dz,
                             "upper and lower lips share their position and tangent line");
                else check(up.z>down.z && std::isfinite(up.dz) && std::isfinite(down.dz),
                           "rolled foil must retain thickness and finite derivatives");
                if(j>=3) check(std::abs(up.z-car.tail.loft(up.u,1.,h))<1.e-10 &&
                               std::abs(down.z-car.tail.loft(up.u,-1.,h))<1.e-10,
                               "do not disturb downstream camber or hinge seats");
                check(a.z+(b.z-a.z)*down.u+down.z>.04,"clear asphalt");
                last=up.u;
                ++samples;
            }
        }
        for(int k=0;k<=40;++k) for(bool flap:{false,true}) {
            const auto a=car.tail.edge(k/20.-1.,flap,false),b=car.tail.edge(k/20.-1.,flap,true);
            checkLip(a.x-b.x,b.z-a.z,car.tail.skin);
        }
    }
    checkLip(.176,.095,.005);
    const auto matte=Lacquer::sample(0,FinishKind::paint,0.f);
    const auto silver=Lacquer::sample(1,FinishKind::paint,0.f);
    const auto red=Lacquer::sample(2,FinishKind::paint,0.f);
    check(matte.roughness>red.roughness && red.roughness>silver.roughness,
          "different livery coats");
    const auto& pipe=ExhaustLip::profile;
    for(int j=0;j<ExhaustLip::count;++j) {
        const auto& r=pipe[j];
        check(r.yRadius+.01<ExhaustLip::cut && r.zRadius>.05,"beam-wing cutaway clearance");
        if(!j) continue;
        check(j<=5 ? r.x<pipe[j-1].x : r.x>pipe[j-1].x,"continuous rounded outlet and return");
    }
    check(ExhaustLip::axis(-2.269)-.063>.363+.029,"exhaust clears the diffuser crown");
    check(ExhaustLip::axis(-2.321)+.063<.598-.066,"exhaust clears the central support");
    std::printf("PASS: %d front-wing samples, %d edge normals, dry/wet coatings and exhaust clearances\n",samples,edges);
}
