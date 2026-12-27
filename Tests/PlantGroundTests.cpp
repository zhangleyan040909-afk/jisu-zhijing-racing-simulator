#include "../Source/Shanghai/Sim/Canopy.h"
#include <cstdio>
#include <cstdlib>

namespace {
struct Point {
    double X,Y,Z;
    Point operator-(Point B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
    Point operator*(double A)const{return {X*A,Y*A,Z*A};}
};
struct Mesh {
    std::vector<Point> Positions;
    std::vector<int> Indices;
};
void check(bool ok,const char* msg){
    if(!ok){std::fprintf(stderr,"Root placement QA failed %s\n",msg);std::exit(1);}
}
void addQuad(Mesh& m,double x,double y,double radius,double slopeX,double slopeY,double z){
    const int i=int(m.Positions.size());
    for(int k=0;k<4;++k){
        const double u=k<2?-radius:radius;
        const double v=k==1 || k==2?-radius:radius;
        // The runtime FSurface stores positions in cm.
        m.Positions.push_back(Point{x+u,y+v,z+slopeX*u+slopeY*v}*100.);
    }
    m.Indices.insert(m.Indices.end(),{i,i+1,i+2,i+3,i+2,i});
}
}
int main(){
    Mesh grass,turf;
    for(int id=0;id<400;++id){
        const double x=(id%20-10)*96.,y=(id/20-7)*96.;
        const double angle=id*2.39996;
        addQuad(grass,x,y,43.,.04*std::sin(angle),.01*std::cos(angle),-3.25);
        addQuad(turf,x,y,26.,.27*std::cos(angle),.19*std::sin(angle),1.67);
    }
    // Include a near-vertical face and a degenerate triangle in the query.
    const int k=int(grass.Positions.size());
    grass.Positions.insert(grass.Positions.end(),{{0.,0.,800.},{0.,0.,850.},{0.,20.,700.}});
    grass.Indices.insert(grass.Indices.end(),{k,k+1,k+2,k,k,k});
    const shsim::PlantGround<Mesh> field(grass,turf);
    int count=0;
    for(int id=0;id<400;++id){
        const double x=(id%20-10)*96.,y=(id/20-7)*96.;
        const double angle=id*2.39996;
        for(double u:{-41.,-26.,-24.,-1.1,0.,16.48,24.,26.,34.56})
            for(double v:{-32.,-26.,-24.,0.,14.73,24.,26.,31.}){
                const double low=-3.25+.04*std::sin(angle)*u+.01*std::cos(angle)*v;
                const double high=1.67+.27*std::cos(angle)*u+.19*std::sin(angle)*v;
                const double top=std::abs(u)<=26. && std::abs(v)<=26.?std::max(low,high):low;
                const double value=field.Height(x+u,y+v);
                check(std::abs(top-value)<1.e-8,"draping over overlapping banks and bin edges");
                check(value==field.Height(x+u,y+v),"stable root height");
                check(field.Height(x+u,y+v,12.)==12.,"raised terrace");
                ++count;
            }
        check(field.Height(x+45.,y+45.)==-7.6,"background plane");
    }
    std::printf("PASS %d root probes across 400 overlapping grass/turf banks\n",count);
}
