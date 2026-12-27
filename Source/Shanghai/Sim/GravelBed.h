#pragma once
#include "Contact.h"
#include <map>
#include <cstdint>

namespace shsim {

// A 3 m tile has 12 x 51 samples. Only traversed runoff is allocated.
// The 0.25 x 0.10 m lattice resolves the tread width; wheel position is
// continuous on both axes. Stored relief is relative to the raked surface.
class GravelBed {
public:
    struct Sample {
        double packing=0., depth=0., ridge=0.; // depth and ridge in metres
        double displacement()const{return ridge-depth;}
    };
    static constexpr int rows=12, cols=51;
    static constexpr double maxDepth=.018, maxRidge=.016;
private:
    struct Cell {float packing=0.f,depth=0.f,ridge=0.f;};
    struct Tile {
        std::array<Cell,rows*cols> cells{};
        std::uint32_t revision=0;
    };
    std::map<int,Tile> tiles;
    static int key(int row,int side){return (row/rows+1)*side;}
    static double unit(double v){return std::clamp(v,0.,1.);}
    static bool valid(int row,int side) {
        return row>=0 && hasRunoff(.25*row,side);
    }
    static double edge(double s,double d){
        // No visible step where gravel meets the apron or track boundary.
        const int side=d<0.?-1:1;
        if(d*side<=14. || d*side>=19.)return 0.;
        for(const auto& zone:profile::runoffs)
            if(side==zone.side && s>=zone.start && s<zone.end)
                return unit((d*side-14.)*5.)*unit((19.-d*side)*5.)
                      *unit((s-zone.start)*2.)*unit((zone.end-s)*2.);
        return 0.;
    }
public:
    void reset(){tiles.clear();}
    std::size_t activeTiles()const{return tiles.size();}
    std::uint32_t revision(int station,int side)const{
        const auto i=tiles.find(key(4*station,side));
        return i==tiles.end()?0:i->second.revision;
    }
    Sample sample(double s,double d) const {
        Sample out;
        const double lateral=std::abs(d);
        if(tiles.empty() || lateral<14. || lateral>19. || s<0. || s>=Circuit::Length)return out;
        const int side=d<0.?-1:1;
        if(!hasRunoff(s,side))return out;
        const double rx=s*4.,ry=(lateral-14.)*10.;
        const int x=int(rx),y=(std::min)(cols-2,int(ry));
        for(int a=0;a<2;++a){
            const auto tile=tiles.find(key(x+a,side));
            if(tile==tiles.end())continue;
            const double along=a?rx-x:1.-(rx-x);
            for(int b=0;b<2;++b){
                const double f=along*(b?ry-y:1.-(ry-y));
                const auto& p=tile->second.cells[((x+a)%rows)*cols+y+b];
                out.packing+=f*p.packing;out.depth+=f*p.depth;out.ridge+=f*p.ridge;
            }
        }
        return out;
    }
    static double rake(double s,double d){
        const double v=(std::abs(d)-14.)*.2;
        return edge(s,d)*(.008+.008*std::sin(46.*v+std::sin(.186*s+v*2.4))
                          +.005*std::cos(.47*s+v*17.));
    }
    double height(double s,double d)const{
        return rake(s,d)+edge(s,d)*sample(s,d).displacement();
    }
    void press(double s,double right,double travel,const WheelState& tyre,int index){
        if(tyre.gravelCover<=0. || tyre.load<=1. || travel<=0.)return;
        const int side=right<0.?-1:1;
        const double lateral=std::abs(right);
        if(lateral<13.7 || lateral>19.3 || s<0. || s>=Circuit::Length)return;
        const double half=coachwork::TyreProfile::fitted(index<2).halfTread;
        const double radius=half+.055;
        const double drag=unit(std::hypot(tyre.slipRatio,tyre.slipAngle*2.));
        const double pressure=std::clamp(tyre.load/(2500.*half/.1525),.02,2.8);
        const double work=tyre.gravelCover*pressure*travel*4.*(.59+.55*drag);
        const double rx=s*4.,ry=(lateral-14.)*10.;
        const int x=int(rx),y=int(std::floor(ry));
        for(int a=0;a<2;++a){
            if(!valid(x+a,side))continue;
            const double dose=work*(a?rx-x:1.-(rx-x));
            if(dose<=0.)continue;
            auto& tile=tiles[key(x+a,side)];
            auto* row=tile.cells.data()+((x+a)%rows)*cols;
            double displaced=0.;
            for(int j=(std::max)(1,y-3);j<=(std::min)(cols-2,y+3);++j){
                const double rel=.1*(j-ry)/radius;
                if(std::abs(rel)>=1.)continue;
                auto& c=row[j];
                const double press=1.-std::exp(-dose*(1.-rel*rel));
                const double cut=(maxDepth-c.depth)*press;
                const double moved=c.ridge*press;
                c.depth+=float(cut);
                c.ridge-=float(moved);
                c.packing+=float((1.-c.packing)*press);
                // A fraction compacts pore space; the remainder rolls out
                // into the two shoulders. Reworking a berm remobilises it.
                displaced+=cut*(.38+.22*drag)+moved*.78;
            }
            const double bias=.22*std::clamp(tyre.slipAngle*4.*side,-1.,1.);
            for(int shoulder:{-1,1}){
                const double at=ry+shoulder*(radius+.06)*10.;
                const int j0=int(std::floor(at));
                for(int j=j0;j<=j0+1;++j){
                    if(j<1 || j>=cols-1)continue;
                    auto& c=row[j];
                    const double swept=displaced*(.5+shoulder*bias)*(1.-std::abs(at-j));
                    c.ridge=float((std::min)(maxRidge,c.ridge+swept));
                }
            }
            if(displaced>1.e-7)++tile.revision;
        }
    }
    void apply(Contact& contact)const{
        auto& g=contact.forces;
        for(int i=0;i<4;++i){
            const double cover=g.gravelCover[i];
            if(cover<=0.)continue;
            const double s=contact.wheelS[i],d=contact.wheelOffset[i];
            const double half=coachwork::TyreProfile::fitted(i<2).halfTread;
            double packed=0.,high=0.,dz=0.;
            for(int band:{-1,0,1}){
                const double v=d+.67*half*band;
                const double weight=(band==0?.5:.25);
                const auto p=sample(s,v);
                packed+=p.packing*weight;
                high+=p.ridge*(weight/maxRidge);
                dz+=weight*(rake(s,v)+edge(s,v)*p.displacement());
            }
            // Loose material ahead of a tyre resists motion more than a
            // compacted furrow. Cap and low-speed drag both respond.
            const double delta=cover*(.16*high-.24*packed);
            g.gravelYield[i]=delta;
            g.friction[i]*=1.+cover*(.115*packed-.09*high);
            g.resistance+=.25*g.rollingLoss[i]*delta;
            g.rollingLoss[i]*=1.+delta;
            g.bump[i]+=cover*dz;
            contact.wheelZ[i]+=cover*dz;
        }
    }
};
} // namespace shsim
