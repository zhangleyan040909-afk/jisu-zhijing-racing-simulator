// Sample actual indexed PTFE triangles and steelwork in world coordinates.
// FSurface stores centimetres. Convert back to metres for track projections.
struct LotusFacet {
    FVector a,b,c,lo,hi;
    LotusFacet(FVector x,FVector y,FVector z):a(x),b(y),c(z),
        lo(std::min({x.X,y.X,z.X}),std::min({x.Y,y.Y,z.Y}),std::min({x.Z,y.Z,z.Z})),
        hi(std::max({x.X,y.X,z.X}),std::max({x.Y,y.Y,z.Y}),std::max({x.Z,y.Z,z.Z})) {}
    bool crosses(FVector p,FVector q) const {
        auto dot=[](FVector x,FVector y){return x.X*y.X+x.Y*y.Y+x.Z*y.Z;};
        const auto cp=FVector::CrossProduct(q-p,c-a);
        const double d=dot(b-a,cp);
        if(std::abs(d)<1.e-9)return false;
        const double u=dot(p-a,cp)/d;
        if(u<0. || u>1.)return false;
        const auto np=FVector::CrossProduct(p-a,b-a);
        const double v=dot(q-p,np)/d;
        if(v<0. || u+v>1.)return false;
        const double t=dot(c-a,np)/d;
        return t>=0. && t<=1.;
    }
    bool intersects(const LotusFacet& other) const {
        if(lo.X>other.hi.X || lo.Y>other.hi.Y || lo.Z>other.hi.Z ||
           hi.X<other.lo.X || hi.Y<other.lo.Y || hi.Z<other.lo.Z)return false;
        return crosses(other.a,other.b) || crosses(other.b,other.c) || crosses(other.c,other.a)
            || other.crosses(a,b) || other.crosses(b,c) || other.crosses(c,a);
    }
};
// The test adapter records manual indices separately from Quad(). Both
// facings of the shell precede all steel, collar and rim quads in Build().
std::vector<LotusFacet> LotusTriangles(const FSurface& assembly) {
    std::vector<LotusFacet> result;
    const auto& v=assembly.Positions;
    const auto& t=assembly.Indices;
    for(size_t i=0;i<t.size();i+=3)
        result.emplace_back(v.at(t[i]),v.at(t[i+1]),v.at(t[i+2]));
    const int start=v.Num()-assembly.emittedQuads*4;
    for(int j=start;j<v.Num();j+=4) {
        result.emplace_back(v[j],v[j+1],v[j+2]);
        result.emplace_back(v[j],v[j+2],v[j+3]);
    }
    return result;
}
void CheckLotusBanks(const shsim::Circuit& circuit) {
    int levels=0,towers=0,treads=0,probes=0,people=0;
    double setback=1.e9;
    for(double side:{-1.,1.})for(int i=0;i<ShanghaiLotus::Count;++i) {
        const auto p=circuit.at(ShanghaiLotus::Station(i,side));
        const ShanghaiLotus::Section layout(p,side,true);
        const auto roof=layout.Roof(i);
        const int seed=side>0.?901+11*i:700+7*i;
        FSurface bank;
        int count=0,nearby=0,steps=0,rows=0;
        auto audience=[&](FVector seat,FVector along,FVector facing,int n,int,bool nearRow){
            require((facing+layout.Away).Size()<1.e-7,"spectators must face the track");
            for(int j=0;j<n;++j) {
                const auto u=seat+along*((j-(n-1)*.5)*.601)-roof.Base;
                const double x=u.X*along.X+u.Y*along.Y;
                require(std::abs(x)>1.29 && std::abs(x)<layout.Half-.34,"aisle or stand edge blocked");
                require(std::hypot(u.X,u.Y)>1.46,"spectator clips mast");
            }
            count+=n;
            if(nearRow)nearby+=n;
        };
        ShanghaiLotus::Terrace(layout,i,seed,bank,bank,bank,bank,bank,bank,audience);
        require(nearby==56 && count>=228 && count<=244,"guest count per module");
        people+=count;
        for(int j=0;j<bank.Positions.Num();j+=4) {
            const auto* v=bank.Positions.data()+j;
            const auto a=FVector::CrossProduct(v[1]-v[0],v[2]-v[0]);
            const auto b=FVector::CrossProduct(v[2]-v[0],v[3]-v[0]);
            require(a.X*b.X+a.Y*b.Y+a.Z*b.Z>0.,"folded sub-stand face");
            const double width=(v[1]-v[0]).Size()*.01,run=(v[3]-v[0]).Size()*.01;
            if(std::abs(v[0].Z-v[2].Z)<1.e-6 && bank.Normals[j].Z>.99) {
                if(std::abs(width-2.*layout.Half)<1.e-6 && run>.54) {
                    const double h=v[0].Z*.01-layout.Anchor.Z;
                    require(std::abs(h-(2.55+rows*.45+(rows>=10?.59:0.)))<1.e-6,"terrace height");
                    ++rows;
                }
                if(std::abs(width-1.242)<1.e-6 && std::abs(run-.29)<1.e-6)++steps;
            }
            for(int k=0;k<=4;++k) {
                const auto q=(k<4?v[k]:(v[0]+v[1]+v[2]+v[3])*.25)*.01;
                const double d=std::abs(circuit.project(q.X,q.Y).offset);
                setback=std::min(setback,d);
                require(d>19.,"sub-stand violates T14 or T15 setback");
                ++probes;
            }
        }
        require(rows==21 && steps==(i<12 ? 72 : 0),"sub-stand tiers or rear flights");
        if(steps) {
            ++towers;
            const auto entry=layout.Anchor+layout.Away*(layout.Tread*7.5)+FVector::UpVector*13.17;
            for(double x:{-.37,0.,.37}) {
                const auto mid=entry+layout.Along*x;
                require(!IntersectsTribune(bank,mid+layout.Away*1.1,mid-layout.Away*.39),
                        "rear rail crosses upper access stair");
            }
        }
        levels+=rows;
        treads+=steps;
    }
    require(towers==24 && levels==546 && treads==1728,"two 21-row banks and 24 stairs");
    std::printf("Lotus banks %d row segments, %d staircases, %d rear steps, %d guest slots, %d samples, min offset %.2f m\n",
                levels,towers,treads,people,probes,setback);
}
void CheckLotus(const shsim::Circuit& circuit) {
    CheckLotusBanks(circuit);
    auto dot=[](FVector x,FVector y) {return x.X*y.X+x.Y*y.Y+x.Z*y.Z;};
    int checks=0,overlaps=0,pairs=0,covers=0;
    double lowest=1.e9,smallestGap=1.e9;
    auto clear=[&](FVector p) {
        const auto probe=circuit.project(p.X,p.Y);
        if(std::abs(probe.offset)<19.) {
            const double h=p.Z-shsim::surfaceAt(probe.s,probe.offset).z;
            lowest=std::min(lowest,h);
            require(h>13.,"low overhang at back straight or T15 return");
        }
        ++checks;
    };
    // Test the edge and cable vertices of each assembly against the other
    // assembly's indexed top skin. Both solids must stay on the right side.
    auto overlap=[&](const FSurface& incoming,const FSurface& target,bool higher) {
        auto cross=[](FVector a,FVector b){return a.X*b.Y-a.Y*b.X;};
        const auto& t=target.Indices;
        const auto& v=target.Positions;
        int count=0;
        for(const auto& p:incoming.Positions) {
            for(size_t i=0;i<t.size();i+=3) {
                const auto a=v[t[i]],b=v[t[i+1]],c=v[t[i+2]];
                if(p.X<std::min({a.X,b.X,c.X}) || p.X>std::max({a.X,b.X,c.X}) ||
                   p.Y<std::min({a.Y,b.Y,c.Y}) || p.Y>std::max({a.Y,b.Y,c.Y}))continue;
                const double det=cross(b-a,c-a);
                const double u=cross(p-a,c-a)/det,w=cross(b-a,p-a)/det;
                if(u<0. || w<0. || u+w>1.)continue;
                const double height=a.Z+u*(b.Z-a.Z)+w*(c.Z-a.Z);
                const double gap=(p.Z-height)*(higher ? .01 : -.01);
                smallestGap=std::min(smallestGap,gap);
                ++count;
                break;
            }
        }
        require(count>25,"gap between adjacent leaves");
        overlaps+=count;
    };
    for(double side:{-1.,1.}) {
        FSurface prev,prevSkin;
        std::vector<LotusFacet> previous;
        double previousHeight=0.;
        for(int index=0;index<ShanghaiLotus::Count;++index) {
            const auto p=circuit.at(ShanghaiLotus::Station(index,side));
            const ShanghaiLotus::Section layout(p,side,true);
            const auto roof=layout.Roof(index);
            FSurface assembly,skin,steel,risers,treads;
            ShanghaiLotus::Flight(risers,treads,risers,layout.Anchor,layout.Along,
                                  layout.Away,layout.Tread,true);
            require(treads.emittedQuads==49,"missing central or split stairs");
            for(int i=0;i<treads.Positions.Num();i+=4) {
                const auto& q=treads.Positions;
                const double x=dot(q[i]*.01-roof.Base,roof.Along);
                const double y=dot(q[i]*.01-roof.Base,roof.Away);
                const double width=(q[i+1]-q[i]).Size()*.01;
                const double depth=(q[i+3]-q[i]).Size()*.01;
                const double dx=std::clamp(0.,x,x+width),dy=std::clamp(0.,y,y+depth);
                require(std::hypot(dx,dy)>.54 && width>.74 && depth>.23,"stair clips steel post");
            }
            roof.Membrane(skin,true);
            roof.Build(steel,assembly,assembly,assembly);
            require(steel.Positions.Num()>0,"missing lotus post");
            const auto shaft=steel.Positions[0]*.01-roof.Base;
            require(std::abs(std::hypot(shaft.X,shaft.Y)-.5)<1.e-6,"1 metre mast");
            if(index>0) {
                const double dh=roof.Height()-previousHeight;
                require(std::abs(dh-(index%2 ? 2.5 : -2.5))<1.e-6,"alternating roof heights");
            }
            double x0=1.e9,y0=1.e9,x1=-1.e9,y1=-1.e9,area=0.;
            for(auto point:skin.Positions) {
                const auto local=point*.01-roof.Base;
                const double x=dot(local,roof.Along),y=dot(local,roof.Away);
                x0=std::min(x0,x);x1=std::max(x1,x);
                y0=std::min(y0,y);y1=std::max(y1,y);
            }
            require(std::abs(x1-x0-27.6)<1.e-6 && std::abs(y1-y0-31.6)<1.e-6,"ellipse dimensions");
            const auto& v=skin.Positions;
            const auto& t=skin.Indices;
            for(size_t i=0;i<t.size();i+=3) {
                const FVector a=v.at(t[i]),b=v.at(t[i+1]),c=v.at(t[i+2]);
                const auto n=FVector::CrossProduct(c-a,b-a);
                require(n.Z>1.e-3 && dot(n.GetSafeNormal(),skin.Normals[t[i]])>.9,"membrane normals");
                area+=n.Size()*.00005;
                clear((a+b+c)/300.);
            }
            require(area>690. && area<780.,"canopy surface area");
            for(auto n:assembly.Normals)require(std::abs(n.Size()-1.)<1.e-5,"non-unit normal");
            assembly.Positions.insert(assembly.Positions.end(),steel.Positions.begin(),steel.Positions.end());
            assembly.emittedQuads+=steel.emittedQuads;
            auto current=LotusTriangles(assembly);
            for(auto point:assembly.Positions)clear(point*.01);
            if(index>0) {
                overlap(assembly,prevSkin,index%2!=0);
                overlap(prev,skin,index%2==0);
                // Long stays may cross a neighbouring tie even when all
                // endpoints clear both membranes. Test actual triangles.
                for(const auto& a:current)for(const auto& b:previous)
                    require(!a.intersects(b),"neighbouring canopy steel or membrane clash");
                ++pairs;
            }
            previous=std::move(current);
            previousHeight=roof.Height();
            prev=std::move(assembly);
            prevSkin=std::move(skin);
            ++covers;
        }
    }
    std::printf("Lotus %d covers, %d samples, %.2f m overhang clearance, %d joins, %d overlaps, %.3f m minimum gap\n",
                covers,checks,lowest,pairs,overlaps,smallestGap);
    require(smallestGap>.16 && pairs==24 && covers==26,"adjacent roofs intersect");
}
