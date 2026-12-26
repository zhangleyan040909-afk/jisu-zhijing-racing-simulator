#pragma once

#include "raylib.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <vector>

// Original metre-scale demonstrator. Local +X is forward, +Y up and +Z right.
// Geometry is baked only when the livery or view changes. No GPU assets to own.
namespace garage {
namespace detail {
using V = Vector3;
constexpr float tau = 6.283185307f;
constexpr Color carbon{26,31,40,255}, rubber{31,33,38,255}, dark{9,13,20,255},
                alloy{140,157,176,255}, ice{239,245,250,255}, gold{255,182,42,255};
struct Paint { Color base, stripe, tip; };
constexpr Paint paints[] = {
    {{27,53,116,255}, {255,91,20,255}, {255,203,37,255}},
    {{169,186,203,255}, {0,229,199,255}, {20,50,65,255}},
    {{207,17,34,255}, {255,246,219,255}, {131,8,21,255}}
};
inline V add(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline V sub(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline V mul(V a,float s){return {a.x*s,a.y*s,a.z*s};}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V unit(V a){return mul(a,1.0f/std::sqrt(dot(a,a)+1e-14f));}
inline unsigned char channel(float v){return static_cast<unsigned char>(std::clamp(v,0.f,255.f));}
inline Color lit(Color c,V n,float gloss) {
    // A broad overhead softbox and a sharper strip reflected on the shoulders.
    const float light = .63f+.36f*n.y+.30f*std::fabs(n.z)+.14f*n.x;
    const float strip = std::exp(-110.f*(n.y-.73f)*(n.y-.73f));
    const float shine = gloss*(63*strip+17*std::pow(std::fabs(n.y),8.f));
    return {channel(c.r*light+shine),channel(c.g*light+shine),channel(c.b*light+shine*1.12f),c.a};
}
struct Section { float x,y,z,w,h; };  // x station, centre, half-width and half-height
struct Vertex { V p; Color c; };
struct Mesh {
    std::vector<Vertex> points;
    void face(V a,V b,V c,V d,V out,Color paint,float gloss=.55f) {
        V n=unit(cross(sub(b,a),sub(d,a)));
        if(dot(n,out)<0){std::swap(b,d);n=mul(n,-1);}
        const Color shade=lit(paint,n,gloss);
        for(V p:{a,b,c,a,c,d}) points.push_back({p,shade});
    }
    // Rounded rectangular cross sections follow the changing monocoque profile.
    static V sample(Section s,int i) {
        const float a=tau*i/24;
        auto soften=[](float f){return std::copysign(std::pow(std::fabs(f),.72f),f);};
        return {s.x,s.y+soften(std::cos(a))*s.h,s.z+soften(std::sin(a))*s.w};
    }
    void loft(std::initializer_list<Section> rings,Color base,Color band={},int stripe=0) {
        const Section* r=rings.begin();
        for(int j=0;j<24;++j){
            for(size_t k=1;k<rings.size();++k) {
                V a=sample(r[k-1],j), b=sample(r[k],j);
                const bool accented=(j==stripe || j==23-stripe) && band.a;
                face(a,b,sample(r[k],j+1),sample(r[k-1],j+1),
                     {0,a.y-r[k-1].y,a.z-r[k-1].z},accented?band:base,.86f);
            }
            for(const auto* end:{r,r+rings.size()-1}){
                V center{end->x,end->y,end->z};
                const float sign=end==r?-1.f:1.f;
                face(center,sample(*end,j),sample(*end,j+1),sample(*end,j+1),{sign,0,0},base);
            }
        }
    }
    void rod(V a,V b,float radius,Color c,int sides=8) {
        const V dir=unit(sub(b,a));
        const V u=mul(unit(cross(dir,std::fabs(dir.y)>.95f?V{0,0,1}:V{0,1,0})),radius);
        const V v=cross(dir,u);
        V p=u;
        for(int i=1;i<=sides;i++){
            V q=add(mul(u,std::cos(tau*i/sides)),mul(v,std::sin(tau*i/sides)));
            face(add(a,p),add(a,q),add(b,q),add(b,p),p,c);
            p=q;
        }
    }
    void shadow(float x,float z,float dx,float dz) {
        auto edge=[=](float a,float r){return V{x+std::cos(a)*dx*r,.009f,z+std::sin(a)*dz*r};};
        for(int j=0;j<40;++j) {
            const float a=tau*j/40,b=tau*(j+1)/40;
            const V p=edge(a,.66f),q=edge(b,.66f),r=edge(a,1),s=edge(b,1);
            const Color black{4,6,11,148},clear{4,6,11,0};
            points.insert(points.end(),{{{x,.009f,z},black},{q,black},{p,black},
                {p,black},{q,black},{s,clear},{p,black},{s,clear},{r,clear}});
        }
    }
    void submit() const {
        rlBegin(RL_TRIANGLES);
        for(const Vertex& v:points){
            rlColor4ub(v.c.r,v.c.g,v.c.b,v.c.a);
            rlVertex3f(v.p.x,v.p.y,v.p.z);
        }
        rlEnd();
    }
};

inline Mesh makeWheel(bool front) {
    Mesh m;
    constexpr int steps=36;
    const float w=front?.152f:.196f;
    auto point=[](int i,float radius,float z) {
        const float a=tau*i/steps;
        return V{radius*std::cos(a),radius*std::sin(a),z};
    };
    for(int i=0;i<steps;i++){
        V radial=point(i,1,0);
        auto belt=[&](float ra,float za,float rb,float zb,Color c,V out,float gloss=.16f){
            m.face(point(i,ra,za),point(i+1,ra,za),point(i+1,rb,zb),point(i,rb,zb),out,c,gloss);
        };
        belt(.36f,-w+.036f,.36f,w-.036f,rubber,radial);
        for(float side:{-1.f,1.f}){
            const V axis{0,0,side};
            auto ring=[&](float a,float b,float depth,Color c,float gloss=.12f){
                belt(a,side*depth,b,side*depth,c,axis,gloss);
            };
            belt(.36f,side*(w-.036f),.353f,side*(w-.011f),rubber,radial);
            belt(.353f,side*(w-.011f),.331f,side*w,rubber,radial);
            ring(.331f,.237f,w,rubber);
            ring(.311f,.301f,w+.001f,gold);
            if(i%12<5) ring(.294f,.275f,w+.001f,ice);
            ring(.246f,.229f,w+.002f,alloy);
            belt(.231f,side*w,.231f,side*(w-.02f),carbon,mul(radial,-1));
            ring(.23f,.002f,w-.02f,dark);
            if(i%3==0) ring(.203f,.057f,w-.013f,{59,69,82,255},.85f);
            ring(.085f,.053f,w-.007f,alloy);
            ring(.053f,.001f,w,dark);
            ring(.034f,.002f,w+.002f,i%6<3?gold:alloy);
        }
    }
    return m;
}

inline void wings(Mesh& m,Paint p) {
    for(float side:{-1.f,1.f}) {
        // Swept front aerofoils with stacked trailing elements.
        for(int j=0;j<4;++j){
            auto edge=[=](int i,bool trailing) {
                const float t=i/10.f;
                return V{2.67f-.18f*t*t-.096f*j-(trailing?.124f:0.f),
                         .079f+.043f*j+.066f*t*t+(trailing?.042f:0.f),side*t*.967f};
            };
            for(int i=0;i<10;i++){
                V a=edge(i,false),b=edge(i,true),c=edge(i+1,true),d=edge(i+1,false);
                m.face(a,b,c,d,{0,1,0},j==3?p.base:carbon);
                m.face(d,c,b,a,{0,-1,0},dark);
                m.rod(a,d,.008f,j==0?p.stripe:carbon,4);
            }
        }
        const float outer=side*.96f;
        m.loft({{2.05f,.216f,outer,.011f,.15f},{2.31f,.186f,outer,.012f,.115f},
                {2.52f,.144f,outer,.01f,.072f}},p.base,p.stripe,4);
        m.rod({2.25f,.25f,.1f*side},{2.44f,.115f,.13f*side},.026f,carbon);
        // Rear wing fence and twin pylons.
        m.loft({{-2.67f,.779f,side*.535f,.014f,.207f},{-2.42f,.741f,side*.535f,.013f,.216f},
                {-2.18f,.77f,side*.535f,.011f,.098f}},p.base,p.stripe,6);
        m.rod({-1.89f,.32f,.115f*side},{-2.43f,.772f,.115f*side},.032f,carbon);
        m.rod({-2.38f,.126f,.37f*side},{-2.38f,.426f,.37f*side},.022f,carbon);
    }
    m.loft({{-2.55f,.854f,0,.53f,.022f},{-2.29f,.755f,0,.53f,.043f},
            {-2.18f,.759f,0,.53f,.012f}},carbon);
    m.loft({{-2.66f,.972f,0,.54f,.015f},{-2.48f,.875f,0,.54f,.033f}},p.base,p.stripe,1);
    m.rod({-2.65f,.976f,-.54f},{-2.65f,.976f,.54f},.011f,p.stripe);
    m.loft({{-2.43f,.38f,0,.53f,.015f},{-2.19f,.265f,0,.52f,.041f}},carbon);
    m.loft({{-2.452f,.306f,0,.063f,.036f},{-2.40f,.306f,0,.063f,.036f}},Color{255,43,22,255});
}

inline Mesh makeChassis(Paint p,bool cockpit) {
    Mesh m;
    if(!cockpit) {
        m.shadow(0,0,2.93f,1.15f);
        m.loft({{-2.36f,.148f,0,.51f,.078f},{-1.41f,.078f,0,.61f,.036f},
                {-1.12f,.071f,0,.812f,.022f},{.4f,.071f,0,.82f,.022f},{.81f,.13f,0,.31f,.04f}},carbon);
        m.loft({{-2.29f,.277f,0,.17f,.114f},{-1.39f,.341f,0,.374f,.21f},
                {-.65f,.431f,0,.395f,.241f},{.25f,.375f,0,.35f,.186f}},p.base,p.stripe,5);
        // Engine spine, airbox and rear diffuser channels.
        m.loft({{-2.25f,.457f,0,.065f,.045f},{-1.53f,.523f,0,.18f,.198f},
                {-1.16f,.611f,0,.232f,.298f},{-.813f,.735f,0,.198f,.403f},
                {-.696f,.745f,0,.144f,.326f}},p.base,p.stripe,3);
        m.loft({{-.842f,1.049f,0,.127f,.107f},{-.68f,1.047f,0,.118f,.09f}},p.tip);
        m.loft({{-.68f,1.047f,0,.099f,.073f},{-.672f,1.047f,0,.102f,.074f}},dark);
        for(int i=-3;i<=3;i++){
            float z=.151f*i;
            m.loft({{-2.397f,.141f,z,.009f,.104f},{-2.03f,.09f,z,.009f,.047f}},carbon);
        }
        wings(m,p);
    }
    // The same tapered nose, mirrors and exposed front suspension in both views.
    m.loft({{.058f,.446f,0,.353f,.229f},{.461f,.427f,0,.298f,.204f},
            {1.096f,.413f,0,.232f,.138f},{1.57f,.38f,0,.179f,.108f},
            {2.10f,.276f,0,.13f,.082f},{2.56f,.195f,0,.096f,.055f},
            {2.63f,.179f,0,.058f,.041f}},p.base,p.stripe,2);
    m.loft({{2.26f,.243f,0,.126f,.079f},{2.54f,.195f,0,.108f,.062f},
            {2.642f,.18f,0,.061f,.043f}},p.tip);
    for(float s:{-1.f,1.f}){
        for(bool front:{true,false}){
            if(cockpit&&!front) continue;
            float x=front?1.665f:-1.745f, z=s*(front?.718f:.656f);
            if(!cockpit)m.shadow(x,s*.794f,.51f,.32f);
            for(float y:{.219f,.445f}){
                m.rod({x-.553f,y,s*.156f},{x,y,z},.021f,carbon);
                m.rod({x+.276f,y-.051f,s*.11f},{x,y,z},.021f,carbon);
            }
            m.rod({x-.337f,.507f,s*.133f},{x,.214f,z},.02f,alloy);
            m.rod({x+.116f,.31f,s*.141f},{x+.116f,.31f,z},.014f,dark);
        }
        m.loft({{-.76f,.603f,s*.31f,.072f,.106f},{-.296f,.624f,s*.331f,.057f,.103f},
                {.145f,.583f,s*.288f,.073f,.091f}},p.base,p.stripe,2);
        m.rod({.044f,.603f,.278f*s},{.069f,.694f,.586f*s},.015f,carbon);
        m.loft({{-.013f,.69f,s*.62f,.104f,.044f},{.066f,.69f,.62f*s,.1f,.041f},
                {.102f,.687f,.62f*s,.067f,.024f}},p.base,p.stripe,5);
        m.loft({{-.018f,.69f,s*.62f,.089f,.032f},{-.01f,.69f,.62f*s,.089f,.03f}},alloy);
        if(cockpit) continue;
        // Undercut side pods with a black aperture, short fins and a bright sill.
        m.loft({{-1.624f,.292f,.365f*s,.105f,.099f},{-1.273f,.305f,.448f*s,.193f,.161f},
                {-.807f,.346f,.535f*s,.243f,.212f},{-.13f,.371f,.535f*s,.271f,.22f},
                {.204f,.411f,.538f*s,.26f,.157f},{.326f,.439f,.529f*s,.233f,.095f}},p.base,p.stripe,4);
        m.loft({{.322f,.441f,s*.529f,.211f,.078f},{.339f,.439f,s*.529f,.208f,.066f}},dark);
        m.rod({-1.108f,.108f,.788f*s},{.398f,.105f,.8f*s},.015f,p.stripe);
        for(int j=0;j<6;++j){
            float x=-.33f-.07f*j, y=.58f-j*.003f;
            m.rod({x,y,.428f*s},{x-.072f,y-.026f,.675f*s},.011f,dark,5);
        }
        V prev{-.758f,.792f,s*.292f};
        for(V next: {V{-.537f,.98f,s*.3f},V{-.209f,.982f,.289f*s},
                     V{.023f,.962f,.218f*s},V{.143f,.913f,.089f*s},V{.156f,.903f,0}}){
            m.rod(prev,next,.029f,carbon,10);prev=next;
        }
    }
    if(!cockpit) {
        m.rod({.157f,.907f,0},{.223f,.627f,0},.028f,carbon);
        m.loft({{-.72f,.625f,0,.286f,.101f},{.073f,.609f,0,.277f,.087f}},dark);
        // Driver's helmet shell, smoked visor and reflective brow.
        m.loft({{-.644f,.832f,0,.08f,.096f},{-.553f,.85f,0,.143f,.164f},
                {-.431f,.848f,0,.15f,.161f},{-.338f,.821f,0,.115f,.113f},
                {-.302f,.794f,0,.09f,.06f}},p.tip,ice,2);
        m.loft({{-.504f,.871f,0,.155f,.05f},{-.391f,.871f,0,.144f,.06f},
                {-.301f,.868f,0,.096f,.047f}},Color{21,39,58,255},alloy,2);
    }
    return m;
}
} // namespace detail

inline void drawCar(int livery,float steer,float wheelSpin,bool cockpit) {
    using namespace detail;
    static const Mesh frontWheel=makeWheel(true),rearWheel=makeWheel(false);
    static Mesh chassis;
    static int key=-1;
    const int paint=std::clamp(livery,0,2);
    const int nextKey=paint*2+(cockpit?1:0);
    if(key!=nextKey){chassis=makeChassis(paints[paint],cockpit);key=nextKey;}
    chassis.submit();
    for(float side:{-1.f,1.f}){
        for(bool front:{true,false}){
            if(cockpit&&!front) continue;
            rlPushMatrix();
            rlTranslatef(front?1.665f:-1.745f,.36f,side*(front?.828f:.789f));
            if(front) rlRotatef(-steer*360.f/tau,0,1,0);
            rlRotatef(-wheelSpin*360.f/tau,0,0,1);
            (front?frontWheel:rearWheel).submit();
            rlPopMatrix();
        }
    }
}
} // namespace garage
