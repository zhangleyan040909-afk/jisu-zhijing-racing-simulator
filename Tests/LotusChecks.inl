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
void CheckLotus(const shsim::Circuit& circuit) {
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
            require(treads.emittedQuads==63,"missing central or split stairs");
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
