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
        for (double X : {-6.,0.,6.})
        {
            Block(White,X,19.87,2.8,.22,.25,2.85);
            Block(White,X,20.,10.21,.095,.18,1.87);
        }
        for (double X : {-3.,3.})
        {
            Block(Glass,X,19.94,2.1,2.66,.09,1.86);
            Block(Bay%3==0 ? Teal : Red,X,19.7,4.31,2.68,.09,.26);
            Block(White,X,19.17,5.5,1.56,.14,.085);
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

void AddTrees(const shsim::Circuit& Circuit, FSurface& Graphite, FSurface& Foliage)
{
    // Deterministic spacing keeps trees stable across restarts. Check the
    // nearest section too, so no trunk appears in a neighbouring hairpin.
    for (int32 I=0; I<310; ++I)
    {
        const double S = 17.55*I+(I*5)%7;
        const double Side = I%2 ? -1. : 1.;
        const double Distance = 43.+(I*37)%45;
        if ((S<225. || S>5180.) && Distance<70.) continue;
        const FVector Base = At(Circuit.at(S),Side*Distance,0);
        if (FMath::Abs(Circuit.project(Base.X,Base.Y).offset)<32.) continue;
        const double H = 6.5+((I*31)%23)*.28;
        const double CrownBase = Base.Z+H*.44;
        Graphite.Box({Base.X,Base.Y,(CrownBase-7.)*.5},{.18,.18,(CrownBase+7.)*.5});
        auto Crown = [&](int32 K, double Radius, double Level)
        {
            const double Angle = K*UE_DOUBLE_PI/3.+I*.31;
            return Base+FVector(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,Level)*H;
        };
        for (int32 K=0; K<6; ++K)
        {
            const FVector Out = Crown(K,1.,0.)-Base;
            const FVector A = Crown(K,.365,.61), B = Crown(K+1,.365,.61);
            Foliage.Quad(Crown(K,.19,.31),Crown(K+1,.19,.31),B,A,Out);
            Foliage.Quad(A,B,Crown(K+1,.24,.87),Crown(K,.24,.87),Out);
            Foliage.Quad(Crown(K,.24,.87),Crown(K+1,.24,.87),
                         Crown(K+1,.005,1.),Crown(K,.005,1.),FVector::UpVector);
        }
    }
}
