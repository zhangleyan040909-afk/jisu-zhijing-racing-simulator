// Included inside ShanghaiMesh. All geometry is batched by the road materials.
// Dimensions in metres are an architectural approximation, not survey data.
#include "ShanghaiPaddock.inl"

void AddLandmarks(const shsim::Circuit& Circuit, FSurface& White, FSurface& Red,
                  FSurface& Teal, FSurface& Graphite, FSurface& Glass)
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
        if (Bay>=22)
        {
            Block(Graphite,0,26,3.3,6.45,6,3.3);
            Block(White,0,25,7.3,6.45,6.8,1.1);
            Block(Glass,0,18.15,7.3,6.3,.08,.71);
            Block(Red,0,19.9,4.8,6.35,.18,.105);
            for (int32 Row=0; Row<7; ++Row)
            {
                const double Height = 1+Row*.66;
                Block(Row%2 ? White : Graphite,0,-16-Row*1.45,Height,6.4,.72,Height);
            }
        }
        Block(Glass,0,26.,10.25,6.47,5.85,1.85);
        Block(White,0,25.1,12.2,6.5,7.4,.19);
        Block(Graphite,0,18.05,8.34,6.5,.3,.09);
        Block(White,0,19.68,5.83,6.5,.48,.16);
        const bool bTeam = Bay >= 8 && Bay <= 10;
        for (double X : {-6.,0.,6.})
        {
            if (!bTeam) Block(White,X,19.87,2.8,.22,.25,2.85);
            Block(White,X,20.,10.21,.095,.18,1.87);
        }
        for (double X : {-3.,3.})
        {
            if (!bTeam)
            {
                Block(Glass,X,19.94,2.1,2.66,.09,1.86);
                Block(Bay%3==0 ? Teal : Red,X,19.7,4.31,2.68,.09,.26);
            }
            Block(White,X,19.17,5.5,1.56,.14,.085);
        }

        // A recessed commentary level and cantilever over the pit apron.
        Block(Graphite,0,24.81,12.59,6.48,5.12,.14);
        Block(Glass,0,25.32,13.84,6.47,4.04,1.15);
        Block(White,0,24.4,15.06,6.49,5.88,.108);
        Block(Graphite,0,18.54,14.93,6.49,.066,.066);
        for (double X:{-5.,-2.5,0.,2.5,5.})
        {
            Block(Graphite,X,21.22,13.81,.065,.09,1.10);
            Block(White,X,19.78,12.97,.052,.054,.46);
        }
        Block(White,0.,19.78,13.38,6.47,.056,.046);
        Block(Graphite,0.,18.72,8.92,6.47,.05,.049);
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
        Block(Graphite,0.,-31.,-.46,6.51,15.8,.49);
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
            const double H = 11.56+Row*1.14;
            const double Y = -26.15-Row*1.48;
            Block(White,0.,Y,H*.5,6.49,.742,H*.5);
            Block((Bay/3+Row/4)%3 ? Red : Glass,0.,Y+.2,H+.24,5.8,.38,.24);
        }
        Block(Glass,0,-25.38,10.23,6.45,.15,1.15);
        Block(Graphite,0,-25.09,11.36,6.5,.25,.13);
        Block(Graphite,0,-25.16,9.22,6.5,.17,.11);
        for(double X:{-5.8,-2.9,0.,2.9,5.8}) Block(White,X,-25.18,10.27,.035,.063,.99);
        Block(Graphite,0,-15.1,2.54,6.5,.055,.065);
        Block(White,-6.2,-15.1,1.31,.08,.08,1.31);
        Block(Graphite,0.,-47.6,13.42,6.49,2.08,13.42);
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
        Booth(Graphite,0.,8.65,2.74,5.12,.78,.095);
        Booth(I%3==1 ? Teal : Red,0.,8.65,2.9,5.08,.76,.078);
        Booth(Graphite,0.,8.65,1.18,4.82,.31,.164);
        for(double Side:{-1.,1.}) Booth(White,Side*4.62,8.65,1.85,.066,.10,.83);
        for(int32 K=-3;K<=3;++K)
        {
            Booth(Graphite,K*1.25,8.65,1.77,.59,.172,.402);
            Booth(Glass,K*1.25,8.83,1.77,.52,.034,.325);
            Booth(Glass,K*1.25,8.47,1.77,.52,.034,.325);
        }
    }

    // Staggered grid slots and five signal heads below the timing gantry.
    for (int32 Slot=0; Slot<20; ++Slot)
    {
        const double S = shsim::RaceControl::gridStation(Slot+1)+2.45;
        const double Y = shsim::RaceControl::gridLane(Slot+1);
        const auto Nose = Circuit.at(S+.55), Side = Circuit.at(S-.4);
        White.Box(At(Nose,Y,.019),{.07,1.21,.006},Nose.yaw);
        for (double Sign : {-1.,1.})
            White.Box(At(Side,Y+1.15*Sign,.019),{.88,.06,.006},Side.yaw);
    }
    const auto Line = Circuit.at(0.);
    const FVector Front(-FMath::Cos(Line.yaw),-FMath::Sin(Line.yaw),0);
    for (int32 Lamp=-2; Lamp<=2; ++Lamp)
    {
        Graphite.Box(At(Line,Lamp*.95,6.06),{.32,.41,.73},Line.yaw);
        for (double Height : {5.73,6.37})
            Red.Box(At(Line,Lamp*.95,Height)+Front*.34,{.045,.21,.215},Line.yaw);
    }

    // Low skyline clusters at the far end of both straights. Ground extends
    // down to the background plane so gaps cannot show beneath the towers.
    for (int32 I=0; I<59; ++I)
    {
        const FVector Base = I<33
            ? FVector(890.+(I*79)%421,-820.+I*49.,0.)
            : FVector(-1160.+(I-33)*54.,-720.-(I*103)%389,0.);
        if (FMath::Abs(Circuit.project(Base.X,Base.Y).offset)<69.) continue;
        const double H = 9.+(I*17)%19;
        (I%4 ? Glass : White).Box(Base+FVector(0,0,H-3.5),{18,17,H+3.5});
        White.Box(Base+FVector(0,0,2.*H),{18.5,17.5,.9});
        Graphite.Box(Base+FVector(0,0,2.*H+2.),{10.,8.,1.8});
        if (I%3)
        {
            for (double Z=5.; Z<2.*H-2.; Z+=7.)
                Graphite.Box(Base+FVector(0,0,Z),{18.1,17.1,.48});
            White.Box(Base+FVector(9.,0.,H),{1.7,17.35,H});
            if (I%4==1)
            {
                for(double Sign : {-1.,1.})
                {
                    const FVector Mast=Base+FVector(Sign*4.,0.,H*2.+3.);
                    VenueBrace(Graphite,Mast,Mast+FVector(0.,0.,6.),.153);
                    Red.Box(Mast+FVector(0.,0.,6.),{.24,.24,.24});
                }
            }
        }
    }
}

// Each clump has a slightly lobed silhouette and ellipsoid normals. Quad
// may reverse its winding, so recover the actual vertex order after emission.
void AddLeafClump(FSurface& Leaves, FVector Origin, FVector Radii, double Phase, bool bShrub=false)
{
    constexpr double Heights[] = {-.97,-.44,.21,.73,.99};
    constexpr double Widths[] = {.075,.88,1.,.75,.065};
    auto Vertex = [&](int32 Spoke, int32 Ring)
    {
        const double A = Spoke*UE_DOUBLE_PI/3.+Phase+.13*Ring;
        const double R = Widths[Ring]*(.93+.17*FMath::Sin(3.*A+Phase)+.088*FMath::Cos(7.*A-Phase*2.));
        FVector Point = Origin+FVector(Radii.X*R*FMath::Cos(A),Radii.Y*R*FMath::Sin(A),
                                      Radii.Z*(Heights[Ring]+.136*R*FMath::Sin(2.*A+Phase)));
        if (bShrub && Ring==0) Point.Z = -7.1;
        return Point;
    };
    for (int32 K=0; K<6; ++K)
    {
        FVector A = Vertex(K,0), B = Vertex(K+1,0);
        for (int32 Ring=1; Ring<=4; ++Ring)
        {
            const FVector C = Vertex(K+1,Ring), D = Vertex(K,Ring);
            Leaves.Quad(A,B,C,D,(A+B+C+D)*.25-Origin);
            const int32 End = Leaves.Normals.Num();
            for (int32 J=End-4; J<End; ++J)
            {
                const FVector V = Leaves.Positions[J]*.01-Origin;
                Leaves.Normals[J] = FVector(V.X/(Radii.X*Radii.X),V.Y/(Radii.Y*Radii.Y),
                                            V.Z/(Radii.Z*Radii.Z)+.054).GetSafeNormal();
            }
            A = D;
            B = C;
        }
    }
}

void AddTrees(const shsim::Circuit& Circuit, FSurface& Graphite, FSurface& Foliage,
              FSurface& LeafShade, FSurface& LeafLight)
{
    // Plant in loose rows. Test clearance against the nearest road, which
    // can be the opposite side of a hairpin, as well as the seating blocks.
    int32 Planted = 0;
    auto Tree = [&](double S, double Offset, int32 Seed)
    {
        const FVector Base = At(Circuit.at(S),Offset,0.);
        const auto Nearest = Circuit.project(Base.X,Base.Y);
        const double D = FMath::Abs(Nearest.offset), T = Nearest.s;
        if ((T>4900. && T<5180. && Nearest.offset>0. && D<65.) || D<32. || ((T<225. || T>5180.) && D<72.)) return;
        if (D<61. && ((T>440. && T<565.) || (T>1365. && T<1560.) ||
                      (T>2980. && T<3102.) || (T>4360. && T<4790.))) return;
        // Limit secondary details to the inner shelterbelts.
        if (Planted>=650) return;
        ++Planted;
        const double P = Seed*2.39996;
        const double H = 10.8+3.3*FMath::Sin(P)+1.92*FMath::Cos(S*.053);
        const double Spread = H*(.30+.055*FMath::Cos(P*1.71));
        const double Top = Base.Z+H*.67;
        Graphite.Box({Base.X,Base.Y,(Top-7.)*.5},{.16,.16,(Top+7.)*.5},P);
        const FVector Branch(FMath::Cos(P)*Spread*.72,FMath::Sin(P)*Spread*.72,0.);
        AddLeafClump(Seed%4 ? Foliage : LeafLight,Base+FVector(0,0,H*.79),
                     {Spread,.92*Spread,H*.305},P);
        AddLeafClump(Seed%3 ? LeafShade : Foliage,Base+Branch+FVector(0,0,H*.60),
                     {Spread*.8,Spread*.90,H*.24},P+.83);
        AddLeafClump(Seed%3 ? Foliage : LeafLight,Base-Branch+FVector(0,0,H*.69),
                     {Spread*.92,Spread*.76,H*.26},P-.51);
        if(D<90.)
        {
            // Anchor the crown within the main ellipsoid, avoiding detached cards.
            AddLeafClump(Seed%3 ? Foliage : LeafLight,
                Base+Branch*.46+FVector(0,0,H*.955),
                {Spread*.64,Spread*.55,H*.178},P+.29);
        }
        if(Planted%4==0)
        {
            // Uneven sunlit crown, broken outer contour and a shaded fork.
            const FVector Fork=Base+FVector(0,0,H*.39);
            VenueBrace(Graphite,Fork,Fork+Branch+FVector(0,0,H*.23),.084);
            const FVector Tuft(-Branch.Y,Branch.X,H*.71);
            AddLeafClump(Seed%3 ? LeafShade : Foliage,Base+Tuft,
                {Spread*.69,Spread*.68,H*.226},P+.35);
        }
        if (Planted%2==0)
            AddLeafClump(Seed%3 ? LeafShade : Foliage,Base+Branch+FVector(0,0,1.4),
                         {Spread*1.52,Spread*1.21,2.74+.72*FMath::Cos(P)},P*.65,true);
    };

    // Clipped patches of low planting between the service lane and the apron.
    for(double Side : {-1.,1.})
        for(int32 I=0; I<82; ++I)
        {
            const double S=-249.+I*5.46;
            if(FMath::Abs(S+208.)<17. || FMath::Abs(S-156.)<17.) continue;
            const FVector Base=At(Circuit.at(S),Side*69.7,.67);
            AddLeafClump(I%3 ? Foliage : LeafLight,Base,{2.51,2.16,.91},S*.32,true);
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
