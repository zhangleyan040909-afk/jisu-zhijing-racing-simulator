#pragma once

#include "Circuit.h"
#include "Walls.h"
#include "raylib.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

// Standalone preview renderer. One static, non-indexed mesh for the whole world.
// Coordinates here are metres: X forward, Y up, Z to the right of the grid.
namespace scenery {
namespace detail {
using shsim::Circuit;

constexpr Color concrete{191,195,187,255}, roof{237,235,221,255}, steel{109,126,139,255};
constexpr Color glass{49,78,100,255}, dark{26,38,49,255}, red{204,39,44,255};
constexpr Color teal{0,150,142,255}, gold{251,194,53,255}, white{246,245,232,255};
constexpr Color pavement{83,85,88,255}, rubber{45,49,56,255};
constexpr double pi = 3.141592653589793;

inline Color tint(Color c, double shade) {
    return {static_cast<unsigned char>(shade*c.r), static_cast<unsigned char>(shade*c.g),
            static_cast<unsigned char>(shade*c.b), 255};
}

// Local frame: distance along tangent, height above surface, cross-track distance.
struct Frame {
    double x,z,c,s;
    explicit Frame(shsim::TrackPoint p) : x(p.x),z(p.y),c(std::cos(p.yaw)),s(std::sin(p.yaw)) {}
    Vector3 operator()(double along, double height, double across) const {
        return {static_cast<float>(x+along*c-across*s),static_cast<float>(height),
                static_cast<float>(z+along*s+across*c)};
    }
};

struct Batch {
    std::vector<float> xyz, uv;
    std::vector<unsigned char> rgba;
    // For ground shaders uv.x is lap station. Special values identify props.
    void put(Vector3 v, Color col, float u=8000, float n=0) {
        xyz.insert(xyz.end(), {v.x,v.y,v.z});
        uv.insert(uv.end(), {u,n});
        rgba.insert(rgba.end(), {col.r,col.g,col.b,255});
    }
    void tri(Vector3 a, Vector3 b, Vector3 c, Color col) {
        put(a,col); put(b,col); put(c,col);
    }
    void quad(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color col, float mat=8000) {
        put(a,col,mat); put(b,col,mat); put(c,col,mat);
        put(a,col,mat); put(c,col,mat); put(d,col,mat);
    }
    void strip(const Frame& a, const Frame& b, float start, float end,
               float left, float right, Color col, double h=0) {
        auto l=a(0,h,left), r=a(0,h,right), u=b(0,h,left), v=b(0,h,right);
        put(l,col,start,left); put(u,col,end,left); put(r,col,start,right);
        put(u,col,end,left); put(r,col,start,right); put(v,col,end,right);
    }
    // Coordinates are min/max bounds. Top, both ends and sides are pre-lit.
    void box(const Frame& f, double a, double b, double lo, double hi,
             double l, double r, Color color) {
        Vector3 aa=f(a,lo,l), ab=f(a,lo,r), ba=f(b,lo,l), bb=f(b,lo,r);
        Vector3 A=f(a,hi,l), B=f(a,hi,r), C=f(b,hi,l), D=f(b,hi,r);
        quad(A,B,D,C,color);
        quad(aa,ab,B,A,tint(color,0.93));
        quad(ba,bb,D,C,tint(color,0.62));
        quad(aa,A,C,ba,tint(color,0.75));
        quad(ab,B,D,bb,tint(color,0.85));
        if (lo>0) quad(aa,ab,bb,ba,tint(color,0.48));
    }
    template<class T> static T* copy(const std::vector<T>& values) {
        const auto bytes=static_cast<unsigned int>(values.size()*sizeof(T));
        auto* ptr=static_cast<T*>(MemAlloc(bytes));
        std::memcpy(ptr,values.data(),bytes);
        return ptr;
    }
    Mesh upload() const {
        Mesh m{};
        m.vertexCount=static_cast<int>(xyz.size()/3);
        m.triangleCount=m.vertexCount/3;
        m.vertices=copy(xyz); m.texcoords=copy(uv); m.colors=copy(rgba);
        UploadMesh(&m,false);
        return m;
    }
};

// Geometric track signage, readable without loading a font or a texture atlas.
inline void letters(Batch& b,const Frame& f,const char* text,double a,
                    double h,double across,double cell,Color ink) {
    constexpr const char* alphabet="0123456789SHANGIPT";
    constexpr unsigned rows[][7]={
        {14,17,17,17,17,17,14},{4,12,4,4,4,4,14},{14,17,1,6,8,16,31},
        {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
        {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
        {14,17,17,15,1,1,14},{15,16,16,14,1,1,30},{17,17,17,31,17,17,17},
        {14,17,17,31,17,17,17},{17,25,25,21,19,19,17},{15,16,16,23,17,17,14},
        {31,4,4,4,4,4,31},{30,17,17,30,16,16,16},{31,4,4,4,4,4,4}
    };
    double x=across-(std::strlen(text)*6.0-1)*cell*0.5;
    for (; *text; ++text,x+=cell*6) {
        const char* glyph=std::strchr(alphabet,*text);
        if (!glyph) continue;
        for (int y=0;y<7;++y) for (int i=0;i<5;++i) {
            const unsigned line=rows[glyph-alphabet][y];
            if (!(line&(16u>>i))) continue;
            const double left=x+i*cell,top=h+(3.5-y)*cell;
            while (i<4 && (line&(8u>>i))) ++i;
            const double right=x+(i+1)*cell;
            b.quad(f(a,top,left),f(a,top,right),f(a,top-cell,right),f(a,top-cell,left),ink);
        }
    }
}

inline void barriers(Batch& batch,const Circuit& course) {
    using shsim::WallKind;
    for (const auto& wall:shsim::wallsFor(course)) {
        const double dx=wall.b.x-wall.a.x,dy=wall.b.y-wall.a.y;
        const double length=std::hypot(dx,dy);
        const Frame f({wall.a.x,wall.a.y,std::atan2(dy,dx)});
        if(wall.kind==WallKind::PitDivider) {
            const double half=wall.radius-1.;
            batch.box(f,0,length,-.12,1.05,-half,half,concrete);
            batch.box(f,0,length,.64,.96,-half-.006,half+.006,
                      wall.station%40<10?red:dark);
            batch.box(f,length*.5-.055,length*.5+.055,1,3,.16,.34,steel);
            batch.box(f,0,length,2.88,3,.09,.28,steel);
            if(wall.station==5211) {
                for(int i=0;i<5;++i) {
                    const double bottom=i*.21;
                    batch.quad(f(-.011,bottom,-half),f(-.011,bottom,half),
                               f(-.011,bottom+.21,half),f(-.011,bottom+.21,-half),i%2?dark:gold);
                }
            }
            continue;
        }
        if(wall.kind==WallKind::EndCap) {
            const double direction=wall.station==282?-1.:1.;
            const double back=-wall.side*direction*.35;
            batch.box(f,0,length,-.12,1.12,(std::min)(0.,back),(std::max)(0.,back),dark);
            // The closure faces traffic at a narrowing. Chevrons point inboard.
            const double face=back>0?-.026:.026;
            for(double x=.15;x+1.<length;x+=1.25) {
                batch.quad(f(x,.56,face),f(x+.52,.56,face),f(x+1.02,1.06,face),f(x+.50,1.06,face),gold);
                batch.quad(f(x,.56,face),f(x+.52,.56,face),f(x+1.02,.06,face),f(x+.50,.06,face),gold);
            }
            continue;
        }
        const bool pit=wall.kind==WallKind::PitOuter;
        const double h=pit?.74:1.12,side=wall.side;
        const int block=wall.station/30;
        const Color board=pit?concrete:block%5==1?red:block%5==3?teal:concrete;
        batch.quad(f(0,-.12,0),f(length,-.12,0),f(length,h,0),f(0,h,0),board);
        batch.quad(f(0,h,0),f(length,h,0),f(length,h,.42*side),f(0,h,.42*side),roof);
        if (pit) {
            batch.quad(f(0,.27,-.012),f(length,.27,-.012),f(length,.55,-.012),f(0,.55,-.012),
                       wall.station%6==0?dark:gold);
            continue;
        }
        batch.quad(f(0,-.105,0),f(length,-.105,0),f(length,-.105,-side*1.6),f(0,-.105,-side*1.6),
                   {72,91,64,255});
        if(wall.station%6==0) batch.box(f,-.055,.055,1.1,3.8,-.07,.07,steel);
        for(double level:{1.14,2.45,3.7})
            batch.quad(f(0,level,0),f(length,level,0),f(length,level+.055,0),f(0,level+.055,0),steel);
    }
}

inline void landscape(Batch& batch,const Circuit& course) {
    const Frame home(course.at(0));
    batch.quad(home(-3000,-.12,-3000),home(3000,-.12,-3000),
               home(3000,-.12,3000),home(-3000,-.12,3000),{116,137,74,255},9000);
    const auto clear=[&course](Vector3 p,double threshold){
        return std::abs(course.project(p.x,p.z).offset)>threshold;
    };
    for (int i=0;i<1817;++i) {
        const int s=i*3;
        const Frame f(course.at(s)),g(course.at(s+3));
        const bool pit=s>=5049||s<231;
        batch.strip(f,g,float(s),float(s+3),-8,8,pavement);
        if(pit) batch.strip(f,g,float(s),float(s+3),8,18,{119,120,120,255});
        for (int side:{-1,1}) {
            const bool insidePit=side==1&&pit;
            if(insidePit) continue;
            const double sign=side;
            const bool bend=std::abs(f.s*g.c-f.c*g.s)>.003;
            const double lip=bend?.055:.012;
            const Color kerb=bend?(i%2?red:white):concrete;
            batch.quad(f(0,0,8*sign),g(0,0,8*sign),g(0,lip,9*sign),f(0,lip,9*sign),kerb);
            batch.quad(f(0,lip,9*sign),g(0,lip,9*sign),g(0,-.045,10.8*sign),f(0,-.045,10.8*sign),
                       bend?teal:tint(concrete,.75));
            // Lower runoff ribbons stay below the actual track at inner hairpins.
            batch.quad(f(0,-.06,10.7*sign),g(0,-.06,10.7*sign),
                       g(0,-.07,15*sign),f(0,-.07,15*sign),bend?Color{188,172,142,255}:Color{124,145,78,255});
        }
    }
    // Trees with fixed seed, faceted crowns and contact shadows.
    unsigned rng=137;
    auto random=[&rng](){rng=rng*1664525u+1013904223u;return (rng>>8)/16777216.0;};
    for (int i=0;i<1140;++i) {
        double s=280+random()*4780;
        const Frame f(course.at(s));
        const double d=(32+random()*101)*(random()>.5?1:-1);
        Vector3 o=f(0,0,d);
        if(!clear(o,25)||(o.z>-64&&o.z<63&&o.x>-320&&o.x<300))continue;
        if(d<0 && d>-75 && (std::abs(s-435)<130||std::abs(s-1470)<130||std::abs(s-4695)<130))continue;
        double h=5+random()*8, r=h*(.22+random()*.19);
        batch.box(f,-.19,.19,-.14,h*.53,d-.19,d+.19,{83,74,57,255});
        Color col=tint(i%3?Color{96,129,73,255}:Color{119,143,77,255},.72+random()*.26);
        const double lean=random()*.5-.25;
        for(int n=0;n<7;++n) {
            double t=n*2*pi/7,u=(n+1)*2*pi/7;
            const auto branch=[&](double angle,double height,double width){
                const double w=r*width*(1+.22*std::sin(4*angle+i));
                return f(r*lean+w*std::sin(angle),h*(height+.055*std::cos(angle*3+i)),d+w*std::cos(angle));
            };
            auto a=branch(t,.48,1),b=branch(u,.48,1),c=branch(u+.37,.83,.77),e=branch(t+.37,.83,.77);
            batch.tri(c,e,f(-r*.16,h,d),tint(col,.93-.07*std::sin(t)));
            batch.tri(a,b,e,tint(col,.69-.22*std::sin(t)));
            batch.tri(b,c,e,tint(col,.76-.21*std::sin(t)));
            batch.tri(a,b,f(0,h*.27,d),tint(col,.46));
            batch.tri(f(0,-.105,d),f(2*r*std::sin(t)+r,-.105,d+r*std::cos(t)),
                      f(2*r*std::sin(u)+r,-.105,d+r*std::cos(u)),{81,102,62,255});
        }
    }
    for(int i=0;i<146;++i) {
        const double theta=i*2*pi/146,rad=810+170*random();
        Frame f({230+rad*std::cos(theta),520+rad*std::sin(theta),theta});
        if(!clear(f(0,0,0),100))continue;
        const double h=16+random()*random()*86,w=8+random()*17;
        batch.box(f,-13,13,-.15,h,-w,w,{165,178,184,255});
        batch.box(f,-11,11,h,h+4,-w*.68,w*.68,{146,156,167,255});
        for(double a=6;a<h-3;a+=5)
            batch.quad(f(-13.1,a,-w),f(-13.1,a,w),f(-13.1,a+2,w),f(-13.1,a+2,-w),steel);
    }
}

// Glazed sky bridges, sweeping wing edges and steel supports above the pit straight.
inline void bridge(Batch& b,const Frame& f) {
    auto arch=[](double x){return 22-.0034*x*x;};
    for(int i=-20;i<20;++i) {
        const double l=i*2.5,r=l+2.5;
        const double h=arch(l),k=arch(r),a=-7-.0025*l*l,d=-7-.0025*r*r;
        b.quad(f(a,h,l),f(d,k,r),f(6,k,r),f(6,h,l),{90,106,118,255});
        b.quad(f(a,h,l),f(d,k,r),f(d,k+6,r),f(a,h+6,l),i%3?glass:Color{74,106,124,255});
        b.quad(f(6,h,l),f(6,k,r),f(6,k+6,r),f(6,h+6,l),glass);
        b.quad(f(a-1,h+6,l),f(d-1,k+6,r),f(8,k+6,r),f(8,h+6,l),roof);
        b.quad(f(a-1,h+6,l),f(d-1,k+6,r),f(d-1,k+7,r),f(a-1,h+7,l),roof);
        b.quad(f(a-.1,h,l),f(d-.1,k,r),f(d-.1,k+.6,r),f(a-.1,h+.6,l),red);
        b.box(f,a-.14,6.1,h-.45,h+.1,l-.13,l+.13,steel);
        b.box(f,a-.18,a+.08,h,h+6,l-.09,l+.09,roof);
    }
    for (int side:{-1,1}) {
        const double at=side*40.;
        for (int i=0;i<20;++i) {
            const double t=i*pi/10,u=t+pi/10;
            auto ring=[&f,at](double angle,double h,double r){
                return f(std::cos(angle)*r,h,at+std::sin(angle)*r);
            };
            b.quad(ring(t,0,6),ring(u,0,6),ring(u,18,8),ring(t,18,8),tint(glass,.84-.16*std::cos(t)));
            for(double level:{5.,9.,13.,16.})
                b.quad(ring(t,level,8),ring(u,level,8),ring(u,level+.4,8),ring(t,level+.4,8),concrete);
            b.quad(ring(t,24.5,9),ring(u,24.5,9),ring(u,26,13),ring(t,26,13),roof);
        }
    }
    b.box(f,-10.,-7.2,21.7,28,-18,18,red);
    letters(b,f,"SHANGHAI",-10.1,24.8,0,.49,white);
}

inline void buildings(Batch& b,const Circuit& course) {
    // Satellite stands with pale, scalloped umbrella roofs at the braking zones.
    for (double s:{435.,1470.,4695.}) {
        const Frame f(course.at(s));
        for(int i=-4;i<=4;++i) {
            const double x=i*16.;
            const auto p=f(x,0,-42);
            if(std::abs(course.project(p.x,p.z).offset)<35)continue;
            b.box(f,x-8,x+8,-.17,1.84,-58,-34,concrete);
            b.box(f,x-8,x+8,1.8,10.5,-58,-55,steel);
            b.quad(f(x-8,1.84,-34),f(x+8,1.84,-34),f(x+8,10.5,-55),f(x-8,10.5,-55),
                   i%3?Color{149,66,64,255}:Color{80,99,121,255},10000);
            b.quad(f(x-8,2,-34),f(x-7,2,-34),f(x-7,10.8,-55),f(x-8,10.8,-55),roof);
            b.box(f,x-.28,x+.28,0,16,-49,-48,concrete);
            for (int j=0;j<16;++j) {
                const auto edge=[&](int n) {
                    const double t=n*pi/8;
                    return f(x+9.8*std::cos(t),14.4+.4*std::cos(4*t),-48+13.6*std::sin(t));
                };
                b.tri(edge(j),edge(j+1),f(x,17.8,-48),tint(white,.89-.11*std::cos(j*pi/8)));
                b.tri(edge(j),edge(j+1),f(x,13.5,-48),tint(concrete,.81-.08*std::cos(j*pi/8)));
            }
        }
    }
    // Main stand, tiers, seats and a canopy made of folded sections.
    for (int i=-14;i<=17;++i) {
        const Frame f(course.at(i*14));
        b.box(f,-7.02,7.02,-.15,2,-50,-16,concrete);
        b.box(f,-7.03,7.03,2,20,-50,-47,steel);
        b.box(f,-7.,7.,1.65,3.5,-17,-15.6,i%4?dark:red);
        for (int tier=0;tier<2;++tier) {
            const double lo=tier*8.3+3, z=-17-tier*15;
            b.quad(f(-7,lo,z),f(7,lo,z),f(7,lo+7,z-13),f(-7,lo+7,z-13),
                   i%4==0?Color{148,69,67,255}:Color{50,82,101,255},10000);
            b.quad(f(-7,lo+7,z-13),f(7,lo+7,z-13),f(7,lo+7,z-17),f(-7,lo+7,z-17),dark);
            b.quad(f(-7,lo-1,z),f(7,lo-1,z),f(7,lo,z),f(-7,lo,z),tier?concrete:dark);
            b.quad(f(-7,lo+.14,z),f(-6,lo+.14,z),f(-6,lo+7.14,z-13),f(-7,lo+7.14,z-13),steel);
        }
        b.box(f,-.36,.36,0,24,-46,-45,concrete);
        b.quad(f(-7,25,-54),f(7,25,-54),f(7,22,-17),f(-7,22,-17),{130,148,159,255});
        b.quad(f(-7,22,-17),f(7,22,-17),f(7,23.2,-17),f(-7,23.2,-17),roof);
        b.quad(f(-.35,25,-54),f(.35,25,-54),f(.35,21.6,-17),f(-.35,21.6,-17),concrete);
        b.tri(f(0,15,-46),f(0,22,-43),f(0,22,-26),tint(steel,.63));
        if(i%3==0){
            b.box(f,-.08,.08,22.8,27,-17.5,-17.3,steel);
            b.quad(f(0,27,-17.4),f(3,26.7,-17.4),f(3,25.3,-17.4),f(0,25.6,-17.4),red);
        }
    }

    // Garages line up with the actual right-side service lane and its marked box.
    for(int i=-9;i<10;++i) {
        const Frame f(course.at(5350+15*i));
        const Color team=i==0?gold:i<0?red:teal;
        b.box(f,-7.51,7.51,-.12,4.6,21,42,concrete);
        b.box(f,-7.51,7.51,4.6,11.5,20,42,glass);
        for(double h:{4.6,7.8,11.5})
            b.box(f,-7.58,7.58,h,h+.44,18.9,42,roof);
        b.box(f,-7.51,7.51,3.75,4.64,19,21,team);
        for(int j=-1;j<=1;++j){
            const double x=5*j;
            b.box(f,x-2.2,x+2.2,-.1,3.7,20.8,21.2,dark);
            b.box(f,x-2,x+2,3.48,3.62,20.6,21.,white);
            b.box(f,x-2.45,x-2.23,-.09,11.61,19.85,21,steel);
            b.box(f,x-1.4,x+1.4,0,.66,19.85,20.58,team);
        }
        b.quad(f(-7.51,0,18),f(7.51,0,18),f(7.51,0,21),f(-7.51,0,21),tint(concrete,.54));
    }
    // Canopy and pit-stop gantry.
    const Frame box(course.at(5350));
    b.box(box,4.3,4.7,0,4.25,17.4,17.85,dark);
    b.box(box,4.25,4.75,3.9,4.27,12.8,18,gold);
    b.box(box,4.17,4.5,3.3,4.12,13.32,14.68,dark);
    letters(b,box,"PIT",4.125,3.72,14,.072,gold);
    for(double pos:{5160.,150.}){
        Frame f(course.at(pos));
        b.box(f,-.095,.095,0,2.9,18.05,18.2,steel);
        b.box(f,-.2,.2,1.5,2.9,17.35,18.95,white);
        letters(b,f,"80",-.23,2.2,18.15,.115,red);
    }
    bridge(b,Frame(course.at(-141)));
    bridge(b,Frame(course.at(131)));
    for(double pos:{0.,1430.,2999.}) {
        const Frame f(course.at(pos));
        for(double d:{-11.5,11.5}) {
            if(pos==0 && d>0) continue;
            b.box(f,-.4,.4,0,7.4,d-.36,d+.36,steel);
        }
        if (pos==0) b.box(f,-.4,.4,0,7.4,8.55,8.85,steel);
        b.box(f,-.6,.6,6.35,8.1,-12,12,dark);
        b.box(f,-.61,.61,7.93,8.23,-12,12,red);
        if (pos!=0) letters(b,f,pos==1430?"S1":"S2",-.65,7.15,0,.18,white);
        if(pos==0) for (int j=-2;j<=2;++j){
            double z=j*.75;
            b.box(f,-.32,.32,5.52,6.35,z-.32,z+.32,dark);
            b.box(f,-.35,-.32,5.78,6.16,z-.18,z+.18,{113,35,30,255});
        }
    }
    // Entry marker appears on the right shoulder before the service-lane split.
    {
        const Frame f(course.at(5034));
        b.box(f,-.10,.10,0,4.,11.7,11.9,steel);
        b.box(f,-.20,.20,2.,4.,9.8,14.0,dark);
        letters(b,f,"PIT",-.26,3.03,11.34,.123,gold);
        b.tri(f(-.27,2.6,12.95),f(-.27,3.4,12.95),f(-.27,3.,13.75),gold);
    }
    // Reassure drivers leaving the box before the lane tapers away.
    for(double s:{166.,199.}) {
        const Frame f(course.at(s));
        b.box(f,-.09,.09,.1,2.7,18.7,18.9,steel);
        b.box(f,-.22,.22,1.3,2.85,17.45,20.15,dark);
        b.tri(f(-.25,2.075,17.58),f(-.25,2.72,18.65),f(-.25,1.43,18.65),gold);
        b.quad(f(-.25,1.88,18.55),f(-.25,1.88,19.98),
               f(-.25,2.27,19.98),f(-.25,2.27,18.55),gold);
    }
    // Braking references on the outside of the approach.
    for(int turn:{0,5,8,10,13,15}) {
        const double sign=(turn==8||turn==10||turn==15)?1:-1;
        for(int m:{50,100,150}) {
            const Frame f(course.at(Circuit::TurnS[turn]-m));
            const double d=sign*((turn==15 && m<150)?19.2:11.4);
            const auto at=f(0,0,d);
            if(std::abs(course.project(at.x,at.z).offset)<10)continue;
            b.box(f,-.09,.09,-.1,1.9,d-.07,d+.07,steel);
            b.box(f,-.16,.16,.58,2.1,d-1.43,d+1.43,white);
            letters(b,f,m==50?"50":m==100?"100":"150",-.2,1.34,d,.14,dark);
        }
    }
}

// UV channels encode the signed lateral distance and lap position of each road
// sample. Paint is evaluated directly on the road surface to avoid z fighting.
inline const char* vertexSource=R"GLSL(#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;
out vec3 color;
out vec2 station;
out vec3 world;
uniform mat4 mvp;
void main(){
    world=vertexPosition;
    color=vertexColor.rgb;
    station=vertexTexCoord;
    gl_Position=mvp*vec4(world,1.);
}
)GLSL";

inline const char* fragmentSource=R"GLSL(#version 330
in vec3 world;
in vec3 color;
in vec2 station;
out vec4 finalColor;
float randomAt(vec2 p) {
    vec3 a=fract(p.xyx*vec3(.1031,.103,.0973));
    a+=dot(a,a.yzx+33.33);
    return fract((a.x+a.y)*a.z);
}
float line(float d,float width,float aa) {
    return 1.-smoothstep(width-aa,width+aa,abs(d));
}
void main(){
    vec3 c=color;
    float z=1./gl_FragCoord.w;
    vec2 xz=world.xz;
    vec3 paint=vec3(.98,.965,.919);
    if(station.x<6000.) {
        float s=station.x;
        float u=s>4000.?s-5451.:s;
        float v=station.y;
        float aa=clamp(fwidth(v)*.5,.008,.11);
        float across=abs(v);
        float grit=randomAt(floor(xz*43.))-.5;
        float grit2=randomAt(floor(xz*9.))-.5;
        c+=(grit*.066+grit2*.044)*(1.-smoothstep(5.,34.,z));
        c+=.01*sin(s*.85)+.013*cos(v*1.34+s*.05)+.012*cos(v*16.+s*.021);
        c-=.026*line(mod(v,4.),.045,aa);
        if(v<8.) {
            float braking=0.;
            if (s>4530. && s<4810.) braking=smoothstep(4540.,4690.,s);
            if (s>1400. && s<1590.) braking=smoothstep(1400.,1500.,s);
            if (s>2900. && s<3155.) braking=smoothstep(2900.,3040.,s);
            float path=v+3.4*sin(s*.014);
            c*=1.-(.15+.17*braking)*exp(-.18*path*path);
            c*=1.-.24*braking*line(abs(path)-.91,.18,.1);
            if(v<0. || u<126. || u>230. || mod(u,6.)<3.)
                c=mix(c,paint,line(across-7.76,.13,aa));
            if (u>-164. && u<89.) {
                float side=mod(u+164.,24.)<12.?-1.:1.;
                float along=mod(u+164.,12.);
                float q=abs(v-side*4.);
                if((q<1.3 && abs(along-7.)<.08)||(abs(q-1.24)<.07 && along>5.4 && along<7.))
                    c=paint;
                if(q<.12 && along>4. && along<5.) c=vec3(.96,.75,.24);
            }
            if(abs(u)<.75 && z<120.)
                c=mix(vec3(.12),paint,mod(floor((u+.75)/.375)+floor(v/.375),2.));
            if(abs(s-1430.)<.14 || abs(s-2999.)<.14) c=paint;
        } else {
            c=mix(c,paint,line(v-17.64,.105,aa));
            if(u<126.)c=mix(c,vec3(.13,.68,.79),line(v-9.5,.29,aa));
            if(abs(u+291.)<.35 || abs(u-150.)<.35) c=paint;
            if(abs(u+101.)<4.3 && v>10. && v<17.5) {
                c=mix(c,vec3(.16,.19,.205),.82);
                if(abs(abs(v-14.)-1.8)<.105||abs(abs(u+101.)-3.5)<.11)c=vec3(1.,.73,.12);
                if(abs(v-14.)<.1||abs(u+101.)<.07)c=paint;
            }
        }
        // After the divider ends at s=125, progressively lead cars left.
        if(u>126. && u<220.) {
            float along=mod(u-126.,16.)-8.;
            float left=14.0-(u-126.)*.085-along*.12-v;
            bool stem=along>-4. && along<1.4 && abs(left)<.21;
            bool head=along>=1.4 && along<4. && abs(left)<(4.-along)*.48;
            if(stem || head)c=vec3(1.,.75,.14);
        }
        float shadow=line(u+135.-v*.22,7.8,1.)+line(u-137.-v*.22,7.8,1.)+
                     line(u-2.3-v*.2,.72,.25);
        if(u>-232. && u<57. && v>16.7)shadow+=.62;
        c*=mix(vec3(1.),vec3(.56,.63,.72),clamp(shadow,0.,1.));
    } else if (station.x>9500.) {
        // Coloured crowd clusters with dark aisles.
        float seat=randomAt(floor(world.xy*vec2(2.,2.5)));
        float detail=1.-smoothstep(29.,135.,z);
        c=mix(c,seat>.8?vec3(.91,.86,.77):seat>.66?vec3(.79,.18,.14):vec3(.16,.23,.31),detail*.66);
        c*=1.-.21*detail*step(.88,fract(world.y*2.));
    } else if (station.x>8500.) {
        c*=.88+.08*sin(xz.x*1.82)+.08*randomAt(floor(xz*4.));
    } else if(color.b>color.r*1.55 && color.g<.52) {
        c+=vec3(.035,.05,.056)*(.5+.5*sin(world.y*1.2));
    }
    float haze=1.-exp(-pow(max(.0,z-38.)*.00172,1.37));
    finalColor=vec4(mix(c,vec3(.784,.845,.865),clamp(haze,0.,.95)),1.);
}
)GLSL";

struct World {
    bool ready=false;
    Material material{};
    Mesh mesh{};
    void build(const Circuit& course) {
        Batch batch;
        batch.xyz.reserve(1900000);
        batch.uv.reserve(1300000);
        batch.rgba.reserve(2500000);
        landscape(batch,course);
        barriers(batch,course);
        buildings(batch,course);
        mesh=batch.upload();
        material=LoadMaterialDefault();
        material.shader=LoadShaderFromMemory(vertexSource,fragmentSource);
        ready=true;
    }
};

inline World& instance() {
    static World scene;
    return scene;
}
} // namespace detail

// All objects are static; batching avoids per-object draw calls even at high speed.
inline void draw(const shsim::Circuit& course, double /*station*/) {
    auto& scene=detail::instance();
    if(!scene.ready) scene.build(course);
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    Matrix identity{};
    identity.m0=identity.m5=identity.m10=identity.m15=1.f;
    DrawMesh(scene.mesh,scene.material,identity);
    rlEnableBackfaceCulling();
}

// Invoke before CloseWindow(), while the GL context is current.
inline void shutdown() {
    auto& scene=detail::instance();
    if(!scene.ready)return;
    UnloadMesh(scene.mesh);
    UnloadMaterial(scene.material);
    scene={};
}
} // namespace scenery
