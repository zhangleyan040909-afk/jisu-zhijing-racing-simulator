#pragma once
#include "UpperBody.h"

namespace shsim::coachwork {

// High split coolers on the launch car. Their crests stand away from the
// inboard airbox, leaving a tapered gutter. All values are in metres.
struct CoolingShoulder {
    struct Section {double x,y,z,w,h,round;};
    static constexpr int intervals=8,step=5,rows=intervals*step,around=48;
    std::array<Section,rows+1> keys{};
    CoolingShoulder(){
        constexpr Section guides[]={
            {-1.545,.182,.630,.114,.053,.72},
            {-1.454,.211,.657,.119,.076,.69},
            {-1.320,.235,.693,.122,.116,.61},
            {-1.159,.250,.733,.123,.144,.67},
            {-.973,.268,.759,.111,.160,.71},
            {-.856,.269,.767,.101,.151,.73},
            {-.741,.266,.756,.091,.129,.79},
            {-.610,.251,.711,.081,.096,.78},
            {-.481,.236,.672,.051,.049,.64}};
        for(int k=0;k<rows;++k){
            const int i=k/step;
            const double t=(k%step)/double(step),dx=guides[i+1].x-guides[i].x;
            auto arc=[&](double Section::*member) {
                auto slope=[&](int j){
                    return (guides[j+1].*member-guides[j].*member)/(guides[j+1].x-guides[j].x);
                };
                auto blend=[](double a,double b){return a*b<=0.?0.:2.*a*b/(a+b);};
                const double d=slope(i);
                const double a=i?blend(slope(i-1),d):d,b=i<intervals-1?blend(d,slope(i+1)):d;
                return guides[i].*member+dx*t*(d*t*(3.-2.*t)+(1.-t)*((1.-t)*a-t*b));
            };
            keys[k]={guides[i].x+dx*t,arc(&Section::y),arc(&Section::z),
                     arc(&Section::w),arc(&Section::h),arc(&Section::round)};
        }
        keys.back()=guides[intervals];
    }
    SkinPoint sample(int k,double j,double side) const {
        const auto& r=keys[k];
        const double a=j*6.283185307179586/around;
        auto power=[&](double f){return std::copysign(std::pow(std::abs(f),r.round),f);};
        const double v=power(std::cos(a)),u=power(std::sin(a));
        return {r.x,side*r.y+r.w*u*(1.+.055*v),r.z+r.h*v};
    }
};

// Project artwork in x/z onto each triangle, never across a crease or from a
// flat card standing off the body. Barycentric coordinates carry the exact
// lateral location and interpolated shading normal of each clipped vertex.
namespace transfer {
struct XY {
    double x,y;
    XY operator-(XY a)const{return {x-a.x,y-a.y};}
    XY operator+(XY a)const{return {x+a.x,y+a.y};}
    XY operator*(double t)const{return {x*t,y*t};}
};
inline double cross(XY u,XY v){return u.x*v.y-u.y*v.x;}
struct Weight {double a,b,c;};
struct Triangle {
    XY p[3];
    double area;
    Triangle(XY a,XY b,XY c):p{a,b,c},area(cross(b-a,c-a)){}
    Weight locate(XY q) const {
        const double b=cross(q-p[0],p[2]-p[0])/area;
        const double c=cross(p[1]-p[0],q-p[0])/area;
        return {1.-b-c,b,c};
    }
    template<class Emit> void clip(XY a,XY b,XY c,Emit emit) const {
        if(std::abs(area)<1.e-12)return;
        // Convex intersection, at most six output vertices.
        XY input[8]={a,b,c},output[8];
        int count=3;
        for(int i=0;i<3;++i){
            const auto start=p[i],edge=p[(i+1)%3]-start;
            auto distance=[&](XY v){return cross(edge,v-start)*(area<0.?-1.:1.);};
            int n=0;
            XY u=input[count-1];
            double left=distance(u);
            for(int j=0;j<count;++j){
                const auto v=input[j];
                const double right=distance(v);
                if((left<0. && right>0.)||(left>0. && right<0.))
                    output[n++]=u+(v-u)*(left/(left-right));
                if(right>=0.)output[n++]=v;
                left=right;u=v;
            }
            if(n<3)return;
            count=n;
            for(int k=0;k<n;++k)input[k]=output[k];
        }
        for(int i=2;i<count;++i)
            if(std::abs(cross(input[i-1]-input[0],input[i]-input[0]))>2.e-11)
                emit(locate(input[0]),locate(input[i-1]),locate(input[i]));
    }
};
} // namespace transfer
} // namespace shsim::coachwork
