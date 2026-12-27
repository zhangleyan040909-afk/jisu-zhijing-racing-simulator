// A wall cannot pass this test just because its vertices clear an opening.
// Cast through the triangles in both directions regardless of winding.
bool IntersectsTribune(const FSurface& batch,FVector from,FVector to) {
    const FVector dir=to-from;
    auto dot=[](FVector p,FVector q){return p.X*q.X+p.Y*q.Y+p.Z*q.Z;};
    for(int i=0;i<batch.Positions.Num();i+=4){
        const FVector a=batch.Positions[i]*.01;

        for(int t=1;t<=2;++t){
            const FVector u=batch.Positions[i+t]*.01-a,v=batch.Positions[i+t+1]*.01-a;
            const auto cross=FVector::CrossProduct(dir,v);
            const double det=dot(u,cross);
            if(std::abs(det)<1.e-10)continue;
            const double b=dot(from-a,cross)/det;
            if(b<0.||b>1.)continue;
            const auto n=FVector::CrossProduct(from-a,u);
            const double c=dot(dir,n)/det;
            if(c<0.||b+c>1.)continue;
            const double depth=dot(v,n)/det;
            if(depth>0. && depth<1.)return true;
        }
    }
    return false;
}
void CheckTribune(const shsim::Circuit& circuit){
    FSurface roof,portals,stairs,treads;
    AddGrandstandRoof(circuit,roof,roof,roof,roof,roof);
    AddSkyGalleries(circuit,roof,roof,roof,roof,roof);
    ShanghaiGalleries::Detail(circuit,roof,roof,roof,roof,roof,roof);
    ShanghaiTribune::Portals(circuit,portals,portals,portals,portals,portals,portals);
    ShanghaiTribune::Stairs(circuit,stairs,treads,stairs,stairs);
    int checks=0,steps=0,apertures=0,entries=0;
    for(const auto* group:{&stairs,&treads,&portals,&roof}) {
        for(int i=0;i<group->Positions.Num();i+=4){
            const auto& p=group->Positions;
            const auto u=p[i+1]-p[i],v=p[i+2]-p[i],w=p[i+3]-p[i];
            require(FVector::CrossProduct(u,v).Size()>1.e-5 && FVector::CrossProduct(v,w).Size()>1.e-5,
                    "degenerate grandstand triangle");
            if(group==&treads && p[i].Z==p[i+2].Z &&
               std::abs(u.Size()-157.2)<1.e-5 && std::abs(w.Size()-34.)<1.e-5) ++steps;
            FVector centre;
            for(int j=0;j<=4;++j){
                const auto q=j==4?centre:p[i+j]*.01;
                if(j<4)centre=centre+q*.25;
                const auto probe=circuit.project(q.X,q.Y);
                const double h=q.Z-shsim::surfaceAt(probe.s,probe.offset).z;
                if(group==&stairs || group==&treads) require(probe.offset < -49.,"rear stair setback");
                else if(group==&portals)require(probe.offset< -31. && h>15.9,"portal setback");
                else require(std::abs(probe.offset)>19. || h>23.,"gallery, canopy and road clearance");
                require((q-FVector{-169.,-5.,21.}).Size()>6.,"grandstand camera collision");
                ++checks;
            }
        }
    }
    require(steps==16*6*16,"six flights per external stair");
    FSurface wall,glass,signs;
    ShanghaiTribune::Concourse(circuit,wall,wall,wall,glass,wall,signs);
    require(signs.emittedQuads==16*4,"missing exit signs");
    for(const auto* layer:{&wall,&glass,&signs})for(const auto& cm:layer->Positions) {
        const auto p=cm*.01;
        require(circuit.project(p.X,p.Y).offset < -49.,"rear facade enters track");
    }
    for(int i=0;i<16;++i)for(int j=0;j<4;++j) {
        const auto p=circuit.at(ShanghaiTribune::StairStation(i));
        const FVector x(std::cos(p.yaw),std::sin(p.yaw),0.),z(0.,0.,1.);
        const FVector foot=At(p,-49.68,.086+(16.12-.086)*j/3.)-x*3.513;
        const FVector out(x.Y,-x.X,0.);
        require(IntersectsTribune(signs,foot+out*.3+z*2.57,foot+z*2.57),"misaligned exit sign");
        for(double side:{-1.,1.}) {
            const auto q=foot+x*(side*.42);
            require(IntersectsTribune(glass,q+out*.25+z*1.6,q+z*1.6),"missing glazed door");
            for(double depth:{.16,1.1,3.2,5.42,6.4}) {
                const auto above=q+out*depth+z*.08;
                require(IntersectsTribune(stairs,above,above-z*.172),"unsupported bridge to exit");
                require(!IntersectsTribune(wall,above+out*.065,above+z*2.08+out*.065),"blocked bridge");
            }
        }
    }
    std::printf("Checked 64 rear landings, %d facade vertices\n",
                wall.Positions.Num()+glass.Positions.Num()+signs.Positions.Num());
    // Include the concrete rakes and raised seat backs in the ray test.
    // Do this after counting only the stair, roof and portal batches.
    AddLandmarks(circuit,portals,portals,portals,portals,portals);
    for(int bay=2;bay<=28;++bay){
        const auto p=circuit.at(-221.+bay*13.);
        const FVector along{std::cos(p.yaw),std::sin(p.yaw),0.};
        if(bay%2==0){
            for(double x:{-1.37,-.73,0.,.73,1.37}){
                for(double z:{16.18,17.42,18.23})
                    require(!IntersectsTribune(portals,At(p,-31.,z)+along*x,At(p,-35.39,z)+along*x),"door obstructed");
                require(IntersectsTribune(portals,At(p,-31.,18.82)+along*x,At(p,-35.39,18.82)+along*x),"no lintel");
            }
            ++entries;
        }
        // Reference the layout independently. In particular the last well must
        // not fall inside the gallery that overlaps the final bay.
        for(int band=0;band<2;++band){
            const double d=19.9+13.*band;
            const bool clear=!IntersectsTribune(roof,At(p,-d,23.),At(p,-d,44.));
            if(!clear)continue;
            ++apertures;
            const double radius=(3.45+((bay+band)%3)*.89)*.86;
            for(int k=0;k<12;++k){
                const auto q=circuit.at(-221.+bay*13.+radius*std::sin(UE_DOUBLE_PI*k/6.));
                const double v=d+radius*std::cos(UE_DOUBLE_PI*k/6.);
                require(!IntersectsTribune(roof,At(q,-v,23.),At(q,-v,44.)),"obstructed skylight");
            }
        }
    }
    std::printf("Main stand %d samples, %d steps, %d roof openings, %d entrances, %d arch quads\n",
            checks,steps,apertures,entries,checks/5);
    require(apertures==18 && entries==14,"missing roof aperture or entrance");
    // 27 swept visor bays and 18 formed lantern returns share the roof tests.
    require(checks<362500,"main building batch budget");
}
