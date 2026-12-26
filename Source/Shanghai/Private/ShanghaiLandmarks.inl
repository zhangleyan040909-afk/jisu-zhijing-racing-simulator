// Included inside ShanghaiMesh. All geometry is batched by the road materials.
// Dimensions in metres are an architectural approximation, not survey data.
void AddLandmarks(const shsim::Circuit& Circuit, FSurface& White, FSurface& Red,
                  FSurface& Teal, FSurface& Graphite, FSurface& Glass)
{
    // Two glazed sky galleries. Each rib follows the upswept wing section.
    for (double Station : {-155., 136.})
    {
        const auto Point = Circuit.at(Station);
        const FVector Along(FMath::Cos(Point.yaw),FMath::Sin(Point.yaw),0);
        const auto P = [&](double X, double Y, double Z) { return At(Point,Y,Z)+Along*X; };
        for (int32 Rib=-18; Rib<18; ++Rib)
        {
            const double L = Rib*3., R = L+3.;
            auto Wing = [&](double X, double Y, double Z)
            {
                return P(X-.002*Y*Y,Y,Z+.0019*Y*Y);
            };
            auto Skin = [&](FSurface& Surface, double X1, double Z1, double X2, double Z2, FVector Facing)
            {
                Surface.Quad(Wing(X1,L,Z1),Wing(X1,R,Z1),Wing(X2,R,Z2),Wing(X2,L,Z2),Facing);
            };
            Skin(Graphite,-6.,19.,6.,19.,-FVector::UpVector);
            Skin(White,-8.,25.6,8.,25.6,FVector::UpVector);
            for (double Side : {-1.,1.})
            {
                const FVector Out = Along*Side;
                Skin(White,Side*6.,19.,Side*6.4,19.85,Out);
                Skin(Glass,Side*6.4,19.85,Side*6.4,24.65,Out);
                Skin(White,Side*6.4,24.65,Side*8.,25.6,Out);
                Skin(Red,Side*6.43,20.,Side*6.43,20.25,Out);
                Graphite.Box(Wing(Side*6.42,L,22.25),{.065,.075,2.4},Point.yaw);
            }
            White.Box(Wing(0,L,18.95),{6.,.065,.11},Point.yaw);
        }

        // Glazed drum towers with flared white observation decks.
        for (double Side : {-1.,1.})
        {
            const FVector Axis = P(-4.,Side*46.,0.);
            for (int32 I=0; I<24; ++I)
            {
                auto Radial = [](int32 K)
                {
                    const double A = K*UE_DOUBLE_PI/12.;
                    return FVector(FMath::Cos(A),FMath::Sin(A),0);
                };
                const FVector A = Radial(I), B = Radial(I+1);
                auto Drum = [&](FSurface& Surface, double R0, double Z0, double R1, double Z1)
                {
                    const FVector Lo = Axis+FVector(0,0,Z0), Hi = Axis+FVector(0,0,Z1);
                    Surface.Quad(Lo+A*R0,Lo+B*R0,Hi+B*R1,Hi+A*R1,A+B);
                };
                Drum(Glass,8.,-.1,8.,21.);
                Drum(White,8.,21.,11.,23.7);
                Drum(Glass,11.,23.7,11.,31.2);
                Drum(White,11.,31.2,12.8,32.5);
                Drum(White,12.8,32.5,.05,33.1);
                for (double Level : {6.,10.,14.,18.,26.,29.})
                {
                    const double Radius = Level>21. ? 11.02 : 8.02;
                    Drum(White,Radius,Level,Radius,Level+.25);
                }
            }
        }

        // White lettering on the track-facing fascia, grouped in horizontal runs.
        const int32 Glyphs[8][7] = {
            {15,16,16,14,1,1,30}, {17,17,17,31,17,17,17}, {14,17,17,31,17,17,17},
            {17,25,25,21,19,19,17}, {15,16,16,23,17,17,14}, {17,17,17,31,17,17,17},
            {14,17,17,31,17,17,17}, {31,4,4,4,4,4,31}
        };
        Red.Box(P(-7.35,0.,22.65),{1.05,17.5,3.12},Point.yaw);
        for (int32 Letter=0; Letter<8; ++Letter)
        {
            for (int32 Row=0; Row<7; ++Row)
            {
                const int32 Bits = Glyphs[Letter][Row];
                for (int32 Col=0; Col<5; ++Col)
                {
                    if (!(Bits & (16>>Col))) continue;
                    const int32 Start = Col;
                    while (Col<4 && (Bits & (16>>(Col+1)))) ++Col;
                    const double Left = (Letter*6.+Start-23.5)*.635;
                    const double Right = Left+(Col+1.-Start)*.635;
                    const double Top = 22.65+(3.5-Row)*.635;
                    White.Quad(P(-8.43,Left,Top),P(-8.43,Right,Top),
                               P(-8.43,Right,Top-.635),P(-8.43,Left,Top-.635),-Along);
                }
            }
        }
    }

    // Extend the existing 22 bays past the forward bridge. The canopy's
    // leading edge dips between the two towers and rises at the ends.
    for (int32 Bay=0; Bay<31; ++Bay)
    {
        const double Station = -221.+Bay*13.;
        const auto Point = Circuit.at(Station);
        const FVector Along(FMath::Cos(Point.yaw),FMath::Sin(Point.yaw),0);
        const FVector Right(-Along.Y,Along.X,0);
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
                for (int32 Door=0; Door<4; ++Door)
                    Block(Graphite,X,19.81,.72+Door*.87,2.67,.05,.031);
            }
            Block(White,X,19.17,5.5,1.56,.14,.085);
        }

        // Individual seat backs face the grid. Keep the aisles and guard rails
        // visible in the low sweep past the front rows of the main grandstand.
        if (Bay>=2 && Bay<=20)
        {
            for (int32 Row=0;Row<12;++Row)
            {
                const double Deck=Row<7 ? 2.+1.32*Row : 11.56+1.14*(Row-7);
                const double Y=Row<7 ? -16.-1.45*Row : -26.15-1.48*(Row-7);
                Block(Graphite,0.,Y+.12,Deck+.13,5.91,.21,.082);
                for (int32 Col=0;Col<21;++Col)
                {
                    const double X=(Col-10)*.555;
                    FSurface& Seat=(Col+Row*2+Bay*6)%18<4 ? White : ((Bay+Row/3)%3 ? Red : Glass);
                    Block(Seat,X,Y-.24,Deck+.43,.226,.069,.342);
                    Block(Seat,X,Y+.025,Deck+.25,.225,.227,.062);
                }
                for (double Side : {-1.,1.})
                {
                    Block(Graphite,Side*5.98,Y,Deck+.43,.032,.032,.49);
                    Block(Graphite,Side*5.98,Y,Deck+.92,.032,.7,.028);
                }
            }
        }

        // Upper spectator tier, aisle, structure and curved canopy.
        for (int32 Row=0; Row<5; ++Row)
        {
            const double Height = 5.78+Row*.57;
            const double Side = -26.15-Row*1.48;
            Block(White,0,Side,Height,6.48,.742,Height);
            Block((Bay+Row)%3 ? Red : Glass,0,Side+.2,Height*2.,5.8,.38,.28);
        }
        Block(Graphite,0,-15.1,2.54,6.5,.055,.065);
        Block(White,-6.2,-15.1,1.31,.08,.08,1.31);
        Block(White,0,-34.,10.6,.58,.58,10.7);
        auto Roof = [&](double X, double Y, double Z)
        {
            const double Arch = (Station+X+12.)/180.;
            return At(Point,Y,Z+2.75*Arch*Arch)+Along*X;
        };
        auto Panel = [&](FSurface& Surface, double Y1, double Z1, double Y2, double Z2, FVector Out)
        {
            Surface.Quad(Roof(-6.5,Y1,Z1),Roof(6.5,Y1,Z1),Roof(6.5,Y2,Z2),Roof(-6.5,Y2,Z2),Out);
        };
        Panel(White,-39.,21.,-13.,18.45,FVector::UpVector);
        Panel(Graphite,-39.,20.6,-13.,17.5,-FVector::UpVector);
        Panel(White,-13.,17.71,-13.,18.45,Right);
        Panel(Red,-13.,17.46,-13.,17.71,Right);
        Panel(Glass,-35.,16.,-35.,20.6,Right);
        for (int32 J=0; J<14; ++J)
        {
            const double Y=-13.28-J*1.63;
            const double Z=17.32+(Y+13.)*(-3.1/26.);
            const auto A=Roof(-6.5,Y,Z), B=Roof(6.5,Y,Z);
            const FVector Normal(0,0,.145);
            White.Quad(A,B,B+Normal,A+Normal,Right);
            if (J%3==0)
                White.Quad(A,B,B-Right*.16,A-Right*.16,-FVector::UpVector);
        }
        for (int32 Frame=0; Frame<6; ++Frame)
        {
            const double X=-6.42+Frame*2.166;
            Block(Graphite,X,18.02,7.28,.038,.085,.87);
            Block(Graphite,X,20.02,10.22,.045,.16,1.79);
        }
        Block(White,0,-34.,20.,.36,.46,4.65);
        White.Quad(Roof(0,-34.,17.7),Roof(0,-13.,17.32),Roof(0,-13.,17.52),
                   Roof(0,-34.,20.23),Along);
        if (Bay%2==0)
        {
            Block(Graphite,0,-12.7,6.3,.09,.09,6.39);
            Block(Graphite,0,-12.13,12.5,.17,.73,.14);
            Block(White,0,-11.55,12.35,.34,.36,.12);
            Block(White,0,24.,14.2,.045,.045,2.1);
            Block(Bay%4 ? Teal : Red,1.24,24.,15.65,1.25,.04,.59);
        }
    }

    // Staggered grid slots and five signal heads below the timing gantry.
    for (int32 Slot=0; Slot<20; ++Slot)
    {
        const double S = 83.-Slot*8.;
        const double Y = Slot%2 ? -3.85 : 3.85;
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
        const double H = 12.+(I*17)%30;
        (I%4 ? Glass : White).Box(Base+FVector(0,0,H-3.5),{18,17,H+3.5});
        White.Box(Base+FVector(0,0,2.*H),{18.5,17.5,.9});
        Graphite.Box(Base+FVector(0,0,2.*H+2.),{10.,8.,1.8});
        if (I%3)
        {
            for (double Z=5.; Z<2.*H-2.; Z+=7.)
                Graphite.Box(Base+FVector(0,0,Z),{18.1,17.1,.48});
            White.Box(Base+FVector(9.,0.,H),{1.7,17.35,H});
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
        const double R = Widths[Ring]*(1.+.13*FMath::Sin(3.*A+Phase));
        FVector Point = Origin+FVector(Radii.X*R*FMath::Cos(A),Radii.Y*R*FMath::Sin(A),
                                      Radii.Z*(Heights[Ring]+.095*R*FMath::Sin(2.*A)));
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
        if (D<32. || ((T<225. || T>5180.) && D<72.)) return;
        if (D<61. && ((T>440. && T<565.) || (T>1365. && T<1560.) ||
                      (T>2980. && T<3102.) || (T>4460. && T<4800.))) return;
        // At most 650 x (6 trunk + 72 canopy + 12 average shrub) quads.
        if (Planted>=650) return;
        ++Planted;
        const double P = Seed*2.39996;
        const double H = 11.7+2.6*FMath::Sin(P)+2.2*FMath::Cos(S*.053);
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
        if (Planted%2==0)
            AddLeafClump(Seed%3 ? LeafShade : Foliage,Base+Branch+FVector(0,0,1.4),
                         {Spread*1.52,Spread*1.21,2.74+.72*FMath::Cos(P)},P*.65,true);
    };

    // Double rows behind the opening complex and the T11 braking point.
    for (int32 I=0; I<56; ++I)
    {
        Tree(408.+I*6.,-63.-7.*FMath::Sin(I*.35),1000+I);
        Tree(3020.+I*4.,42.+4.*FMath::Sin(I*.41),2000+I);
        Tree(3260.+I*7.,-88.-11.*FMath::Sin(I*.32),3000+I);
    }
    for (int32 I=0; I<545; ++I)
    {
        const double S = 10.*I+2.5*FMath::Sin(I*2.27);
        const double Side = (I/18)%3==1 ? 1. : -1.;
        const double Setback = 51.+10.*FMath::Cos(I*.14)+4.*FMath::Sin(I*1.23);
        Tree(S,Side*((S<225. || S>5180.) ? Setback+38. : Setback),I);
    }
}
