void CheckTimingSites(const shsim::Circuit& circuit)
{
    double nearest=100.,farthest=0.;
    int count=0,panels=0;
    // The catch net is a masked sheet. Test the actual opaque columns,
    // compression rails and wire diagonals, not its alpha-cut proxy.
    FSurface opaque,net;
    AddTrackWalls(circuit,opaque,opaque,opaque,opaque,net);
    AddDistanceBoards(circuit,opaque,opaque,opaque);
    constexpr double expected[]={1430.,2999.,4556.};
    for(const auto& sensor:Trackside::TimingSites){
        require(count<3 && sensor.Station==expected[count] && sensor.Notches==count+1,"timing reference");
        FSurface mount,eye;
        Trackside::TimingHead(circuit,sensor,mount,mount,mount,eye,mount);
        const auto axis=circuit.at(sensor.Station);
        const auto target=At(axis,0.,.76);
        const auto centre=At(axis,sensor.Side*19.775,2.621);
        const auto sight=(target-centre).GetSafeNormal();
        require(IntersectsTribune(eye,centre,target) && !IntersectsTribune(mount,centre+sight*.217,target),
                "lens not visible from timing line");
        require(!IntersectsTribune(opaque,centre+sight*.217,target),"optical axis behind fence post or brake board");
        for(const auto* group:{&mount,&eye}){
            panels+=group->emittedQuads;
            for(int k=0;k<group->Positions.Num();k+=4){
                const auto* a=group->Positions.data()+k;
                const auto n=FVector::CrossProduct(a[1]-a[0],a[2]-a[0]);
                const auto m=FVector::CrossProduct(a[2]-a[0],a[3]-a[0]);
                require(n.X*m.X+n.Y*m.Y+n.Z*m.Z>1.e-8,"sensor panel folded");
                for(int j=0;j<4;++j){
                    const auto v=a[j]*.01;
                    const double d=circuit.project(v.X,v.Y).offset*sensor.Side;
                    nearest=std::min(nearest,d);
                    farthest=std::max(farthest,d);
                    require(d>19.40 && d<20.04,"sensor intersects wall or stand");
                }
            }
        }
        ++count;
    }
    require(count==3 && panels>=300 && panels<=372,"timing fixture count or budget");
    std::printf("Timing: %d clear optical axes, %d panels, offset %.3f to %.3f m\n",count,panels,nearest,farthest);
}

// Check emitted geometry as well as the Blender indices. The old folded
// deck is baked with its surrounding bays and must use the same corner order.
void CheckFacadeBake(const shsim::Circuit& circuit)
{
    using namespace ShanghaiFacadeData;
    int exposed=0,under=0,panels=0,intakes=0;
    for(int bay=0;bay<31;++bay){
        const auto p=circuit.at(-221.+13.*bay);
        FSurface metal,dark,pearl,glass,red,amber;
        ShanghaiFacade::Visor(p,metal,dark,pearl,glass,red,amber);
        for(auto* layer:{&metal,&dark,&pearl,&glass,&red,&amber}){
            panels+=layer->emittedQuads;
            if(layer==&metal || layer==&pearl || layer==&glass){
                require(layer->Swatches.Num()==layer->Positions.Num(),"visor tint stream size");
                for(const auto& c:layer->Swatches){
                    require(c.r>=.349f && c.r<=1.f && c.g>0.f && c.g<=1.f,"visor diffuse mask");
                    under+=(c.r<.70f && c.b<.25f);
                    // The level above caps the rain cone. At the drip edge
                    // at least three of eight oblique directions are clear.
                    exposed+=(c.r>.85f && c.b>.32f);
                }
            }
            for(int i=0;i<layer->Positions.Num();i+=4){
                const auto* v=layer->Positions.data()+i;
                auto a=FVector::CrossProduct(v[1]-v[0],v[2]-v[0]);
                auto b=FVector::CrossProduct(v[2]-v[0],v[3]-v[0]);
                require(a.X*b.X+a.Y*b.Y+a.Z*b.Z>0.,"visor folded panel");
                for(int k=0;k<4;++k){
                    const auto q=circuit.project(v[k].X*.01,v[k].Y*.01);
                    const double height=v[k].Z*.01-shsim::surfaceAt(q.s,q.offset).z;
                    require(q.offset>17.54 && q.offset<19.68 && height>6.16 && height<12.64,
                            "canopy through garage route, pit lane or storey");
                }
            }
        }
        FSurface alloy,housing,hem;
        ShanghaiFacade::AirIntakes(p,bay,alloy,housing,hem,glass,red,amber);
        const int count=bay%4==1?4:2;
        intakes+=count;
        require(alloy.emittedQuads+housing.emittedQuads+hem.emittedQuads==10*count,"plant opening count");
        const FVector x(std::cos(p.yaw),std::sin(p.yaw),0.);
        for(auto* layer:{&alloy,&housing,&hem}){
            for(int k=0;k<layer->Positions.Num();++k){
                const auto v=layer->Positions[k]*.01-At(p,24.4,0.);
                const double u=std::abs(v.X*x.X+v.Y*x.Y);
                const double d=24.4+v.Y*x.X-v.X*x.Y;
                const double pane=19.048+(15.087-v.Z)*(.255/.802);
                require(v.Z>14.31 && v.Z<14.89 && d>pane-.24 && d<pane-.01,"vent into glass or sill");
                require(u>.075 && std::abs(u-2.99)>.075 && u<4.77,"intake clashes with outrigger");
                require(layer->Normals[k].Size()>.99,"collapsed vent blade");
            }
        }
    }
    require(intakes==78,"plant to suite ratio");
    require(panels==31*106 && under>31*10 && exposed>31*8,"pit profile coverage or exposure");
    for(const auto& n:StandProjectorNodes)
        require(n.Y< -13700 && n.Z>23000 && n.Z<24300,"suspended optic outside bracket");
    // A batch of previously shaded parts followed by the straight module,
    // with trailing parts, must preserve all unrelated attributes.
    FSurface metal,pearl,glass,other;
    const auto p=circuit.at(-26.);
    for(auto* layer:{&metal,&pearl,&glass}){
        layer->Box(At(p,28.,10.),{1.,1.,1.});
        ShanghaiPitLight::WhiteTo(*layer,layer->Positions.Num());
    }
    ShanghaiFacade::FCladding deck(metal,pearl,glass);
    ShanghaiPitShell::Deck(p,15,other,pearl,metal,glass);
    for(auto* layer:{&metal,&pearl,&glass})
        layer->Box(At(p,28.,13.),{1.,1.,1.});
    deck.Apply(StraightBake::PitTerraceFaces,PitTerraceTint);
    int seen=0;
    for(auto* layer:{&metal,&pearl,&glass}){
        require(layer->Swatches.Num()==layer->Positions.Num(),"deck tint size");
        for(int k=0;k<layer->Positions.Num();++k){
            const auto& c=layer->Swatches[k];
            if(k<24||k>=layer->Positions.Num()-24)
                require(c.r==1.f && c.g==1.f && c.b==1.f,"tint leaked outside deck");
            seen+=c.r<.98f;
        }
    }
    require(seen>300,"deck tint missing");
    std::printf("Facade: %d canopy panels, %d sheltered and %d drip-edge corners, %d shaded deck samples\n",
                panels,under,exposed,seen);
}

// Use the actual garage and stand geometry. Ray-test the view from the
// apron instead of counting nominally open shutters in the model settings.
void CheckPitArchitecture(const shsim::Circuit& circuit)
{
    CheckTimingSites(circuit);
    CheckFacadeBake(circuit);
    FSurface shell,deck,blocks;
    AddLandmarks(circuit,blocks,blocks,blocks,blocks,blocks);
    // Probe from 4 mm above each occupied upper bench through its
    // seat surface to catch doubled seat offsets and floating groups.
    for(int bay:{2,9,18,25})for(int tier=7;tier<=20;++tier) {
        const auto p=circuit.at(-221.+13.*bay);
        const FVector along(std::cos(p.yaw),std::sin(p.yaw),0.);
        const double seat=ShanghaiTribune::Riser(tier)+ShanghaiTribune::Pan(tier);
        const auto root=At(p,ShanghaiTribune::SeatOffset(tier),seat)+along*3.91;
        require(IntersectsTribune(blocks,root+FVector::UpVector*.004,root-FVector::UpVector*.004),
                "upper spectator not supported by bench");
    }
    int workshops=0,recesses=0,shutters=0,studios=0;
    int sightlines=0,cladding=0;
    const auto recess=ShanghaiPitLight::Sample(5.99,23.61,11.95,-1.);
    const auto ledge=ShanghaiPitLight::Sample(0.,17.79,8.59,1.);
    require(recess.r+.25<ledge.r && recess.b<ledge.b && recess.g<ledge.g,"shelter response");
    for(int bay=0;bay<31;++bay) {
        const auto p=circuit.at(-221.+13.*bay);
        const FVector x(std::cos(p.yaw),std::sin(p.yaw),0.);
        const int start=shell.Positions.Num();
        ShanghaiPitShell::Build(p,bay,shell,shell,shell,shell,shell,shell);
        ShanghaiPitShell::Deck(p,bay,deck,deck,deck,deck);
        ShanghaiStraight::Facades(p,bay,shell,shell,shell,shell,shell,shell);
        FSurface material,glass,rake;
        ShanghaiPitLight::Rooms(p,bay,material,material,glass,material,material);
        ShanghaiPitLight::Rake(p,rake,rake);
        cladding+=material.emittedQuads+glass.emittedQuads+rake.emittedQuads;
        for(auto* group:{&material,&glass,&rake}) {
            for(int k=0;k<group->Positions.Num();k+=4){
                const auto* a=group->Positions.data()+k;
                const auto n=FVector::CrossProduct(a[1]-a[0],a[2]-a[0]);
                const auto m=FVector::CrossProduct(a[2]-a[0],a[3]-a[0]);
                require(n.X*m.X+n.Y*m.Y+n.Z*m.Z>1.e-6,"folded reveal or stair front");
                for(int j=0;j<4;++j){
                    const auto q=circuit.project(a[j].X*.01,a[j].Y*.01);
                    const double h=a[j].Z*.01-shsim::surfaceAt(q.s,q.offset).z;
                    if(group==&rake)require(q.offset< -15.10,"stepped concrete overhang");
                    else require(q.offset>17.58 && h>6.44,"room crosses pit clearance");
                }
            }
        }
        for(double side:{-1.,1.}){
            auto point=[&](double d,double h){return At(p,d,h)+x*(side*2.34);};
            auto clear=[&](double from,double to,double h){
                for(auto* layer:{&blocks,&material,&glass,&shell,&deck})
                    if(IntersectsTribune(*layer,point(from,h),point(to,h)))return false;
                return true;
            };
            require(clear(17.92,18.39,6.92),"timing mullion has no reveal");
            require(IntersectsTribune(glass,point(18.39,6.92),point(18.58,6.92)),"missing timing pane");
            require(clear(20.08,23.51,10.27),"balcony retains a false back");
            require(IntersectsTribune(glass,point(23.52,10.27),point(24.34,10.27)),"missing rear partition");
            for(int j=0;j<7;++j){
                const auto a=point(-15.85-1.45*j,2.05+1.32*j);
                require(IntersectsTribune(rake,a,a-FVector::UpVector*.1),"step unsupported");
            }
            sightlines+=2;
        }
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
            } else if(bay==14 || (bay==15 && side<0.)) {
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
    std::printf("PASS: %d timing and suite sightlines, %d room and terrace quads\n",sightlines,cladding);
    require(sightlines==124 && cladding<2250,"rooms and terrace budget");
    require(workshops==6 && recesses==13 && studios==3 && shutters==40,"open workshops and closed shutters");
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
