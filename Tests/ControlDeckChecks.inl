// Test the same room and span builders as the race, independent of the
// renderer. Check geometry before the global counters include its cost.
void CheckControlDeck(const shsim::Circuit& circuit)
{
    const int before=quads;
    const auto p=circuit.at(-221.+13.*ShanghaiPitShell::StudioBay);
    const FVector x(std::cos(p.yaw),std::sin(p.yaw),0.);
    FSurface furniture,stands;
    auto& f=furniture;
    auto& g=stands;
    ShanghaiPitStudios::Pair(p,f,f,f,f,f,f,f,nullptr);
    for(int bay=ShanghaiStandSpan::First;bay<=ShanghaiStandSpan::Last;++bay)
        ShanghaiStandSpan::Build(circuit,bay,g,g,g,g,g,g);
    int high=0,low=0;
    for(auto* layer:{&f,&g})for(int i=0;i<layer->Positions.Num();i+=4) {
        const auto* v=layer->Positions.data()+i;
        const auto a=FVector::CrossProduct(v[1]-v[0],v[2]-v[0]);
        const auto b=FVector::CrossProduct(v[2]-v[0],v[3]-v[0]);
        const auto n=layer->Normals[i];
        auto dot=[](FVector u,FVector w){return u.X*w.X+u.Y*w.Y+u.Z*w.Z;};
        require(dot(a,n)*dot(b,n)>0. && dot(a,b)>0.,"folded workshop or roof triangle");
        for(int k=0;k<5;++k) {
            const FVector q=k<4?v[k]*.01:(v[0]+v[1]+v[2]+v[3])*.0025;
            const auto pos=circuit.project(q.X,q.Y);
            const double h=q.Z-shsim::surfaceAt(pos.s,pos.offset).z;
            if(layer==&f) {
                require(pos.offset>=19.03 && pos.offset<=31.64 && h>.125 && h<3.97,"workshop equipment bounds");
                const double u=dot(q-At(p,0.,0.),x);
                require(h<.15 || h>3.21 || std::abs(std::abs(u)-3.)>=1.23 ||
                        pos.offset>30.5,"equipment blocks garage centre");
            } else {
                require(pos.offset< -13.7,"grandstand crosses track barrier");
                if(h>23.) {
                    ++high;
                    require(h<26.9,"tie protrudes above soffit");
                } else {
                    ++low;
                    require(pos.offset< -14.6 && pos.offset> -15.28 && h<2.7,"front rail clips a seat or apron");
                }
            }
        }
    }
    require(low>0 && high>0 && g.emittedQuads<2650 && f.emittedQuads<3150,"studio or truss budget");
    for(double side:{-1.,1.}) {
        const auto pt=[&](double u,double d,double z){return At(p,d,z)+x*(side*3.+u);};
        for(double u:{-1.18,0.,1.18})for(double h:{.27,1.08,1.95,2.78})
            require(!IntersectsTribune(f,pt(u,19.04,h),pt(u,30.49,h)),"blocked vehicle route");
        require(IntersectsTribune(f,pt(.58,30.48,2.13),pt(.58,31.61,2.13)),"missing telemetry display");
        require(IntersectsTribune(f,pt(0.,23.56,3.15),pt(0.,23.56,3.71)),"missing overhead rail");
        const auto lens=pt(0.,20.,1.83);
        std::printf("Garage %d optical centre (%.3f, %.3f, %.3f) m\n",side<0.?29:30,lens.X,lens.Y,lens.Z);
    }
    std::printf("Control zone: %d studio and %d truss / front-edge quads; %d overhead and %d rail samples\n",
                f.emittedQuads,g.emittedQuads,high,low);
    // Frame centres of all three stored wheels should be covered in front
    // of the rack. The two additional probes hit the aero dish off axis.
    for(int k=0;k<3;++k)for(double u:{0.,-.146,.146})
    {
        auto probe=[&](double d){return At(p,d,.645+.728*k)+x*(-4.851+u);};
        require(IntersectsTribune(f,probe(22.15),probe(22.31)),"spare wheel is hollow");
    }
    FSurface outer,banks;
    for(int bay=0;bay<31;++bay)
        if(bay<ShanghaiStandSpan::First || bay>ShanghaiStandSpan::Last)
            ShanghaiStandSpan::Outer(circuit,bay,outer,outer,outer,outer,outer);
    int count=0;
    auto wall=[&](double s,double side,bool lotus){
        const ShanghaiLotus::Section layout(circuit.at(s),side,lotus);
        const auto toe=layout.Anchor-layout.Away*(lotus?layout.Tread*.5+.027:layout.Tread*.53);
        ShanghaiStandSpan::Bank(toe,layout.Along,layout.Away,layout.Half,count++,banks,banks,banks,banks);
    };
    for(int i=0;i<ShanghaiLotus::Count;++i)for(double side:{-1.,1.})
        wall(ShanghaiLotus::Station(i,side),side,true);
    for(double s:{477.,501.,525.,1404.,1428.,1452.,1476.,1500.,1524.,3021.,3045.,3069.})
        wall(s,s>3000.?1.:-1.,false);
    for(auto* layer:{&outer,&banks})for(int i=0;i<layer->Positions.Num();i+=4) {
        const auto* v=layer->Positions.data()+i;
        const auto a=FVector::CrossProduct(v[1]-v[0],v[2]-v[0]);
        const auto b=FVector::CrossProduct(v[2]-v[0],v[3]-v[0]);
        require(a.X*b.X+a.Y*b.Y+a.Z*b.Z>0.,"folded peripheral detail");
        for(int k=0;k<=4;++k) {
            const auto q=k<4?v[k]*.01:(v[0]+v[1]+v[2]+v[3])*.0025;
            const auto pos=circuit.project(q.X,q.Y);
            const auto h=q.Z-shsim::surfaceAt(pos.s,pos.offset).z;
            if(layer==&banks)require(std::abs(pos.offset)>19.6,"bank fascia clearance");
            else require(pos.offset< -13.6 || (pos.offset>19. && h>4.),"outer facade clearance");
        }
    }
    require(count==38 && banks.emittedQuads>0 && outer.emittedQuads>0 &&
            banks.emittedQuads+outer.emittedQuads<2000,"peripheral detail coverage or budget");
    std::printf("Outer straight %d quads, %d bank frontages %d quads\n",
                outer.emittedQuads,count,banks.emittedQuads);
    quads=before;
}
