#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace shsim::meadow {
// All coordinates are circuit metres. Keep the final triangles, not the
// temporary UE vertices, so photography can leave the track altogether.
enum class Kind : unsigned char { Field, Bank, Margin, Shore, Garden, Cover, Water };
struct Point {double x,y,z;};
struct Hit {
    double z=-1.e6,dx=0.,dy=0.;
    Kind kind=Kind::Field;
    bool shade=false;
};
struct Atlas {
    static constexpr int step=4,width=672;
    struct Facet {
        float x,y,z,bx,by,cx,cy,dx,dy;
        Kind kind;
    };
    std::vector<Facet> faces;
    std::vector<std::vector<int>> bins;
    // One byte per 4 m bin. The grass candidate bit is broad phase only:
    // overlapping water and hardscape still go through the triangle test.
    static constexpr unsigned char shaded=1,plantable=2;
    std::vector<unsigned char> flags;
    Atlas():bins(width*width),flags(width*width){faces.reserve(145000);}
    static int cell(double p){return std::clamp(int(std::floor(p/step))+width/2,0,width-1);}
    static int index(double x,double y){return cell(x)+width*cell(y);}
    void shelter(double x,double y,double reach){
        for(int j=cell(y-reach);j<=cell(y+reach);++j)
            for(int i=cell(x-reach);i<=cell(x+reach);++i)flags[i+width*j]|=shaded;
    }
    void add(Point a,Point b,Point c,Kind kind,double minArea=.00001){
        // Never include the 7.6 km fallback plane, steep skirts or bolts.
        if(std::max({a.z,b.z,c.z})<=-7.16)return;
        const double u=b.x-a.x,v=b.y-a.y,l=c.x-a.x,m=c.y-a.y,det=u*m-v*l;
        if(std::abs(det)<minArea)return;
        const double dx=((b.z-a.z)*m-(c.z-a.z)*v)/det;
        const double dy=((c.z-a.z)*u-(b.z-a.z)*l)/det;
        if(dx*dx+dy*dy>2.6)kind=Kind::Cover;
        const int id=int(faces.size());
        faces.push_back({float(a.x),float(a.y),float(a.z),float(m/det),float(-l/det),
                         float(-v/det),float(u/det),float(dx),float(dy),kind});
        const int x0=cell(std::min({a.x,b.x,c.x})),x1=cell(std::max({a.x,b.x,c.x}));
        const int y0=cell(std::min({a.y,b.y,c.y})),y1=cell(std::max({a.y,b.y,c.y}));
        for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
            const int key=x+width*y;
            bins[key].push_back(id);
            if(kind!=Kind::Cover && kind!=Kind::Water)flags[key]|=plantable;
        }
    }
    bool mayGrow(int tileX,int tileY,int span)const{
        const int x0=cell(double(tileX)*span),y0=cell(double(tileY)*span);
        const int x1=cell(double(tileX+1)*span-.000001),y1=cell(double(tileY+1)*span-.000001);
        for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x)
            if(flags[x+width*y]&plantable)return true;
        return false;
    }
    bool sample(double x,double y,Hit& h)const{
        const auto key=index(x,y);
        double hard=-1.e6;
        h=Hit{};
        if(!(flags[key]&plantable))return false;
        for(int i:bins[key]){
            const auto& f=faces[i];
            const double u=x-f.x,v=y-f.y,b=u*f.bx+v*f.by;
            if(b<-.00002 || b>1.00002)continue;
            const double c=u*f.cx+v*f.cy;
            if(c<-.00002 || b+c>1.00002)continue;
            if(f.kind==Kind::Water)return false;
            const double z=f.z+u*f.dx+v*f.dy;
            if(f.kind==Kind::Cover){hard=std::max(hard,z);continue;}
            if(z>h.z)h={z,f.dx,f.dy,f.kind,(flags[key]&shaded)!=0};
        }
        return h.z> -7.13 && h.z>hard+.045;
    }
};

// A fixed-size pool follows the actual view, including stopped photo cameras.
// Strata use identical seeds across LOD changes and never depend on frame time.
struct Tile {
    int x=0,y=0,tier=0,quality=-1;
    static constexpr int size=12;
    bool same(const Tile& b)const{return x==b.x && y==b.y;}
};
struct Pool {
    static constexpr int capacity=69;
    struct Job {int slot;Tile tile;};
    std::array<Tile,capacity> live{};
    std::array<Job,capacity> queue{};
    int count=0,next=0,lastQuality=-1,cx=0,cy=0;
    static double ahead(double height,double downward){
        // Height is above the local ground. T2 rises seven metres above
        // the control line, so absolute Z would leave the foreground bare.
        return std::clamp((height-1.5)/std::max(.28,downward),6.,158.);
    }
    void plan(double x,double y,int quality,double forwardX=0.,double forwardY=0.){
        auto snap=[&](double at,int prior){
            if(lastQuality>=0 && std::abs(at-(prior+.5)*Tile::size)<.5*Tile::size+.65)return prior;
            return int(std::floor(at/Tile::size));
        };
        const int px=snap(x,cx),py=snap(y,cy);
        if(px==cx && py==cy && lastQuality==quality)return;
        const bool reset=lastQuality!=quality;
        lastQuality=quality;cx=px;cy=py;next=count=0;
        std::array<bool,capacity> used{};
        struct Request{int d,slot; Tile tile;};
        std::array<Request,capacity> desired{};
        int n=0;
        const int limit=quality==0?5:quality==1?13:20;
        for(int j=-4;j<=4;++j)for(int i=-4;i<=4;++i){
            const int d=i*i+j*j;
            if(d>limit)continue;
            const Tile target{cx+i,cy+j,d<=2?3:d<=6?2:1,quality};
            int slot=-1;
            for(int k=0;k<capacity;++k)if(live[k].tier && live[k].same(target)){
                slot=k;used[k]=true;break;
            }
            // Keep foreground and incoming tiles ahead of distant, receding
            // downgrades if the camera crosses another cell before settling.
            const int delay=slot>=0 && !reset && live[slot].tier>target.tier?60:0;
            const int behind=(i*forwardX+j*forwardY<-.4 && d>2)?25:0;
            desired[n++]={d+delay+behind,slot,target};
        }
        std::sort(desired.begin(),desired.begin()+n,[](const Request& a,const Request& b){return a.d<b.d;});
        int vacant=0;
        for(int i=0;i<n;++i){
            auto& r=desired[i];
            if(r.slot<0){
                while(vacant<capacity && used[vacant])++vacant;
                r.slot=vacant;used[vacant]=true;
            }else if(!reset && live[r.slot].quality==quality && live[r.slot].tier==r.tile.tier)continue;
            queue[count++]={r.slot,r.tile};
        }
        for(int i=0;i<capacity;++i)if(!used[i] && live[i].tier)queue[count++]={i,{}};
    }
    template<class Apply>void advance(Apply apply){
        // Do not upload several dense centre tiles on one racing frame.
        for(int budget=3;next<count && budget>0;){
            const auto job=queue[next++];
            apply(job.slot,job.tile);
            live[job.slot]=job.tile;
            budget-=job.tile.tier==3?3:1;
        }
    }
};
inline std::uint32_t mix(std::uint32_t k){
    k^=k>>16;k*=0x7feb352du;k^=k>>15;k*=0x846ca68bu;return k^(k>>16);
}
struct Seeds {
    std::uint32_t state;
    double get(){state=mix(state+0x9e3779b9u);return (state>>8)/16777216.;}
};
struct Clump {
    Point base,edge;
    double height,tone,phase,hue;
    int blades;
    bool reed;
};

// 'margin' returns the local distance from the end of the sealed strip.
// The existing kerb fringe owns its close row on medium/high settings.
template<class Margin,class Emit>
void grow(const Atlas& atlas,Tile tile,int quality,Margin margin,Emit emit){
    if(!atlas.mayGrow(tile.x,tile.y,Tile::size))return;
    const auto seed=mix(std::uint32_t(tile.x)*2246822519u+std::uint32_t(tile.y)*3266489917u);
    const int total=quality==0?(tile.tier==3?203:64):
                    tile.tier==3?(quality==1?698:991):tile.tier==2?304:132;
    for(int k=0;k<total;++k){
        Seeds rnd{mix(seed+std::uint32_t(k))};
        const double x=tile.x*Tile::size+rnd.get()*Tile::size;
        const double y=tile.y*Tile::size+rnd.get()*Tile::size;
        Hit bed;
        if(!atlas.sample(x,y,bed))continue;
        const bool lawn=bed.kind==Kind::Margin || bed.kind==Kind::Garden;
        const bool reed=bed.kind==Kind::Shore;
        if(bed.kind==Kind::Margin){
            const double offset=margin(x,y);
            if(offset<(quality>0?2.55:.34))continue;
            if(quality && offset<4. && rnd.get()<.58)continue;
        }
        const double patch=.5+.24*std::sin(.43*x+.13*y)+.16*std::cos(.84*y-.29*x)+.10*std::sin(2.7*x+1.37*y);
        if(rnd.get()>(reed?.73:.50)+.57*patch)continue;
        const double a=6.28318530718*rnd.get();
        const double span=(.116+.151*rnd.get())*(lawn?.82:1.);
        const double dx=std::cos(a)*span,dy=std::sin(a)*span;
        Hit l,r;
        if(!atlas.sample(x-dx,y-dy,l) || !atlas.sample(x+dx,y+dy,r))continue;
        const double z=.5*(l.z+r.z);
        if(std::abs(z-bed.z)>.013 || std::abs(l.z-r.z)>2.1*span)continue;
        const bool tall=reed && bed.z>.90;
        const double height=(.68+.42*patch+.38*rnd.get())*(tall?.295:lawn?.083:bed.shade?.163:.142);
        const double tone=(bed.shade?.43:.60)+.18*patch+.10*rnd.get();
        const int blades=tile.tier==3?(quality==0?2:3+int(rnd.get()*3.)):0;
        emit(Clump{{x,y,z-.014},{dx,dy,.5*(r.z-l.z)},height,tone,a-3.14159265,
                    .17+.44*rnd.get()+.23*std::sin(.47*x-.183*y),blades,tall});
    }
}
} // namespace shsim::meadow
