// Included inside ShanghaiMesh. All geometry is batched by the road materials.
// Dimensions in metres are an architectural approximation, not survey data.
#include "ShanghaiPaddock.inl"
#include "ShanghaiTribune.inl"
#include "ShanghaiPitShell.inl"
#include "ShanghaiPitWall.inl"
#include "ShanghaiPeriphery.inl"

void AddLandmarks(const shsim::Circuit& Circuit, FSurface& White, FSurface& Red,
                  FSurface& Teal, FSurface& Graphite, FSurface& Glass,
                  const shsim::VenuePlan* Site=nullptr)
{
    // Keep a 39 m opening around the live garage used in ShanghaiStage.
    for (int32 Bay=0; Bay<31; ++Bay)
    {
        const double Station = -221.+Bay*13.;
        const auto Point = Circuit.at(Station);
        const FVector Along(FMath::Cos(Point.yaw),FMath::Sin(Point.yaw),0);
        auto Block = [&](FSurface& Surface, double X, double Y, double Z,
                         double DX, double DY, double DZ)
        {
            Surface.Box(At(Point,Y,Z)+Along*X,{DX,DY,DZ},Point.yaw);
        };
        // Continuous 13 m bays only need a return at the two actual
        // gables. Keep the visible soffit but omit buried and internal
        // faces. Reinvest those triangles in the timing suite reveals.
        const FVector BuildingAxis(-Along.Y,Along.X,0.);
        auto Slab=[&](FSurface& Skin,double Front,double Back,double Low,double High,
                      bool Base,bool Top,bool ShowFront=true){
            const auto L=Along*6.5, Z=FVector::UpVector*(High-Low);
            const auto A=At(Point,Front,Low), B=At(Point,Back,Low);
            if(ShowFront)Skin.Quad(A-L,A+L,A+L+Z,A-L+Z,-BuildingAxis);
            Skin.Quad(B-L,B+L,B+L+Z,B-L+Z,BuildingAxis);
            if(Top)Skin.Quad(A-L+Z,A+L+Z,B+L+Z,B-L+Z,Z);
            if(Base)Skin.Quad(A-L,A+L,B+L,B-L,-Z);
            if(Bay==0 || Bay==30){
                const auto E=Bay==0?-L:L;
                Skin.Quad(A+E,B+E,B+E+Z,A+E+Z,E);
            }
        };
        // Use the same datum and recesses for every bay, including the
        // historical first 22 that were built in the renderer only.
        const bool bTeam = Bay >= 8 && Bay <= 10;
        if(ShanghaiPitShell::FullDepth(Bay,-1.)) {
            Block(Graphite,0.,27.9,5.269,6.45,4.1,1.339);
            Block(Graphite,0.,31.851,2.,6.45,.159,2.);
            if(!ShanghaiPitShell::FullDepth(Bay,1.))
                Block(Graphite,3.231,27.747,1.961,3.216,3.947,1.961);
        } else if(!bTeam) Block(Graphite,0,27.9,3.3,6.45,4.1,3.3);
        Slab(White,18.76,31.8,6.2,8.4,true,true);
        Block(Red,0,19.9,4.8,6.35,.18,.105);
        // The front seven concrete courses are surfaced in the venue
        // batch, separate from the road paint. Keep the gable end closures.
        if(Bay==0 || Bay==30)for(int32 Row=0;Row<7;++Row){
            const auto E=Along*(Bay==0?-6.496:6.496);
            const auto A=At(Point,-15.28-Row*1.45,0.)+E;
            const auto B=A-BuildingAxis*1.45;
            const auto Z=FVector::UpVector*(2.+Row*1.32);
            Graphite.Quad(A,B,B+Z,A+Z,E);
        }
        // Leave the loggia open to a second row of glazed partitions.
        Slab(Glass,24.42,31.85,8.4,12.01,false,false,false);
        Slab(White,17.7,32.5,12.01,12.39,true,true);
        Block(Graphite,0,18.05,8.34,6.5,.3,.09);
        Block(White,0,19.68,5.83,6.5,.48,.16);
        for (double X : {-6.,0.,6.})
        {
            if (!bTeam) Block(White,X,19.87,2.8,.22,.25,2.85);
            Block(White,X,20.,10.21,.095,.18,1.87);
        }
        for (double X : {-3.,3.})
        {
            if (!bTeam)
            {
                if(!ShanghaiPitShell::Raised(Bay,X))
                {
                    // Opaque shutter backing. The jambs and wall hide its
                    // five inner faces, including the recessed underside.
                    const auto A=At(Point,20.45,.24)+Along*(X-2.66);
                    const auto B=A+Along*5.32, H=FVector::UpVector*3.72;
                    Graphite.Quad(A,B,B+H,A+H,-BuildingAxis);
                }
                Block(Bay%3==0 ? Teal : Red,X,19.7,4.31,2.68,.09,.26);
            }
            Block(White,X,19.17,5.5,1.56,.14,.085);
        }

        // A recessed commentary level and cantilever over the pit apron.
        Slab(Graphite,19.69,29.93,12.45,12.73,true,true);
        Slab(Glass,21.28,29.36,12.709,14.99,false,false);
        Slab(White,18.52,30.28,14.952,15.168,true,true);
        Block(Graphite,0,18.54,14.93,6.49,.066,.066);
        // The opaque canted skin hides all five mullions on the rear
        // pane and the horizontal transom. The new rail has its own
        // mid-height tube. Retain only the exposed brackets at the sill.
        for(double X:{-5.,-2.5,0.,2.5,5.})
            Block(White,X,19.78,12.97,.052,.054,.46);
        // Set the pit-deck diaphragm in front of the dark return. Recessed
        // double louvres and metal corner posts read at grazing incidence.
        if(!bTeam)
        {
            for(double X:{-6.,0.,6.})
            {
                Block(Graphite,X,19.556,2.27,.189,.062,2.18);
                Block(White,X,19.467,2.34,.074,.039,2.14);
                Block(Teal,X,19.408,.585,.124,.03,.339);
            }
            for(double X:{-3.,3.})
            {
                Block(Graphite,X,19.62,3.911,2.61,.087,.072);
                Block(White,X,19.46,3.924,2.5,.069,.034);
                Block(Graphite,X,19.42,.17,2.57,.112,.082);
            }
        }
        for(double X:{-6.,6.})
        {
            const FVector Foot=At(Point,20.16,8.4)+Along*X;
            VenueBrace(White,Foot,At(Point,18.1,12.1)+Along*X,.114);
            VenueBrace(Graphite,At(Point,20.31,12.55)+Along*X,
                        At(Point,18.9,15.)+Along*X,.096);
        }
        if (Bay%4==1)
        {
            Block(Graphite,0.,27.,15.9,3.35,1.63,.75);
            for(double X:{-2.,0.,2.}) Block(White,X,27.,16.68,.88,1.58,.082);
        }
        // Continue the stand footings below grade. The live workshop floor
        // and its approach remain open through all three team bays.
        Slab(Graphite,-46.8,-15.2,-.95,.03,false,true);
        if(!bTeam) Block(Graphite,0.,26.,-.42,6.51,6.12,.46);
        if(Bay==0 || Bay==30)
        {
            const double End=Bay==0 ? -1. : 1.;
            for(int32 Panel=0; Panel<10; ++Panel)
            {
                const double Depth=16.9+Panel*3.;
                const double H=Panel<3 ? 1.9+Panel*2.65 : 11.36+(Panel-3)*2.29;
                Block(Graphite,6.53*End,-Depth,H*.5-.1,.045,1.495,H*.5+.17);
                Block(White,6.64*End,-Depth+1.45,H*.5,.088,.114,H*.5+.19);
                Block(Red,6.61*End,-Depth,H-.23,.054,1.48,.114);
                if(Panel>2)
                    Block(Glass,6.59*End,-Depth,6.06,.055,1.26,1.11);
            }
            for(double Y:{20.8,23.4,26.,28.6,31.2})
                Block(White,6.56*End,Y,3.01,.081,.09,3.14);
            Block(Red,6.61*End,26.,5.66,.07,5.96,.152);
        }

        // The original seven lower terraces are joined by a gallery and a
        // second rake reaching the back of the 40.6 m main-stand roof.
        for (int32 Row=0; Row<14; ++Row)
        {
            const double H = ShanghaiTribune::Riser(Row+7);
            const double Y = -26.15-Row*1.48;
            const FVector Up=FVector::UpVector;
            const FVector Facing(-Along.Y,Along.X,0.);
            auto Rake=[&](FSurface& Skin, double D, double Top, double Rise, double Width, double Run, double Shift)
            {
                const FVector Edge=At(Point,D,Top)+Along*Shift, L=Edge-Along*Width, R=Edge+Along*Width;
                Skin.Quad(L-Up*Rise,R-Up*Rise,R,L,Facing);
                Skin.Quad(L,R,R-Facing*Run,L-Facing*Run,Up);
                if(Run<1.)
                    for(double Sign:{-1.,1.})
                    {
                        const FVector Cap=Edge+Along*(Sign*Width);
                        Skin.Quad(Cap,Cap-Up*Rise,Cap-Up*Rise-Facing*Run,Cap-Facing*Run,Along*Sign);
                    }
            };
            const bool Hole=ShanghaiTribune::Passage(Bay,Row);
            const bool Gap=Hole || (ShanghaiTribune::Entrance(Bay) && Row==4);
            auto Tier=[&](FSurface& Skin,double D,double Top,double Rise,double Width,double Run,bool Open) {
                if(!Open) {Rake(Skin,D,Top,Rise,Width,Run,0.);return;}
                const double Half=(Width-ShanghaiTribune::HalfDoor)*.5;
                for(double Side:{-1.,1.})
                    Rake(Skin,D,Top,Rise,Half,Run,Side*(Width-Half));
            };
            Tier(White,Y+.742,H,Row ? 1.148 : H,6.5,1.484,Hole);
            Tier((Bay/3+Row/4)%3 ? Red : Glass,Y+.58,H+ShanghaiTribune::Pan(Row+7),.48,5.8,.76,Gap);
        }
        Block(Glass,0,-25.38,10.23,6.45,.15,1.15);
        Block(Graphite,0,-25.09,11.36,6.5,.25,.13);
        Block(Graphite,0,-25.16,9.22,6.5,.17,.11);
        for(double X:{-5.8,-2.9,0.,2.9,5.8}) Block(White,X,-25.18,10.27,.035,.063,.99);
        Block(Graphite,0,-15.1,2.54,6.5,.055,.065);
        Block(White,-6.2,-15.1,1.31,.08,.08,1.31);
        Slab(Graphite,-49.68,-45.52,0.,26.84,false,true);
        // Aisle handrails slope with the stands, leaving camera travel clear.
        for(double X:{-6.1,6.1})
        {
            VenueBrace(Graphite,At(Point,-15.4,2.85)+Along*X,At(Point,-24.65,11.2)+Along*X,.052);
            VenueBrace(Graphite,At(Point,-25.6,12.46)+Along*X,At(Point,-45.45,27.8)+Along*X,.061);
            for(int32 Step=0;Step<=4;++Step)
                Block(Graphite,X,-25.6-Step*4.96,11.86+Step*3.83,.045,.045,.63);
        }
        if (Bay%2==0)
        {
            Block(Graphite,0,-13.62,6.3,.089,.089,6.39);
            Block(Graphite,0,-13.19,12.5,.17,.68,.14);
            Block(White,0,-12.69,12.35,.34,.36,.12);
        }
    }

    // Lift-core plinths and pedestrian approaches to both bridge towers.
    for (double S : {-208.,156.})
    {
        const auto P=Circuit.at(S);
        for(double Side : {-1.,1.})
        {
            const double Radius=Side>0. ? 11.62 : 9.3;
            const FVector Base=At(P,Side*54.,0.);
            Graphite.Box(Base-FVector(0,0,.24),{Radius,Radius,.63},P.yaw);
            White.Box(Base+FVector(0,0,.395),{Radius+.12,Radius+.12,.075},P.yaw);
            const FVector Long(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
            for(double End : {-1.,1.})
                for(int32 K=0; K<3; ++K)
                    White.Box(Base+Long*(End*(Radius+.28+K*.43))-FVector(0,0,.14),
                              {.221,3.92,.467-.14*K},P.yaw);
        }
    }

    // Pit-wall command consoles perch within the divider footprint; no post
    // occupies the pit-lane service line. Keep an open view at the team box.
    for(int32 I=0;I<10;++I)
    {
        const double S=-193.+I*30.;
        if(FMath::Abs(S+101.)<15.) continue;
        const auto P=Circuit.at(S);
        const FVector X(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
        auto Booth=[&](FSurface& Skin,double Along,double D,double H,double L,double W,double T)
        {
            Skin.Box(At(P,D,H)+X*Along,{L,W,T},P.yaw);
        };
        ShanghaiPitWall::Hood(P,I,Graphite,White,I%3==1 ? Teal : Red,Glass);
        Booth(Graphite,0.,8.65,1.18,4.82,.31,.164);
        for(double Side:{-1.,1.}) Booth(White,Side*4.62,8.65,1.85,.066,.10,.83);
        for(int32 K=-3;K<=3;++K)
        {
            Booth(Graphite,K*1.25,8.65,1.77,.59,.172,.402);
            // Recess each LCD into a folded bezel. Side cheeks replace
            // the buried backs, and keep the glass flush from grazing angles.
            for(double Side:{-1.,1.})
            {
                const FVector Out(-X.Y*Side,X.X*Side,0.);
                const FVector U=At(P,8.65+Side*.222,1.77)+X*(K*1.25);
                auto Strip=[&](FSurface& Ink,double Left,double Right,double Low,double Hi)
                {
                    const FVector A=U+X*Left,B=U+X*Right;
                    const FVector Z=FVector::UpVector;
                    Ink.Quad(A+Z*Low,B+Z*Low,B+Z*Hi,A+Z*Hi,Out);
                };
                const auto V=FVector::UpVector;
                const FVector Screen=U-Out*.009;
                Glass.Quad(Screen-X*.521-V*.325,Screen+X*.521-V*.325,
                           Screen+X*.521+V*.325,Screen-X*.521+V*.325,Out);
                for(double Edge:{-1.,1.})
                {
                    const auto B=Screen+X*(Edge*.521),A=B-Out*.046+X*(Edge*.034);
                    Graphite.Quad(A-V*.34,B-V*.325,B+V*.325,A+V*.34,X*Edge);
                }
                const int32 Channel=(I*3+K+6+(Side>0.?2:0))%5;
                Strip(I%3==1 ? Teal : Red,-.461,-.266,.224,.259);
                Strip(White,-.224,.452,.227,.242);
                if(Channel==1 || Channel==3)
                {
                    // Historical brake pressure and throttle curves. No
                    // runtime texture or scene capture for an idle console.
                    auto Sample=[&](int32 J){
                        constexpr double Curve[][9]={{.0,.01,.195,.123,.065,.035,.067,.006,.0},
                                                    {.226,.229,.018,.002,.024,.073,.153,.185,.219}};
                        return U+X*(-.457+J*.113)+V*(Curve[Channel/2][J]-.124);
                    };
                    for(int32 J=0;J<8;++J)
                    {
                        const auto A=Sample(J),B=Sample(J+1);
                        (Channel==1?Red:Teal).Quad(A,B,B+V*.017,A+V*.017,Out);
                    }
                    Strip(White,-.46,.447,-.187,-.178);
                }
                else
                {
                    Strip(Graphite,-.086,-.067,-.261,.203);
                    const int32 Rows=Channel==0?3:5;
                    for(int32 Row=0;Row<Rows;++Row)
                    {
                        const double H=.117-.363*Row/(Rows-1);
                        Strip(Row==1?Teal:White,-.439,-.197+.023*((K+Row+7)%4),H,H+.018);
                        Strip((K+Row)%3 ? Teal : Red,.018,.165+.055*((K+I+Row+9)%6),H,H+.028);
                    }
                }
                const FVector Front=U+FVector::UpVector*.43;
                const FVector Stem=Front+Out*.29-FVector::UpVector*.063;
                Graphite.Quad(Front-X*.61,Front+X*.61,Stem+X*.61,Stem-X*.61,FVector::UpVector);
            }
        }
    }

    for(const auto& Plot:ShanghaiPeriphery::Plan(Circuit))
        if(!Site || !Site->reserved(Plot.X,Plot.Y,std::hypot(Plot.HalfX,Plot.HalfY)))
            ShanghaiPeriphery::Build(Plot,White,Graphite,Glass,Red);
}

// Callers without a generated landscape can still emit the base mesh.
struct FNoPlantGround {
    double Height(double,double,double Floor=-7.6)const{return Floor;}
};

// Smooth shared rings with scalloped silhouettes. The foliage material is
// world-mapped, so a common indexed seam works without duplicated UVs.
template<class Ground=FNoPlantGround>
void AddLeafClump(FSurface& Leaves, FVector Origin, FVector Radii, double Phase,
                  bool bShrub=false,bool bCrown=false,const Ground* Soil=nullptr)
{
    constexpr double Heights[]={-.91,-.47,.058,.59,.897};
    constexpr double Widths[]={.56,.92,1.,.85,.51};
    const int32 Spokes=bCrown ? 11 : (bShrub ? 7 : 8);
    const int32 Rows=bCrown ? 5 : 3;
    const int32 Root=Leaves.Positions.Num();
    auto Point=[&](FVector V,FVector N)
    {
        Leaves.Positions.Add(V*100.);
        Leaves.Normals.Add(N.GetSafeNormal());
    };
    const double CentreZ=bShrub && Soil?Soil->Height(Origin.X,Origin.Y):Origin.Z;
    Point(Origin-FVector(0.,0.,Radii.Z),-FVector::UpVector);
    for(int32 Ring=0;Ring<Rows;++Ring)
    {
        const int32 Level=bCrown ? Ring : Ring*2;
        for(int32 K=0;K<Spokes;++K)
        {
            const double A=(K+.145*Ring)*2.*UE_DOUBLE_PI/Spokes+Phase;
            const double Lobes=FMath::Sin(3.*A+Phase)+.73*FMath::Cos(7.*A-Phase*2.);
            const double Noise=FMath::Sin(Phase*3.7+K*4.14+Ring*2.59);
            const double Width=bShrub && Ring==0 ? .63 : Widths[Level];
            const double R=Width*(1.+.121*Lobes+.159*Noise);
            const double H=Heights[Level]+R*(.131*FMath::Sin(2.*A+Phase)+.143*Noise);
            const double X=FMath::Cos(A), Y=FMath::Sin(A);
            FVector V=Origin+FVector(Radii.X*R*X,Radii.Y*R*Y,Radii.Z*H);
            // Low, spreading shrubs follow the bank across their footprint.
            // A buried root ring holds the side closed on an inclined slope.
            if(bShrub && Soil)V.Z+=Soil->Height(V.X,V.Y)-CentreZ;
            // Vary normal tilt across neighbouring lobes. A broad upward
            // bias catches the sun while retaining darker branch pockets.
            Point(V,FVector((X*R+.14*Noise)/Radii.X,(Y*R-.106*Lobes)/Radii.Y,
                (H+.13+.28*Noise)/Radii.Z));
        }
    }
    const int32 Tip=Leaves.Positions.Num();
    Point(Origin+FVector(0.,0.,Radii.Z*1.013),FVector::UpVector);
    for(int32 K=0;K<Spokes;++K)
    {
        const int32 Start=Root+1+K, Next=Root+1+(K+1)%Spokes;
        // UE front faces are clockwise. Poles use one triangle per spoke.
        const int32 Last=(Rows-1)*Spokes;
        Leaves.Indices.Append({Root,Start,Next,Tip,Next+Last,Start+Last});
        for(int32 Ring=0;Ring<Rows-1;++Ring)
        {
            const int32 A=Start+Ring*Spokes, B=Next+Ring*Spokes;
            Leaves.Indices.Append({A,A+Spokes,B+Spokes,A,B+Spokes,B});
        }
    }
}

// Eight vertices make a folded spray, its lobed edge projecting out of the
// solid canopy. Staggered azimuths and a low skirt break the rounded silhouette.
// Thin leaf clusters are visible from both sides and share a sunlit normal.
void AddBough(FSurface& Skin,FVector Origin,double Azimuth,double Width,double Lift,double Seed)
{
    const FVector Out(FMath::Cos(Azimuth),FMath::Sin(Azimuth),0.);
    const FVector Side(-Out.Y,Out.X,0.);
    const FVector Up=FVector::UpVector;
    const int32 Root=Skin.Positions.Num();
    auto Vertex=[&](double X,double Reach,double Z,FVector N)
    {
        Skin.Positions.Add((Origin+(Side*X+Out*Reach+Up*Z)*Width)*100.);
        Skin.Normals.Add(N.GetSafeNormal());
    };
    Vertex(0.,-.94,-.47,Out+Up*.68);
    for(int32 J=0;J<7;++J)
    {
        const double X=(J-3.)/3.;
        const double Noise=FMath::Cos(Seed+J*4.3);
        const double Tip=J%2 ? 1. : .82;
        Vertex(X,.82+.34*Tip-.55*X*X+.16*Noise,
            Lift+.61*Tip-.56*X*X+.19*Noise,Out*.83+Up*(.48+.41*Tip)+Side*(.74*X+.21*Noise));
        if(J>0)Skin.Indices.Append({Root,Root+J+1,Root+J,Root,Root+J,Root+J+1});
    }
}

// Leaning segmented stems and tapered forks. Use the ground skirt below
// the sloping bank to prevent daylight appearing under the root.
void Sapwood(FSurface& Bark,FVector A,FVector B,double Root,double End,double Seed,int32 Facets)
{
    const FVector Axis=(B-A).GetSafeNormal();
    const FVector Across=FVector::CrossProduct(Axis,FVector(1.,0.,0.)).GetSafeNormal();
    const FVector Other=FVector::CrossProduct(Axis,Across);
    auto Radius=[&](int32 I){
        const double R=Seed+2.*UE_DOUBLE_PI*I/Facets;
        return Across*FMath::Cos(R)+Other*FMath::Sin(R);
    };
    for(int32 I=0;I<Facets;++I){
        const FVector U=Radius(I),V=Radius(I+1);
        Bark.Quad(A+U*Root,A+V*Root,B+V*End,B+U*End,U+V);
    }
}

// Round bark rings in the avenue batch. Positions and normals span both
// adjacent facets, which also keeps the denser crowns inside the mesh budget.
void AvenueWood(FSurface& Bark,FVector A,FVector B,double Root,double End,double Seed,int32 Facets){
    const FVector Axis=(B-A).GetSafeNormal();
    const FVector Reference=FMath::Abs(Axis.Z)>.9?FVector(1.,0.,0.):FVector::UpVector;
    const FVector X=FVector::CrossProduct(Axis,Reference).GetSafeNormal();
    const FVector Y=FVector::CrossProduct(Axis,X);
    const FVector Taper=Axis*((Root-End)/(B-A).Size());
    const int32 Base=Bark.Positions.Num();
    for(int32 I=0;I<Facets;++I){
        const double Angle=Seed+2.*UE_DOUBLE_PI*I/Facets;
        const FVector V=X*FMath::Cos(Angle)+Y*FMath::Sin(Angle);
        const FVector N=(V+Taper).GetSafeNormal();
        Bark.Positions.Add((A+V*Root)*100.);
        Bark.Positions.Add((B+V*End)*100.);
        Bark.Normals.Add(N);
        Bark.Normals.Add(N);
        const int32 L=Base+2*I,R=Base+2*((I+1)%Facets);
        Bark.Indices.Append({L,L+1,R+1,L,R+1,R});
    }
}

struct FNoBranches { void operator()(const FVector&,double,double,double,double) const {} };
struct FAllowPlanting { bool operator()(double,double,double)const{return false;} };
struct FNoSpecimen { bool operator()(const FVector&,double,double,double,double) const {return false;} };
template<class Emit=FNoBranches,class EmitCrown=FNoBranches,class Blocked=FAllowPlanting,class Ground=FNoPlantGround,class Detailed=FNoSpecimen>
void AddTrees(const shsim::Circuit& Circuit, FSurface& Graphite, FSurface& Foliage,
              FSurface& LeafShade, FSurface& LeafLight, FSurface& Bark, Emit Decorate=Emit{},EmitCrown Skyline=EmitCrown{},
              Blocked Exclude=Blocked{},const Ground* Soil=nullptr,Detailed Replace=Detailed{})
{
    // Plant in loose rows. Test clearance against the nearest road, which
    // can be the opposite side of a hairpin, as well as the seating blocks.
    int32 Planted = 0,YoungTrees=0;
    auto Tree = [&](double S, double Offset, int32 Seed)
    {
        FVector Base = At(Circuit.at(S),Offset,0.);
        if(FMath::Abs(Base.X)<156. && Base.Y>125. && Base.Y<215.)return;
        const auto Nearest = Circuit.project(Base.X,Base.Y);
        const double D = FMath::Abs(Nearest.offset), T = Nearest.s;
        if ((T>4900. && T<5180. && Nearest.offset>0. && D<65.) || D<32. || ((T<225. || T>5180.) && D<72.)) return;
        if (D<61. && ((T>440. && T<565.) || (T>1365. && T<1560.) ||
                      (T>2980. && T<3102.) || (T>4360. && T<4790.))) return;
        // Limit secondary details to the inner shelterbelts.
        if (Planted>=650) return;
        if(Soil)Base.Z=Soil->Height(Base.X,Base.Y);
        const double P = Seed*2.39996;
        const bool Narrow=Seed%6==1 || Seed%11==4;
        const double Size=10.8+3.3*FMath::Sin(P)+1.92*FMath::Cos(S*.053)+(Narrow ? 2.6 : 0.);
        const double Radius=Size*((Narrow?.19:.31)+.047*FMath::Cos(P*1.71));
        if(Exclude(Base.X,Base.Y,std::max(4.3,Radius*2.1+.76)))return;
        ++Planted;
        // Only substitute the dominant trunk and crown. Keep the same
        // companion sampling, road buffers and building exclusions.
        if(!Replace(Base,Size,Radius,P,S)){
            Decorate(Base,Size,Radius,P,D);
            // Recess the opaque leaf mass behind the individually cut branches.
            const double H=Size*(Narrow?.822:.784);
            const double Spread=Radius*(Narrow?.54:.503);
            const double Solid=Spread*(Narrow?.67:.619);
            const FVector Branch(FMath::Cos(P)*Spread*.72,FMath::Sin(P)*Spread*.72,0.);
            const double Lean=.22+.19*FMath::Sin(P*1.32);
            const double ForkLevel=H*(.282+.054*FMath::Sin(P*4.92));
            const FVector Elbow=Base+Branch*Lean+FVector(0.,0.,ForkLevel);
            const double Stub=.135+.052*FMath::Cos(P*.67);
            const FVector Root(Base.X,Base.Y,Soil?Base.Z-.44:-7.71);
            Sapwood(Bark,Root,Elbow,Stub*1.69,Stub,P,7);
            Sapwood(Bark,Elbow,Base+FVector(0,0,H*.72),Stub,Stub*.35,P,7);
            if(D<90.)for(double Side:{-1.,1.}){
                const double Span=Side*(.86+.23*FMath::Sin(P+Side));
                const FVector Limb=Elbow+Branch*Span+FVector(0.,0.,H*(.21+Side*.048));
                Sapwood(Bark,Elbow,Limb,Stub*.69,Stub*.42,P,5);
                Sapwood(Bark,Limb,Limb+Branch*(Side*.61)+FVector(0,0,H*.152),
                        Stub*.42,Stub*.19,P,4);
            }
            AddLeafClump(Seed%4 ? Foliage : LeafLight,Base+FVector(0,0,H*.79),
                         {Solid,.92*Solid,H*.235},P,false,D<105.);
            AddLeafClump(Seed%3 ? LeafShade : Foliage,Base+Branch+FVector(0,0,H*.67),
                         {Solid*.78,Solid*.85,H*.135},P+.83);
            AddLeafClump(Seed%3 ? Foliage : LeafLight,Base-Branch+FVector(0,0,H*.69),
                         {Solid*.76,Solid*.72,H*.159},P-.51);
            if(D<90.)
            {
                // Anchor the crown within the main ellipsoid, avoiding detached cards.
                AddLeafClump(Seed%3 ? Foliage : LeafLight,
                    Base+Branch*.46+FVector(0,0,H*.905),
                    {Solid*.58,Solid*.51,H*.131},P+.29);
            }
            const int32 Boughs=D<77. ? 10 : D<98. ? 6 : 0;
            for(int32 J=0;J<Boughs;++J)
            {
                const double A=P+J*2.399963;
                const double Band=(J%3==0 ? .643 : J%3==1 ? .762 : .951)+.036*FMath::Sin(A*1.971);
                const double TwigR=Solid*(J%3==2?.47:.91);
                const FVector Outer=Base+FVector(FMath::Cos(A)*TwigR,FMath::Sin(A)*TwigR,H*Band);
                FSurface& Leaves=J%3==0 ? LeafShade : (J+Seed)%3==1 ? Foliage : LeafLight;
                AddBough(Leaves,Outer,A,Solid*(.272+.087*FMath::Cos(P+J*1.6)),
                         J%3==0?-.46:(Narrow?.83:.38),P+J*1.73);
            }
            if(Seed%4==0 || (D<72. && Seed%2))
            {
                // Uneven sunlit crown, broken outer contour and a shaded fork.
                const FVector Fork=Elbow+(Base+FVector(0,0,H*.72)-Elbow)*.26;
                Sapwood(Bark,Fork,Fork+FVector(-Branch.Y,Branch.X,H*.23),.072,.031,P,4);
                const FVector Tuft(-Branch.Y,Branch.X,H*.71);
                AddLeafClump(Seed%3 ? LeafShade : Foliage,Base+Tuft,
                    {Solid*.69,Solid*.68,H*.139},P+.35);
            }
            if(Seed%2==0 || D<72.)
            {
                // Spreading colonies grow on the sunny side of successive trunks.
                // Skip some altogether to keep sight lines through the woodland.
                const double Light=.5+.5*FMath::Cos(P*.77+S*.039);
                const double SpreadX=.79+.55*Spread+.34*Light;
                const double SpreadY=.77+.42*Spread;
                const double Stature=.46+.48*Light+.12*FMath::Cos(P);
                FVector Hedge=Base+Branch*(1.23+.64*FMath::Sin(P*.83));
                if(Soil)Hedge.Z=Soil->Height(Hedge.X,Hedge.Y);
                Hedge.Z+=Stature*.19;
                AddLeafClump(Seed%3 ? LeafShade : Foliage,Hedge,
                             {SpreadX,SpreadY,Stature},P*.65,true,false,Soil);
                if(D<70.)for(int32 J=0;J<3;++J){
                    const double A=P+2.09*J+.42*FMath::Sin(P+J);
                    FVector Shoot=Hedge+FVector(.58*SpreadX*FMath::Cos(A),.57*SpreadY*FMath::Sin(A),0.);
                    if(Soil)Shoot.Z=Soil->Height(Shoot.X,Shoot.Y)+Stature*.19;
                    AddBough(J%2?Foliage:LeafLight,Shoot+FVector(0.,0.,Stature*.55),
                             A,.4+.39*Stature,.05+.28*FMath::Cos(A),A*3.4);
                }
            }
        }
        // Small companion trees grow in discontinuous groups on the back
        // slope. Check each individual reservation against both the plan
        // and the closest bend, including inside the tight return loops.
        if(Seed<545 && YoungTrees<245 && D>38. && T>263. && T<5140. &&
           FMath::Sin(T*.0271)+.46*FMath::Cos(P*1.27)>-.39){
            const auto Frame=Circuit.at(T);
            const FVector Along(FMath::Cos(Frame.yaw),FMath::Sin(Frame.yaw),0.);
            const FVector Away=FVector(-Along.Y,Along.X,0.)*(Nearest.offset>0.?1.:-1.);
            for(int32 J=0;J<1+(Seed%4==1) && YoungTrees<245;++J){
                const double A=P*.76+J*1.91;
                const double High=6.56+1.66*FMath::Sin(A)+.14*Size;
                const double Wide=High*(.291+.049*FMath::Cos(A*2.33));
                FVector Foot=Base+Away*(6.21+J*6.6+1.41*FMath::Cos(P))+
                    Along*(4.31*FMath::Sin(A*1.17)+2.03*J);
                const auto Near=Circuit.project(Foot.X,Foot.Y);
                const double U=Near.s;
                const bool Seating=(U>435. && U<570.) || (U>1360. && U<1565.) ||
                    (U>2975. && U<3107.) || (U>4355. && U<4795.);
                if(FMath::Abs(Near.offset)<D+2. || FMath::Abs(Near.offset)<(Seating?61.:44.) ||
                   (FMath::Abs(Foot.X)<170. && Foot.Y>111. && Foot.Y<223.) ||
                   Exclude(Foot.X,Foot.Y,Wide*2.1+.75))continue;
                if(Soil)Foot.Z=Soil->Height(Foot.X,Foot.Y);
                AvenueWood(Bark,Foot-FVector::UpVector*.39,
                           Foot+FVector(.15*FMath::Cos(A),.13*FMath::Sin(A),High*.65),
                           .137,.055,A,5);
                AddLeafClump(J?LeafShade:Foliage,Foot+FVector::UpVector*(High*.65),
                             {Wide*.45,Wide*.37,High*.207},A);
                Decorate(Foot,High,Wide,A,121.);
                ++YoungTrees;
            }
        }
    };

    // Two uneven shelterbelts hide the horizon gap between the close trees
    // and the Jiading skyline. Each strip has independent depth and height.
    for(int32 Belt=0;Belt<2;++Belt)
    {
        constexpr int32 Count=830;
        auto TreeLine=[&](int32 K,double Level)
        {
            const double T=(2.*UE_DOUBLE_PI/Count)*(K%Count)+.142*Belt;
            const double Depth=1.+.033*FMath::Sin(23.*T)+.019*FMath::Cos(11.*T)+
                .009*FMath::Sin(103.*T)+Belt*.158+Level*.01;
            // Group taller and shorter runs, with occasional open views
            // through the front line to the older, taller rear canopy.
            const double Opening=FMath::SmoothStep(.51,1.29,
                FMath::Cos(T*17.+Belt*4.5)+.48*FMath::Sin(T*49.));
            const double Height=9.4+Belt*2.4+2.1*FMath::Sin(57.*T)+1.38*FMath::Cos(137.*T)+
                .58*FMath::Cos(331.*T)+1.66*FMath::Sin(9.*T)-(Belt?2.96:6.86)*Opening;
            return FVector(810.*Depth*FMath::Cos(T),303.+828.*Depth*FMath::Sin(T),
                           -7.72+(Height+7.72)*Level);
        };
        bool Clear[Count];
        for(int32 K=0;K<Count;++K){
            const FVector L=TreeLine(K,0.),R=TreeLine(K+1,0.);
            const FVector Centre=(L+R)*.5;
            Clear[K]=!Exclude(Centre.X,Centre.Y,(L-R).Size()*.5+11.);
        }
        // Taper both ends of an interrupted run, sharing exactly the same
        // top vertices across panels to prevent vertical curtains at roads.
        auto Fringe=[&](int32 K){
            double Scale=1.;
            for(int32 N=0;N<4;++N){
                if(Clear[(K+Count-1-N)%Count] && Clear[(K+N)%Count])continue;
                Scale=.22+.201*N;
                break;
            }
            return Scale;
        };
        for(int32 K=0;K<Count;++K)
        {
            if(!Clear[K])continue;
            const double Start=Fringe(K),End=Fringe(K+1);
            const FVector L=TreeLine(K,0.),R=TreeLine(K+1,0.);
            const FVector A=TreeLine(K,.81*Start),B=TreeLine(K+1,.81*End);
            const FVector Towards=FVector(-L.X,303.-L.Y,0.);
            // Keep the opaque core below the leaf skyline. Small clusters
            // use the same masked atlas and batch as the foreground trees.
            for(int32 J=0;J<(Belt?2:3);++J){
                const double T=K*2.39996+J*1.71+32.13*Belt;
                const double F=(J+.52+.19*FMath::Cos(T))/(Belt?2.:3.);
                const double TreeHeight=(5.86+1.72*FMath::Sin(T*.81))*(.36+.32*(Start+End));
                const double Shape=FMath::Sin(T*1.437);
                const FVector Base=A+(B-A)*F+Towards.GetSafeNormal()*(4.2+1.3*FMath::Cos(3.14*T));
                Skyline(Base,TreeHeight*(1.+.29*Shape),3.72-.98*Shape,T,
                        .54+.115*FMath::Cos(T)+.061*Belt);
            }
            // Shorter saplings in irregular patches soften the foot of
            // the distant wall as seen from the opposite bank or above.
            const double Phase=K*2.39996+14.45*Belt;
            if(FMath::Cos(K*.185+1.71*Belt)+.65*FMath::Sin(Phase*1.03)>-.49){
                const FVector Tangent=Towards.GetSafeNormal();
                for(int32 J=0;J<2;++J){
                    const double V=Phase+J*1.95;
                    FVector Out=L+(R-L)*(.24+.46*J)+Tangent*(6.3+3.35*J+1.63*FMath::Cos(V));
                    if(Exclude(Out.X,Out.Y,5.8))continue;
                    Out.Z=(Soil?Soil->Height(Out.X,Out.Y):-7.6)-.56;
                    const double H=5.92+2.08*FMath::Cos(V*.62)+1.48*FMath::Sin(K*.155);
                    Skyline(Out,H+2.*(1-J),3.88+.78*FMath::Sin(V),V+4.71,
                            .44+.078*FMath::Cos(V)+.082*J);
                }
            }
            (Belt ? Foliage : LeafShade).Quad(L,R,B,A,Towards);
            (K%5 && !Belt ? Foliage : LeafLight).Quad(A,B,TreeLine(K+1,End),
                                                     TreeLine(K,Start),Towards);
        }
    }

    // Clipped patches of low planting between the service lane and the apron.
    for(double Side : {-1.,1.})
        for(int32 I=0; I<82; ++I)
        {
            const double S=-249.+I*5.46;
            if(FMath::Abs(S+208.)<17. || FMath::Abs(S-156.)<17.) continue;
            FVector Base=At(Circuit.at(S),Side*(69.7+.47*FMath::Sin(I*1.48)),.22);
            if(Exclude(Base.X,Base.Y,3.94))continue;
            if(Soil)Base.Z=Soil->Height(Base.X,Base.Y)+.14;
            AddLeafClump(I%3 ? Foliage : LeafLight,Base,
                {1.62+.26*FMath::Sin(S),1.24,.57+.13*FMath::Cos(S*1.71)},S*.32,true,false,Soil);
            Decorate(Base,1.19+.21*FMath::Cos(S*1.71),2.31,S*.32,69.7);
        }

    // The garden's east bank is above natural ground. The retaining wall
    // meets a planted berm, with a maintenance path and two staggered rows.
    for(int32 I=0;I<=24;++I)
    {
        const double Pos=(I-12)*12.;
        auto Rim=[](double M) {
            const double X=(M-12.)*12.;
            return FVector(X,205.44-3.5*FMath::Cos(M*.64+.21)-.038*FMath::Abs(X),3.67);
        };
        if(I<24)
        {
            const FVector A=Rim(I),B=Rim(I+1);
            const FVector Walk(0.,3.4,-.11),Bank(0.,12.,-4.2),Foot(0.,16.,-11.);
            Graphite.Quad(A,B,B+Walk,A+Walk,FVector::UpVector);
            Foliage.Quad(A+Walk,B+Walk,B+Bank,A+Bank,FVector(0.,.48,1.));
            Foliage.Quad(A+Bank,B+Bank,B+Foot,A+Foot,FVector(0.,1.7,1.));
        }
        for(int32 Row=0;Row<2;++Row)
        {
            const double P=I*2.39996+Row*1.618;
            FVector Base=Row ? FVector(Pos+2.3*FMath::Sin(P),94.+1.8*FMath::Cos(P),.83)
                : Rim(I)+FVector(0.,6.4+FMath::Cos(P),2.14-3.67);
            if(FMath::Abs(Circuit.project(Base.X,Base.Y).offset)<62.)continue;
            const double H=7.9+2.22*FMath::Cos(P)+.85*FMath::Sin(3.*P);
            const double R=H*(I%4==0?.24:.38);
            if(Exclude(Base.X,Base.Y,R*2.1+.76))continue;
            // The artificial garden sits on a raised terrace above natural terrain.
            if(Soil)Base.Z=Soil->Height(Base.X,Base.Y,Base.Z);
            Sapwood(Bark,{Base.X,Base.Y,-7.7},Base+FVector(.16,.12,H*.69),.236,.085,P,6);
            AddLeafClump(I%3?Foliage:LeafLight,Base+FVector(0.,0.,H*.64),{R*.59,R*.66,H*.31},P);
            AddLeafClump(LeafShade,Base+FVector(R*.29,R*.12,H*.54),{R*.54,R*.5,H*.27},P+.35);
            Decorate(Base,H,R,P,86.);
        }
    }

    // Double rows behind the opening complex and the T11 braking point.
    for (int32 I=0; I<56; ++I)
    {
        Tree(408.+I*6.,-70.-6.*FMath::Sin(I*.35),1000+I);
        Tree(3020.+I*4.,42.+4.*FMath::Sin(I*.41),2000+I);
        Tree(3260.+I*7.,-88.-11.*FMath::Sin(I*.32),3000+I);
    }
    for (int32 I=0;I<36;++I)
    {
        // Close the open end of the back straight with a staggered shelterbelt.
        Tree(4690.+I*5.4,-79.-11.*FMath::Sin(I*.32),3700+I);
    }
    for (int32 I=0; I<545; ++I)
    {
        const double S = 10.*I+2.5*FMath::Sin(I*2.27);
        const double Side = (I/18)%3==1 ? 1. : -1.;
        const double Setback = 51.+10.*FMath::Cos(I*.14)+4.*FMath::Sin(I*1.23);
        Tree(S,Side*((S<225. || S>5180.) ? Setback+38. : Setback),I);
    }
}
