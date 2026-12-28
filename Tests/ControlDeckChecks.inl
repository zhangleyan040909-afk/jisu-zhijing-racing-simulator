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
    // Verify work stations per door, separately from the empty shell.
    // Door 32 shares the same structural bay as 31 but remains shuttered.
    int equipment=0,crew=0,people=0,faces=0;
    for(int index:{14,15}) {
        const auto axis=circuit.at(-221.+13.*index);
        const FVector along(std::cos(axis.yaw),std::sin(axis.yaw),0.);
        FSurface shop,skin;
        ShanghaiPitStudios::Team(axis,index,shop,shop,shop,shop,shop,shop,shop,skin,nullptr);
        equipment+=shop.emittedQuads;
        for(auto* batch:{&shop,&skin})for(int j=0;j<batch->Positions.Num();j+=4){
            const auto* q=batch->Positions.data()+j;
            const auto a=FVector::CrossProduct(q[1]-q[0],q[2]-q[0]);
            const auto b=FVector::CrossProduct(q[2]-q[0],q[3]-q[0]);
            require(a.X*b.X+a.Y*b.Y+a.Z*b.Z>1.e-12,"folded workshop equipment");
            for(int k=0;k<4;++k){
                const auto v=q[k]*.01;
                const auto lane=circuit.project(v.X,v.Y);
                const double h=v.Z-shsim::surfaceAt(lane.s,lane.offset).z;
                require(lane.offset>19.03 && lane.offset<=31.64 && h>.125 && h<4.93,
                        "equipment crosses apron or balcony");
                const auto delta=v-At(axis,0.,0.);
                const double t=delta.X*along.X+delta.Y*along.Y;
                require(index!=15 || t<0.,"equipment crosses shutter 32");
                require(h<.15 || h>3.21 || std::abs(std::abs(t)-3.)>=1.23 ||
                        lane.offset>30.5,"equipment blocks garage centre");
            }
        }
        for(double side:{-1.,1.}) {
            if(index==15 && side>0.)continue;
            auto pt=[&](double u,double d,double z){return At(axis,d,z)+along*(side*3.+u);};
            for(double u:{-1.18,0.,1.18})for(double h:{.27,1.08,1.95,2.78})
                require(!IntersectsTribune(shop,pt(u,19.04,h),pt(u,30.49,h)),"crew in vehicle route");
            const double eyeLevel=index==15?1.637:side>0.?1.69:1.753;
            require(IntersectsTribune(skin,pt(side*1.814,19.78,eyeLevel),pt(side*1.814,21.,eyeLevel)),
                    "missing or misplaced mechanic");
            // Measure each assembled person using the same anchors as
            // Team(). This includes handheld props, but no wall fixtures.
            FSurface uniform,head;
            const int role=index==15?2:side<0.?0:1;
            ShanghaiPitStudios::FWorkshop station{axis,uniform,uniform,uniform,uniform,uniform,
                uniform,side,along,FVector(-along.Y,along.X,0.),FVector::UpVector};
            station.Engineer(role,head);
            const int detail=uniform.emittedQuads+head.emittedQuads;
            std::printf("Engineer %d: %d panels, %d in complexion batch\n",role,detail,head.emittedQuads);
            require(head.emittedQuads==222 && detail>=900 && detail<=1110,"engineer detail budget");
            for(auto* m:{&uniform,&head})for(auto n:m->Normals)
                require(std::abs(n.Size()-1.)<1.e-6,"invalid station vertex normal");
            // The crew heads use smooth gradients rather than one normal
            // per face. Test the installed data as well as the offline bake.
            require((head.Normals[0]-head.Normals[3]).Size()>.1,"head normals lost");
            people+=detail;
            faces+=head.emittedQuads;
            equipment-=uniform.emittedQuads;
            ++crew;
            if(index==15){
                require(IntersectsTribune(shop,pt(1.72,20.,1.333),pt(1.72,20.68,1.333)),
                    "missing wing cradle");
                require(IntersectsTribune(shop,pt(.58,30.48,2.13),pt(.58,31.61,2.13)),
                    "third bay missing rear telemetry");
            }
        }
        require(skin.emittedQuads==222*(index==15?1:2),"missing installed head model");
    }
    // Retain the v35 equipment ceiling for the complete room contents,
    // with a separate charge for the new uniform and posed limbs.
    require(crew==3 && equipment>1100 && equipment<1500 && equipment+faces<2570,"equipment budget");
    require(people+equipment<4540,"total workshop and personnel budget");
    std::printf("Service row 29-31: %d mechanics, %d personnel, %d equipment quads\n",crew,people,equipment);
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
