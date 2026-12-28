#include "../Source/Shanghai/Sim/WingSkin.h"
#include "../Source/Shanghai/Sim/AeroDetail.h"
#include "../Source/Shanghai/Sim/Vehicle.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim::coachwork;
using namespace shsim::coachwork::wing;
void check(bool good,const char* label,int team,int blade,int row,int col=0){
    if(!good){
        std::fprintf(stderr,"FAIL %s: team %d blade %d station %d vertex %d\n",label,team,blade,row,col);
        std::exit(1);
    }
}
struct V {
    double x,y,z;
    V operator-(V p)const{return {x-p.x,y-p.y,z-p.z};}
    V cross(V p)const{return {y*p.z-z*p.y,z*p.x-x*p.z,x*p.y-y*p.x};}
    double dot(V p)const{return x*p.x+y*p.y+z*p.z;}
    double length()const{return std::sqrt(dot(*this));}
};
V point(Node n){return {n.forward(),n.outward(),n.height()};}
V normal(Node n){return {n.nx/32767.,n.ny/32767.,n.nz/32767.};}

// Compare the two polylines in each aerodynamic slot at every knot of
// both skins. Each line is piecewise linear, so these include the minima.
double distance(const Node (&a)[around],const Node (&b)[around],double x){
    auto level=[&](const Node (&line)[around],bool top) {
        for(int j=0;j<back;++j){
            const auto& n=line[top?j:(around-j)%around];
            const auto& m=line[top?j+1:around-j-1];
            if(n.forward()>=x && m.forward()<=x){
                const double t=(x-n.forward())/(m.forward()-n.forward());
                return n.height()+t*(m.height()-n.height());
            }
        }
        return top?-1.:1.;
    };
    return level(b,false)-level(a,true);
}
}

int main(){
    int quads=0,plates=0;
    for(int t=0;t<3;++t){
        const auto& tip=tips[t];
        for(int i=0;i<stations;++i)for(int j=0;j<rim;++j){
            const auto& p=tip[i][j];
            check(p.height()>.060 && p.height()<.430 && p.outward()<1. && p.outward()>.925 &&
                  p.finish<4,"plate envelope",t,0,i,j);
            if(!i)continue;
            const auto& prev=tip[i-1][j];
            const auto& next=tip[i][(j+1)%rim];
            const V u{p.forward()-prev.forward(),p.outward()-prev.outward(),p.height()-prev.height()};
            const V v{next.forward()-p.forward(),next.outward()-p.outward(),next.height()-p.height()};
            check(u.x>.0003 && u.cross(v).length()>1.e-9,"folded return",t,0,i,j);
            ++plates;
        }
        for(int b=0;b<4;++b)for(int j=0;j<around;++j){
            const auto& node=skins[t][b][rows-1][j];
            int k=0;
            while(k<stations-2 && node.forward()>tip[k+1][0].forward())++k;
            auto level=[&](int col){
                const auto& a=tip[k][col];
                const auto& z=tip[k+1][col];
                const double u=(node.forward()-a.forward())/(z.forward()-a.forward());
                return a.height()+u*(z.height()-a.height());
            };
            check(node.height()+.002<level(0) && node.height()-.002>level(rim/2),"tip seated",t,b,k,j);
        }
    }
    double minGap=1.,minZ=1.,minDot=1.;
    const shsim::VehicleSetup chassis;
    for(int t=0;t<3;++t) for(int b=0;b<4;++b){
        const auto& blade=skins[t][b];
        const auto& style=profiles[t];
        for(int i=0;i<rows;++i){
            const auto& rib=blade[i];
            check(rib[back].height()>rib[back+1].height(),"hem thickness",t,b,i);
            for(int j=0;j<around;++j){
                const auto& n=rib[j];
                const auto pos=point(n);
                minZ=std::min(minZ,pos.z);
                // Fused 0.5 + (-25000 * 0.00002) can decode as -4.09e-17 m.
                // Enforce the exact signed grid boundary as well as the decoded position.
                check(pos.z>.04 && pos.z<.424 && n.y>=-25000 && pos.y>=-1.e-16 && pos.y<.975 &&
                      pos.x>chassis.frontArm+std::hypot(.36,.175),"tyre and ground envelope",t,b,i,j);
                check(n.finish<4 && std::abs(normal(n).length()-1.)<.00006,"normal and finish",t,b,i,j);
                if(!i)check(n.y==-25000 && std::abs(pos.y)<1.e-16 && n.ny==0,"centre seam",t,b,i,j);
                if(i==rows-1)check(std::abs(style.front.flange(pos.x)-pos.y)<.0011,"flange",t,b,i,j);
                if(j>0 && j<=back){
                    const auto& lower=rib[around-j];
                    check(n.x==lower.x && n.z>lower.z && n.x<rib[j-1].x,"chord",t,b,i,j);
                }
                if(b>0){
                    const auto& f=skins[t][b-1][i];
                    for(double x:{pos.x,f[j].forward()}){
                        const double d=distance(f,rib,x);
                        check(d>.002,"slot",t,b,i,j);
                        minGap=std::min(minGap,d);
                    }
                }
                if(i==rows-1 || j==back)continue;
                const int k=(j+1)%around;
                const auto& next=blade[i+1];
                const auto a=pos,c=point(next[k]);
                const auto left=(c-a).cross(point(rib[k])-a);
                const auto right=(point(next[j])-a).cross(c-a);
                for(V face:{left,right}){
                    check(face.length()>5.e-7,"triangle area",t,b,i,j);
                    for(Node v:{n,rib[k],next[k],next[j]}){
                        const double d=face.dot(normal(v))/face.length();
                        check(d>.25,"normal agreement",t,b,i,j);
                        minDot=std::min(minDot,d);
                    }
                }
                ++quads;
            }
        }
        for(double s:{.25,.414,.535,.462,1.}){
            const auto p=attach(blade,s,back);
            check(p.x>=2.15 && p.x<2.7 && p.z>.065 && p.z<.42,"mount",t,b,0);
        }
    }
    std::printf("PASS %d rounded plate panels and wing seats\n",plates);
    std::printf("PASS %d Blender half-wing panels, min slot %.3f mm, min height %.3f mm, dot %.3f\n",
                quads,minGap*1000,minZ*1000,minDot);
}
