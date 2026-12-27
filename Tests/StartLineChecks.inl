void CheckStartLine(const shsim::Circuit& circuit)
{
    const int before=quads;
    const auto line=circuit.at(0.);
    FSurface steel;
    auto& m=steel;
    ShanghaiStartLine::Gantry(line,m,m,m,m,m,m);
    const FVector approach(-std::cos(line.yaw),-std::sin(line.yaw),0.);
    // Both staggered sides of the grid must still see all ten active lenses.
    for(double side:{-4.,4.})for(int k=-2;k<=2;++k)for(double h:{5.73,6.37})
    {
        const auto lens=At(line,k*.95,h);
        const auto eye=At(line,side,.98)+approach*28.;
        require(!IntersectsTribune(m,eye,lens+approach*.419),"start signal obstructed");
        require(IntersectsTribune(m,eye,lens),"missing signal housing");
    }
    for(int bay=2;bay<31;bay+=4)
        ShanghaiStartLine::Platform(circuit.at(-221.+bay*13.),m,m,m,m,m);
    ShanghaiStartLine::Rostrum(circuit.at(-13.),m,m,m,m,m);
    int left=0,right=0,overhead=0;
    for(int i=0;i<m.Positions.Num();i+=4)
    {
        const auto* v=m.Positions.data()+i;
        const auto a=FVector::CrossProduct(v[1]-v[0],v[2]-v[0]);
        const auto b=FVector::CrossProduct(v[2]-v[0],v[3]-v[0]);
        require(a.X*b.X+a.Y*b.Y+a.Z*b.Z>0.,"folded start structure");
        for(int j=0;j<4;++j)for(auto q:{v[j]*.01,(v[j]+v[(j+1)%4])*.005})
        {
            const auto p=circuit.project(q.X,q.Y);
            const double h=q.Z-shsim::surfaceAt(p.s,p.offset).z;
            if(p.offset<=-13.)++left;
            else if(p.offset>=18.5)++right;
            else {
                require(h>=5.25,"timing structure inside live traffic");
                ++overhead;
            }
        }
    }
    require(left && right && overhead,"control-line frame incomplete");
    require(quads-before<3400,"start structure static budget");
    std::printf("Timing frame, 8 camera platforms and podium: %d quads, %d clearance samples, 20 sightlines\n",
                quads-before,left+right+overhead);
    // No new canopy foot may enter the fast lane or live pit service route.
    FSurface hoods;
    for(int i=0;i<10;++i){
        const double s=-193.+30.*i;
        if(std::abs(s+101.)<15.)continue;
        ShanghaiPitWall::Hood(circuit.at(s),i,hoods,hoods,hoods,hoods);
    }
    for(int i=0;i<hoods.Positions.Num();i+=4){
        const auto* v=hoods.Positions.data()+i;
        const auto a=FVector::CrossProduct(v[1]-v[0],v[2]-v[0]);
        const auto b=FVector::CrossProduct(v[2]-v[0],v[3]-v[0]);
        require(a.X*b.X+a.Y*b.Y+a.Z*b.Z>0.,"folded pit wall hood");
        for(int k=0;k<4;++k){
            const auto q=v[k]*.01;
            const auto p=circuit.project(q.X,q.Y);
            const double h=q.Z-shsim::surfaceAt(p.s,p.offset).z;
            const double half=h<1.3?.34:.8;
            require(std::abs(p.offset-8.65)<=half && h>1.2,"hood footprint");
        }
    }
    require(hoods.emittedQuads>0 && hoods.emittedQuads<1350,"pit wall budget");
    std::printf("9 pit wall shelters: %d quads\n",hoods.emittedQuads);
    quads=before;
}
