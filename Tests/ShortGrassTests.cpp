#include "ShortGrass.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <utility>

int main(){
    using namespace shsim::meadow;
    Atlas site;
    auto bed=[&](double x,double range,Kind k){
        const Point a{x,0.,0.},b{x+range,0.,0.},c{x+range,12.,.36},d{x,12.,.36};
        site.add(a,b,c,k);site.add(a,c,d,k);
    };
    bed(0.,12.,Kind::Field);
    bed(2.,1.,Kind::Cover);
    bed(7.,2.,Kind::Water);
    for(int q=0;q<3;++q){
        std::set<std::pair<double,double>> close;
        int next=0;
        for(int tier=3;tier>0;--tier)understorey(site,{0,0,tier,q},q,[&](const Clump& c){
            for(int sign:{-1,0,1}){
                Hit p;
                const double x=c.base.x+c.edge.x*sign,y=c.base.y+c.edge.y*sign;
                assert(site.sample(x,y,p));
                assert(std::abs(c.base.z+sign*c.edge.z+.011-p.z)<.0001);
            }
            assert(c.height>.025 && c.height<.18);
            const auto pair=std::make_pair(c.base.x,c.base.y);
            if(tier==3)assert(close.insert(pair).second);
            else {assert(tier==2 && close.count(pair));++next;}
        });
        assert(close.size()>560 && close.size()<4400 && next*3<int(close.size()));
        std::printf("PASS short grass quality %d close %zu field edge %d\n",q,close.size(),next);
    }
}
