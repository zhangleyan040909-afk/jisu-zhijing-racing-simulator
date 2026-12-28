#include "Linkage.h"
#include <cstdio>
#include <cstdlib>
using namespace shsim::coachwork;
using namespace shsim::coachwork::linkage;
static void check(bool ok,const char* message) {
    if(!ok) {std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}
}
int main() {
    int parts=0,poses=0;
    for(const auto& style:profiles)for(bool front:{false,true})for(double s:{-1.,1.}) {
        const double axle=front?1.84:-1.56, hub=s*.805;
        const auto set=corners(style,front,axle,s);
        check(set.count==(front?6:7),"wishbones, rocker, toe and rear driveshaft");
        check(set.arms[0].joint.z==set.arms[1].joint.z &&
              set.arms[2].joint.z==set.arms[3].joint.z,"shared clevis elevations");
        check((set.arms[4].root.z>.4)==(set.arms[4].joint.z<0.),"push vs pull rod");
        for(int i=0;i<set.count;++i) {
            ++parts;
            const auto& a=set.arms[i];
            const auto& q=a.joint;
            check(std::abs(q.y+TyreProfile::fitted(front).inner()*s)<.016,"upright registration");
            for(int turn=-10;turn<=10;++turn)for(double travel:{-.12,-.02,0.,.06}) {
                const auto yaw=front?.044*turn:0.;
                const double x=axle+q.x*std::cos(yaw)-q.y*std::sin(yaw);
                const double y=hub+q.x*std::sin(yaw)+q.y*std::cos(yaw);
                const double z=.36+q.z+travel;
                const double length=std::hypot(x-a.root.x,y-a.root.y,z-a.root.z);
                check(length>.29 && length<.925 && z>.09 && y*s>.45,"nondegenerate arm frame");
                ++poses;
            }
            double previous=-1.;
            for(int r=0;r<stations;++r) {
                const auto P=sample(a,r,0,i==6),Q=sample(a,r,sides,i==6);
                check(P.span>previous && P.x==Q.x && P.z==Q.z,"seam closed and monotone stations");
                if(!r)check(P.span==0.,"chassis root");
                previous=P.span;
                for(int j=0;j<sides;++j) {
                    const auto p=sample(a,r,j,i==6);
                    check(std::abs(p.nx*p.nx+p.nz*p.nz-1.)<1e-12 &&
                        p.nx*p.x+p.nz*p.z>.004,"outward profile normal");
                    const auto b=sample(a,r,j+1,i==6);
                    check((b.z-p.z)*p.nx-(b.x-p.x)*p.nz>0.,"winding");
                }
            }
            check(previous==1.,"upright endpoint");
        }
    }
    check(parts==3*26 && 26*stations*(sides+1)<3100,"single-section sample budget");
    std::printf("PASS: %d suspension links, %d poses, %d vertices per player\n",
        parts,poses,26*stations*(sides+1));
}
