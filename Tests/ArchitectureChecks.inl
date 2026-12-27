// Use the actual garage and stand geometry. Ray-test the view from the
// apron instead of counting nominally open shutters in the model settings.
void CheckPitArchitecture(const shsim::Circuit& circuit)
{
    FSurface shell,deck,blocks;
    AddLandmarks(circuit,blocks,blocks,blocks,blocks,blocks);
    int workshops=0,recesses=0,shutters=0,studios=0;
    for(int bay=0;bay<31;++bay) {
        const auto p=circuit.at(-221.+13.*bay);
        const FVector x(std::cos(p.yaw),std::sin(p.yaw),0.);
        const int start=shell.Positions.Num();
        ShanghaiPitShell::Build(p,bay,shell,shell,shell,shell,shell,shell);
        ShanghaiPitShell::Deck(p,bay,deck,deck,deck,deck);
        ShanghaiStraight::Facades(p,bay,shell,shell,shell,shell,shell,shell);
        const bool live=bay>=8 && bay<=10;
        for(int i=start;i<shell.Positions.Num();++i) {
            auto q=shell.Positions[i]*.01;
            const auto proj=circuit.project(q.X,q.Y);
            require(proj.offset< -14.95 || proj.offset>19.02,"workshop protrudes into pit road");
            if(live)require(proj.offset<0. || proj.offset>31.,"live workshop blocked");
        }
        for(double side:{-1.,1.}) {
            const auto pt=[&](double d,double u=0.){return At(p,d,1.951)+x*(3.*side+u);};
            auto hit=[&](double from,double to,double u=0.){
                return IntersectsTribune(blocks,pt(from,u),pt(to,u)) ||
                       IntersectsTribune(shell,pt(from,u),pt(to,u));
            };
            require(!hit(18.,20.18),"garage door sits in front of its recess");
            if(live){
                require(!hit(18.,31.9),"active team's route obstructed");
                ++workshops;
            } else if(bay==ShanghaiPitShell::StudioBay) {
                for(double u:{-1.74,0.,1.74}) {
                    require(!hit(18.,31.61,u),"studio still has a false back or shutter");
                    require(hit(31.61,31.7,u),"missing studio rear wall");
                }
                ++studios;
            } else if(hit(20.18,20.75)) {
                ++shutters;
            } else {
                for(double u:{-1.74,0.,1.74}) {
                    require(!hit(18.,22.72,u),"opening is only a facade");
                    require(hit(22.72,23.76,u),"missing workbench back wall");
                }
                ++recesses;
            }
        }
    }
    require(workshops==6 && recesses==13 && studios==2 && shutters==41,"open workshops and closed shutters");
    for(const auto* layer:{&deck,&shell}) {
        for(int i=0;i<layer->Positions.Num();i+=4) {
            const auto* v=layer->Positions.data()+i;
            auto a=FVector::CrossProduct(v[1]-v[0],v[2]-v[0]);
            auto b=FVector::CrossProduct(v[2]-v[0],v[3]-v[0]);
            require(a.X*b.X+a.Y*b.Y+a.Z*b.Z>0.,"folded workshop face");
            require(a.Size()>1.e-5 && b.Size()>1.e-5,"empty workshop triangle");
            if(layer==&deck)for(int k=0;k<4;++k) {
                const auto p=v[k]*.01;
                const auto q=circuit.project(p.X,p.Y);
                require(q.offset>17.54 && p.Z-shsim::surfaceAt(q.s,q.offset).z>7.1,
                        "pit deck headroom");
            }
        }
    }
    std::printf("Pit elevation %d clear team modules, %d recessed service rooms, %d full-depth studios, %d closed shutters, %d deck quads\n",
                workshops,recesses,studios,shutters,deck.emittedQuads);
    // Include the 31 gallery modules from the indexed Blender export.
    require(deck.emittedQuads>3000 && deck.emittedQuads<=15500,"pit deck detail budget");
}

void CheckMarshals()
{
    for(double side:{-1.,1.})for(int pose=0;pose<3;++pose){
        FSurface m;
        Trackside::Marshal({0.,0.,0.},{1.,0.,0.},{0.,side,0.},pose,m,m,m,m,m);
        require(m.emittedQuads>=150 && m.emittedQuads<=163,"marshal silhouette or geometry budget");
        double top=0.;
        for(int i=0;i<m.Positions.Num();i+=4) {
            const auto* v=m.Positions.data()+i;
            const auto a=FVector::CrossProduct(v[1]-v[0],v[2]-v[0]);
            const auto b=FVector::CrossProduct(v[2]-v[0],v[3]-v[0]);
            require(a.X*b.X+a.Y*b.Y+a.Z*b.Z>0.,"folded marshal geometry");
            for(int j=0;j<4;++j) {
                const auto p=v[j]*.01;
                require(std::abs(p.X)<.59 && std::abs(p.Y)<.71 && p.Z>=0.,"marshal clips rail or neighbour");
                top=std::max(top,p.Z);
            }
        }
        require(top>1.78 && top<1.95,"marshal height");
    }
}
