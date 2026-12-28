#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace shsim {
// A shared, sparse field for the six cars. A tile covers 8 m; centres
// are 12.5 cm apart. Keep a pair of independently decaying channels:
// flattened leaves spring back, exposed soil lasts through another lap.
// These response rates are estimates, not soil tests from the circuit.
class Sward {
public:
    static constexpr int Size=64, Density=8, Limit=256;
    struct Sample { double lay=0., scour=0.; };
private:
    struct Cell {float stamp=0.f;std::uint16_t lay=0,scour=0;};
    struct Tile { int x,y; double latest;
        std::vector<Cell> data;
        Tile(int u,int v,double t):x(u),y(v),latest(t),data(Size*Size){}
    };
    std::vector<Tile> tiles;
    static int row(int i){return i>=0?i/Size:(i+1)/Size-1;}
    static Sample age(const Cell& c,double now) {
        const double t=(std::max)(0.,now-c.stamp);
        return {c.lay/(65535.*(1.+t*.27)*(1.+t*.27)),c.scour/(65535.*(1.+t/285.))};
    }
    Tile& write(int x,int y,double now){
        for(auto it=tiles.rbegin();it!=tiles.rend();++it)
            if(it->x==x && it->y==y){it->latest=now;return *it;}
        if(tiles.size()<Limit)return tiles.emplace_back(x,y,now);
        auto& t=*std::min_element(tiles.begin(),tiles.end(),[](const Tile& a,const Tile& b){return a.latest<b.latest;});
        t.x=x;t.y=y;t.latest=now;
        std::fill(t.data.begin(),t.data.end(),Cell{});
        return t;
    }
    static double unit(double v){return std::clamp(v,0.,1.);}
public:
    void reset(){tiles.clear();}
    size_t count()const{return tiles.size();}
    Sample read(double x,double y,double now)const{
        const int i=int(std::floor(x*Density)),j=int(std::floor(y*Density));
        const int a=row(i),b=row(j);
        for(auto it=tiles.rbegin();it!=tiles.rend();++it)
            if(it->x==a && it->y==b)return age(it->data[(j-b*Size)*Size+i-a*Size],now);
        return {};
    }
    // Rolling work normalised by the length travelled, so a stationary
    // parked car cannot excavate a trench and 240 Hz integration is stable.
    void press(double x,double y,double now,double travel,double cover,double load,
               double wet,double slip,double half){
        if(travel<=0. || cover<=0. || load<=1.)return;
        const double work=std::min(.5,travel)*unit(cover)*std::min(1.75,load/3100.);
        const double radius=std::clamp(half+.059,.17,.29);
        const int i=int(std::floor(x*Density)),j=int(std::floor(y*Density));
        Tile* t=nullptr;
        for(int v=j-2;v<=j+2;++v)for(int u=i-2;u<=i+2;++u){
            const double dx=(u+.5)/Density-x,dy=(v+.5)/Density-y;
            const double fall=1.-(dx*dx+dy*dy)/(radius*radius);
            if(fall<=0.)continue;
            const int a=row(u),b=row(v);
            if(!t || a!=t->x || b!=t->y)t=&write(a,b,now);
            auto& c=t->data[(v-b*Size)*Size+u-a*Size];
            const auto state=age(c,now);
            const double squash=work*fall;
            const double tear=(.14+1.83*unit(slip))*(.53+1.24*unit(wet));
            c.lay=std::uint16_t(65535.*(1.-(1.-state.lay)*std::exp(-squash*6.5))+.5);
            c.scour=std::uint16_t(65535.*(1.-(1.-state.scour)*std::exp(-squash*tear))+.5);
            c.stamp=float(now);
        }
    }
    // The renderer fetches only visible, occupied tiles. No raster or
    // texture updates are necessary on a clean lap.
    bool nearby(int a,int b,int n)const{
        for(const auto& t:tiles)if(t.x>=a && t.x<a+n && t.y>=b && t.y<b+n)return true;
        return false;
    }
    void raster(int a,int b,int n,double now,std::uint8_t* dest)const{
        const int pitch=n*Size;
        std::fill_n(dest,pitch*pitch,0);
        for(const auto& t:tiles){
            const int x=(t.x-a)*Size,y=(t.y-b)*Size;
            if(x<0 || x>=pitch || y<0 || y>=pitch)continue;
            for(int v=0;v<Size;++v)for(int u=0;u<Size;++u){
                const Cell& c=t.data[v*Size+u];
                if(!c.lay && !c.scour)continue;
                const auto s=age(c,now);
                dest[(v+y)*pitch+x+u]=std::uint8_t(.5+255.*unit(.71*s.lay+.79*s.scour));
            }
        }
    }
};
}
