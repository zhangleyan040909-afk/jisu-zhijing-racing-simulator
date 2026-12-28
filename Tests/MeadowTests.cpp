#include "../Source/Shanghai/Sim/Meadow.h"
#include "../Source/Shanghai/Sim/VenuePlan.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <set>
#include <utility>

using namespace shsim::meadow;
static void require(bool ok,const char* message){
    if(!ok){std::fprintf(stderr,"Meadow failure: %s\n",message);std::exit(1);}
}
static void geometry(){
    Atlas map;
    auto patch=[&](double x,double y,double size,double z,Kind kind,double rise=0.){
        const Point a{x,y,z},b{x+size,y,z+rise},c{x+size,y+size,z+rise},d{x,y+size,z};
        map.add(a,b,c,kind);map.add(a,c,d,kind);
    };
    patch(-3800.,-3800.,7600.,-7.6,Kind::Field);
    require(map.faces.empty(),"fallback plane retained");
    patch(-60.,-60.,12.,0.,Kind::Cover);
    map.shelter(-55.,-54.,5.);
    require(!map.mayGrow(-5,-5,Tile::size),"concrete receives grass candidates");
    patch(-50.,-50.,1.5,1.,Kind::Field);
    require(map.mayGrow(-5,-5,Tile::size),"partial occupied cell discarded");
    Hit fragment;
    require(map.sample(-49.4,-49.1,fragment) && fragment.shade,"shelter mask lost on new grass");
    patch(0.,0.,24.,0.,Kind::Field);
    patch(1.,1.,12.,1.,Kind::Bank,3.);
    patch(2.,2.,1.,1.7,Kind::Cover);
    patch(4.,4.,1.,.1,Kind::Water);
    patch(18.,18.,1.,2.,Kind::Garden,8.);
    map.shelter(9.,10.,1.);
    Hit h;
    require(map.sample(10.,10.,h) && h.shade && std::abs(h.z-3.25)<1.e-6,"wrong bank height");
    require(!map.sample(2.5,2.5,h) && !map.sample(4.5,4.5,h),"paving or water");
    require(!map.sample(18.1,18.,h) && !map.sample(-22.,-50.,h),"steep skirt or absent bed");
    auto clear=[](double,double){return 4.;};
    for(int level:{0,1,2}){
        std::vector<double> seeds;
        int stems=0;
        auto inspect=[&](const Clump& c){
            const auto& v=c.base;const auto& d=c.edge;
            require(map.sample(v.x,v.y,h) && h.z>=v.z,"root not planted");
            for(double side:{-1.,1.}){
                require(map.sample(v.x+d.x*side,v.y+d.y*side,h),"clump crosses exclusion");
                require(std::abs(v.z+side*d.z+.014-h.z)<.0001,"end of root floats");
            }
            stems+=c.blades;
            seeds.push_back(v.x);
        };
        grow(map,{0,0,3},level,clear,inspect);
        const auto n=seeds.size();
        require(stems>100 && n>65,"missing close vegetation at quality level");
        grow(map,{0,0,3},level,clear,inspect);
        require(seeds.size()==2*n && std::equal(seeds.begin(),seeds.begin()+n,seeds.begin()+n),
                "grass moved after returning");
        std::printf("quality %d: %zu clumps %d blades\n",level,n,stems/2);
    }
    patch(-12.,-12.,12.,0.,Kind::Margin);
    int inFringe=0;
    grow(map,{-1,-1,3},2,[](double,double){return 1.;},[&](auto){++inFringe;});
    require(inFringe==0,"duplicate close racing verge");
}
static void camera(){
    require(Pool::ahead(8.38-7.05,.02)==6. && Pool::ahead(99.,.4)==158.,"camera height limits");
    Pool fast;
    for(int i=0;i<240;++i){
        fast.plan(1.5*i+6.,.3,2,1.,0.);
        fast.advance([](int,Tile){});
        if(i<12)continue;
        bool near=false;
        for(auto t:fast.live)if(t.x==fast.cx && t.y==fast.cy && t.tier==3)near=true;
        require(near,"missing 90 m/s foreground");
    }
    Pool pool;
    int jobs=0;
    auto cameraAt=[&](int level,double x,double y,int frames){
        for(int j=0;j<frames;++j){
            pool.plan(x,y,level);
            require(pool.count<=Pool::capacity,"too many tiles queued");
            int tick=0;
            pool.advance([&](int slot,Tile){
                require(slot>=0 && slot<Pool::capacity,"slot out of pool");
                ++jobs;++tick;
            });
            require(tick<=3,"unbounded uploads");
        }
    };
    for(int level:{0,1,2,0,2,1,0}){
        for(int i=0;i<45;++i)cameraAt(level,-169.+i*3.,80.-i,1);
        cameraAt(level,553.,-10.,34);
        std::set<std::pair<int,int>> cells;
        for(auto t:pool.live)if(t.tier)
            require(cells.emplace(t.x,t.y).second,"duplicated tile");
        require(cells.size()==(level==2?69u:level==1?45u:21u),"missing camera coverage");
        const int before=jobs;
        cameraAt(level,553.,-10.,40);
        require(jobs==before,"stationary camera rebuilds");
        cameraAt(level,551.8,-10.,4);
        require(jobs==before,"oscillating over a tile edge");
    }
}
static void anting(){
    Atlas map;
    shsim::VenuePlan plan;
    std::ifstream f("Content/Survey/Anting.sic",std::ios::binary);
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});
    auto collect=[&](int id,const shsim::VenuePlan::Corner* face){
        auto v=[&](int i){return Point{face[i].x,face[i].y,face[i].z};};
        map.add(v(0),v(1),v(2),id==0?Kind::Garden:id==7?Kind::Water:Kind::Cover);
    };
    require(plan.read(bytes.data(),bytes.size(),collect),"Anting export");
    int accepted=0;
    for(const auto& face:map.faces)if(face.kind==Kind::Garden){
        Hit h;
        if(map.sample(face.x,face.y,h)){
            const int u=int(std::floor(face.x/Tile::size)),v=int(std::floor(face.y/Tile::size));
            require(map.mayGrow(u,v,Tile::size),"valid Anting grass skipped by early out");
            ++accepted;
        }
    }
    require(accepted>200,"site lawns missing");
    std::printf("PASS Anting: %d grass corner hits, %zu projected surfaces\n",accepted,map.faces.size());
}
int main(){geometry();camera();anting();}
