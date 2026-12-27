// Call the actual production geometry against the headless FSurface sink.
// Each test consumes its own layers before the whole-venue counter is reset.
void CheckTrackDetail(const shsim::Circuit& track)
{
    FSurface white,amber,cuts,rubber,scuff;
    TrackDetail::Grid(track,white,amber,cuts);
    TrackDetail::Launch(track,rubber,scuff);
    const shsim::VehicleSetup car;
    int paints=0, cells=0;
    for(const auto* layer:{&white,&amber,&cuts,&rubber,&scuff})
    {
        const double height=(layer==&rubber || layer==&scuff)?.001:.00135;
        for(int j=0;j<layer->Positions.Num();++j)
        {
            const auto point=layer->Positions[j]*.01;
            const auto p=track.project(point.X,point.Y);
            const auto surface=shsim::surfaceAt(p.s,p.offset);
            require(std::abs(p.offset)<surface.halfWidth-.18,"grid outside lane");
            require(std::abs(point.Z-surface.z-shsim::paving::ripple(p.s,p.offset)-height)<.0001,"grid paint relief");
            ++paints;
        }
    }
    require(amber.emittedQuads==60 && cuts.emittedQuads==60,"grid layout count");
    require(rubber.emittedQuads==80 && scuff.emittedQuads==80,"launch track count");
    auto projected=[&](const FSurface& layer,int index)
    {
        require(index>=0 && index<layer.Positions.Num(),"grid corner index");
        const auto p=layer.Positions[index]*.01;
        return track.project(p.X,p.Y);
    };
    for(int place=1;place<=20;++place)
    {
        const double start=shsim::Circuit::Length+shsim::RaceControl::gridStation(place);
        const double lane=shsim::RaceControl::gridLane(place);
        const auto right=projected(amber,(place-1)*12+9);
        require(std::abs(right.offset-lane-3.91)<.001,"right sight marker");
        int sides=0;
        for(int i=0;i<white.Positions.Num();i+=4)
        {
            const auto a=projected(white,i);
            const auto b=projected(white,i+2);
            if(a.s<start+car.frontArm && b.s>start+car.frontArm &&
               std::abs(std::abs(a.offset-lane)-1.35)<.001 && b.s-a.s>2.)
                ++sides;
        }
        require(sides==2,"pair of 2.7 m grid boundaries");
        for(int side:{-1,1})
        {
            const int base=(place-1)*12+(side<0?0:4);
            const auto a=projected(amber,base);
            const auto b=projected(amber,base+1);
            const double tyre=lane+side*.5*car.contactTrack(true);
            const double margin=a.s-start-car.frontArm-shsim::coachwork::TyreProfile::radius;
            require(margin>.05 && margin<.08,"amber alignment ahead of front contact");
            require((a.offset-tyre)*(b.offset-tyre)<0.,"amber stripe aligns to tyre");
            const int pair=(place-1)*16+(side<0?0:8);
            const auto l=projected(scuff,pair);
            const auto r=projected(scuff,pair+4);
            const double middle=(l.offset+r.offset)*.5;
            require(std::abs(middle-lane-side*car.contactTrack(false)*.5)<.001,
                    "rear rubber at contact centre");
            require(l.s<start-car.rearArm && projected(scuff,pair+3).s>start-car.rearArm,
                    "rubber under driven axle");
        }
    }

    FSurface rail,groove,seams;
    TrackDetail::PitDrain(track,rail,groove,seams);
    require(rail.emittedQuads==26*3 && groove.emittedQuads==26*23,"pit grate pattern");
    for(const auto* layer:{&rail,&groove,&seams})for(const auto& raw:layer->Positions)
    {
        const auto p=track.project(raw.X*.01,raw.Y*.01);
        require(p.offset>9.25 && p.offset<13.9,"pit drain and seam clearance");
        const double rise=raw.Z*.01-shsim::surfaceAt(p.s,p.offset).z;
        require(rise>.005 && rise<.012,"pit channel relief");
        ++cells;
    }
    // The 17th zero-based pit bay ends exactly at timing control.
    // Require its outlet to reach station zero from the previous lap.
    const auto edge=projected(rail,17*12+2);
    require(std::abs(std::remainder(edge.s,shsim::Circuit::Length))<.001,"control grate wrap");
    require(projected(rail,17*12).s>shsim::Circuit::Length-1.01,"control grate approach");

    FSurface rims,blades,sockets;
    TrackDetail::Surrounds(track,rims);
    int grates=0,leftCount=0,rightCount=0,bends=0;
    TrackDetail::ForGrates([&](double s,double d)
    {
        ++grates;
        if(d<0.)++leftCount;
        else ++rightCount;
        const auto a=track.at(s),b=track.at(s+1.);
        if(std::abs(std::sin(b.yaw-a.yaw))>.005)++bends;
        TrackDetail::Drain(track,blades,sockets,s,d);
    });
    require(leftCount>90 && rightCount>90 && bends>15,"shoulder drainage spread");
    require(rims.emittedQuads==4*grates && sockets.emittedQuads==22*grates,"grate slots and steel");
    int checked=0;
    for(const auto* layer:{&rims,&blades,&sockets})for(const auto& v:layer->Positions)
    {
        const auto p=track.project(v.X*.01,v.Y*.01);
        const auto surface=shsim::surfaceAt(p.s,p.offset);
        const double side=std::abs(p.offset)-surface.halfWidth;
        require(side>.41 && side<.96 && surface.kerb==0.,"drain hits kerb or lane");
        require(p.offset<0. || !shsim::pitPavement(p.s),"drain hits service route");
        const double rise=.01*v.Z-surface.z;
        require(rise>.005 && rise<.012,"drain relief on slope");
        ++checked;
    }
    FSurface faces,frame;
    TrackDetail::WingBoards(track,faces,frame);
    int zones=0;
    bool activeBefore=shsim::Drive::drsZone(shsim::Circuit::Length-.05);
    require(activeBefore && shsim::Drive::drsZone(0.),"DRS stays open across control");
    for(int s=0;s<shsim::Circuit::Length;++s)
    {
        const bool active=shsim::Drive::drsZone(s);
        if(!activeBefore && active)
        {
            require(zones<2 && s==TrackDetail::WingStarts[zones],"missing DRS line");
            const auto prior=projected(faces,28*zones);
            const auto next=projected(faces,28*zones+2);
            require(!shsim::Drive::drsZone(prior.s) && shsim::Drive::drsZone(next.s),
                    "road marking straddles DRS activation");
            ++zones;
        }
        activeBefore=active;
    }
    require(zones==2 && faces.emittedQuads==14 && frame.emittedQuads==68,"sign count");
    for(const auto& v:frame.Positions)
    {
        const auto p=track.project(v.X*.01,v.Y*.01);
        const auto height=v.Z*.01-shsim::surfaceAt(p.s,p.offset).z;
        const double boundary=p.s>5180.?13.:19.;
        require(p.offset<-boundary || height>4.85,"DRS structure clearance");
    }
    std::printf("Checked %d grates (%d on curves), %d vertices, %d DRS transitions and control wrap\n",
                grates,bends,checked,zones);


    FSurface support;
    TrackDetail::Divider(support,support,{0,0,0},{1,0,0},{0,1,0});
    for(const auto& point:support.Positions)
    {
        require(std::abs(point.X)<504. && std::abs(point.Y)<34. && point.Z>0. && point.Z<64.,
                "hardware inside divider envelope");
    }
    std::printf("Checked 20 grid boxes, %d paint and %d pit drain vertices\n",paints,cells);
}
