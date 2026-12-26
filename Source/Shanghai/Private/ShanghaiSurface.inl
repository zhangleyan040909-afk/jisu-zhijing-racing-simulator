// Included inside ShanghaiMesh. Parameters and all local vertices are in metres.
struct FTrackLayers
{
    FSurface Worn, Rubber, Scuff, Apron, Runoff, Gravel, Rail, Turf;
};

// A visual rubber line, independent of driving aids. Each knot gives an
// estimated racing line as a signed fraction of the local half-width.
double GrooveAt(double Station)
{
    struct FKnot { double S, Lateral; };
    static constexpr FKnot Line[] = {
        {0.,0.},{365.,-.63},{463.,-.67},{569.,.58},{690.,-.33},
        {794.,.69},{894.,-.68},{975.,-.32},{1020.,-.52},{1165.,.52},
        {1350.,.37},{1460.,-.66},{1530.,-.69},{1581.,.70},{1648.,-.57},
        {1770.,.35},{2023.,-.62},{2180.,.23},{2338.,.55},{2480.,.66},
        {2548.,-.68},{2600.,.28},{2655.,-.60},{2820.,.48},{3096.,.65},
        {3142.,-.70},{3214.,.65},{3310.,.17},{3455.,.61},{3580.,-.60},
        {3920.,-.20},{4515.,-.62},{4748.,-.68},{4795.,.70},{4838.,-.43},
        {4874.,.30},{4970.,.55},{5118.,.60},{5164.,-.64},{5285.,.36},
        {5451.,0.}
    };
    const FKnot* Last = &Line[0];
    for (const FKnot& Key : Line)
    {
        if (Station < Key.S)
        {
            const double T = (Station-Last->S)/(Key.S-Last->S);
            return Last->Lateral+(Key.Lateral-Last->Lateral)*T*T*(3.-2.*T);
        }
        Last = &Key;
    }
    return 0.;
}

void AddTrackBed(const shsim::Circuit& Circuit, FSurface& Grass, FSurface& Road,
                 FSurface& White, FSurface& Red, FSurface& Teal, FTrackLayers& Layers)
{
    Grass.Quad({-2600,-2600,-7},{2600,-2600,-7},{2600,2600,-7},
               {-2600,2600,-7},FVector::UpVector);

    // Subdivide tight bends at one metre. Keep the ends of the runoffs on
    // the three-metre chords of the collision walls, even when subdividing.
    for (int32 Metre=0; Metre<shsim::Circuit::Length; )
    {
        const int32 I = Metre/3;
        const double Cell = I*3., S = Metre;
        const auto Start = Circuit.at(Cell), End = Circuit.at(Cell+3.);
        const int32 Step = FMath::Abs(FMath::Sin(End.yaw-Start.yaw))>.04 ? 1 : 3;
        Metre += Step;
        const auto A = Circuit.at(S), B = Circuit.at(S+Step);
        const double WA = shsim::surfaceAt(A.station,0.).halfWidth;
        const double WB = shsim::surfaceAt(B.station,0.).halfWidth;
        const double LineA = WA*GrooveAt(A.station);
        const double LineB = WB*GrooveAt(B.station);
        auto Vertex = [&](const shsim::TrackPoint& Point, double D, double T)
        {
            if (Step==3 || FMath::Abs(D)<18.5) return At(Point,D,0);
            return At(Start,D,0)*(1.-T)+At(End,D,0)*T;
        };
        auto Strip = [&](FSurface& Skin, double A0, double A1, double B0, double B1)
        {
            const double T0 = (S-Cell)/3., T1 = (S+Step-Cell)/3.;
            Skin.Quad(Vertex(A,A0,T0),Vertex(A,A1,T0),Vertex(B,B1,T1),Vertex(B,B0,T1),FVector::UpVector);
        };
        const bool bPit = shsim::pitPavement(S);
        const bool bBraking = (S>=395. && S<500.) || (S>=1430. && S<1565.) ||
                              (S>=2999. && S<3124.) || (S>=4610. && S<4780.);
        Strip(Layers.Worn,LineA-.63,LineA+.63,LineB-.63,LineB+.63);
        for (int32 Side : {-1,1})
        {
            const double DA = Side*WA, DB = Side*WB;
            const double Tyre = 1.07+.043*FMath::Sin(S*.063);
            const double NextTyre = 1.07+.043*FMath::Sin((S+Step)*.063);
            Strip(bBraking ? Layers.Scuff : Layers.Rubber,
                  LineA+Side*.63,LineA+Side*Tyre,LineB+Side*.63,LineB+Side*NextTyre);
            Strip(Layers.Worn,LineA+Side*Tyre,LineA+Side*1.6,LineB+Side*NextTyre,LineB+Side*1.6);
            Strip(Road,LineA+Side*1.6,DA-Side*.17,LineB+Side*1.6,DB-Side*.17);
            const bool bLane = bPit && Side>0;
            const bool bDashed = bLane && S>=150. && S<5160. && I%3!=0;
            Strip(bDashed ? Road : White,DA-Side*.17,DA,DB-Side*.17,DB);
            if (bLane)
            {
                Strip(Layers.Apron,DA,11.,DB,11.);
                Strip(Road,11.,13.91,11.,13.91);
                Strip(I%4==0 ? Teal : Road,13.91,14.09,13.91,14.09);
                Strip(Road,14.09,17.85,14.09,17.85);
                Strip(White,17.85,18.,17.85,18.);
                Strip(Layers.Apron,18.,18.5,18.,18.5);
                continue;
            }

            const double Strength = shsim::kerbZone(S+.5*Step,Side);
            const bool bKerb = Strength>.06;
            FSurface& Shoulder = bKerb ? (I%2 ? White : Red) : Layers.Apron;
            // Four spans capture the parabolic kerb and its 55 cm crest.
            const int32 Divisions = (Strength>0. || shsim::kerbZone(S,Side)>0. ||
                                     shsim::kerbZone(S+Step,Side)>0.) ? 4 : 1;
            for (int32 Rib=0; Rib<Divisions; ++Rib)
            {
                const double D0 = Side*1.10*Rib/Divisions;
                const double D1 = Side*1.10*(Rib+1)/Divisions;
                Strip(Shoulder,DA+D0,DA+D1,DB+D0,DB+D1);
            }
            const bool bOutside = shsim::hasRunoff(S,Side);
            const double Outer = Side*((S>=5181. || S<282.) ? 13. : 19.);
            Strip((bKerb || bOutside) ? Layers.Runoff : Grass,
                  DA+Side*1.10,Side*10.,DB+Side*1.10,Side*10.);
            if (bOutside)
            {
                Strip(Layers.Runoff,Side*10.,Side*12.3,Side*10.,Side*12.3);
                Strip(White,Side*12.3,Side*12.45,Side*12.3,Side*12.45);
                Strip(Layers.Apron,Side*12.45,Side*14.,Side*12.45,Side*14.);
                Strip(Layers.Gravel,Side*14.,Outer,Side*14.,Outer);
            }
            else
            {
                Strip((I/8)%2 ? Grass : Layers.Turf,Side*10.,Outer,Side*10.,Outer);
            }
        }
    }
}

void AddTrackWalls(const shsim::Circuit& Circuit, FSurface& White, FSurface& Red,
                   FSurface& Graphite, FSurface& Rail)
{
    for (const auto& Wall : shsim::wallsFor(Circuit))
    {
        const bool bCap = Wall.kind==shsim::WallKind::EndCap;
        const bool bDivider = Wall.kind==shsim::WallKind::PitDivider;
        // Preserve exact collision XY, including end caps and angled pit panels.
        auto Endpoint = [&](const shsim::WallPoint& End, double Station)
        {
            const auto Axis = Circuit.at(Station);
            const double D = (End.y-Axis.y)*FMath::Cos(Axis.yaw)
                           - (End.x-Axis.x)*FMath::Sin(Axis.yaw);
            return FVector(End.x,End.y,shsim::surfaceAt(Axis.station,D).z);
        };
        const FVector A = Endpoint(Wall.a,Wall.station-(bDivider ? 5.04 : 0.));
        const FVector B = Endpoint(Wall.b,Wall.station+(bCap ? 0. : bDivider ? 5.04 : 3.));
        const FVector Span = B-A;
        const double Angle = FMath::Atan2(Span.Y,Span.X);
        const FVector Center = (A+B)*.5;
        if (bDivider)
        {
            const double HalfLength = Span.Size()*.5;
            White.Box(Center+FVector(0,0,.50),{HalfLength,Wall.radius-1.,.55},Angle);
            (Wall.station%40<10 ? Red : Graphite).Box(Center+FVector(0,0,.80),
                {HalfLength,.346,.16},Angle);
            Graphite.Box(Center+FVector(0,0,2.),{.045,.045,1.},Angle);
            Graphite.Box(Center+FVector(0,0,2.95),{HalfLength,.055,.055},Angle);
            continue;
        }
        const bool bService = Wall.kind==shsim::WallKind::PitOuter;
        const bool bBox = bService && Wall.station>=5328 && Wall.station<=5364;
        const FVector Top(0,0,bService ? .74 : 1.12);
        const double Sign = bCap && Wall.station!=282 ? -Wall.side : Wall.side;
        const FVector Inward = FVector(Span.Y,-Span.X,0).GetSafeNormal()*Sign;
        const FVector Back = -Inward*.38;
        const bool bColour = (Wall.station/36)%4==1;
        FSurface& Face = bService ? Graphite : ((bCap || bColour) ? Red : White);
        if (bBox)
        {
            // Open rail across the team apron. Keep its face exactly on the
            // simulated collision wall and leave a clear view under the rail.
            const FVector Up(0,0,1);
            for(double H : {.12,.70})
                Rail.Box(Center+Back*.19+Up*H,{Span.Size()*.5,.070,.045},Angle);
            Graphite.Box(A+Back*.19+Up*.35,{.066,.066,.39},Angle);
            Red.Box(A+Back*.19+Up*.59,{.071,.071,.042},Angle);
            continue;
        }
        Face.Quad(A,B,B+Top,A+Top,Inward);
        Graphite.Quad(A+Top,B+Top,B+Top+Back,A+Top+Back,FVector::UpVector);
        Rail.Quad(A+Back+Top,B+Back+Top,{B.X+Back.X,B.Y+Back.Y,-7.1},
                  {A.X+Back.X,A.Y+Back.Y,-7.1},-Inward);
        if (bService || bCap) continue;

        // Open catch fence with tension cables and a short inward cant.
        const FVector Foot = Back*.43+Top;
        const FVector Tip = Foot+FVector(0,0,2.50);
        const FVector Lip = Tip+Inward*.43+FVector(0,0,.44);
        for (double H : {.51,1.17,1.83,2.49})
        {
            const FVector Shift = Foot+FVector(0,0,H);
            // Bundle the tension wires so distant spans survive sub-pixel sampling.
            const FVector Width(0,0,.048);
            Rail.Quad(A+Shift,B+Shift,B+Shift+Width,A+Shift+Width,Inward);
        }
        Rail.Quad(A+Lip,B+Lip,B+Lip+FVector(0,0,.056),A+Lip+FVector(0,0,.056),Inward);
        if (Wall.station%6==0)
        {
            Rail.Box(A+Foot+FVector(0,0,1.24),{.047,.047,1.27},Angle);
            const FVector W = Span.GetSafeNormal()*.05;
            Rail.Quad(A+Tip-W,A+Tip+W,A+Lip+W,A+Lip-W,Inward);
        }
    }
}

void AddDistanceBoards(const shsim::Circuit& Circuit, FSurface& White,
                       FSurface& Red, FSurface& Graphite)
{
    // Boards are attached to the catch fence, outside the collision envelope.
    for (int32 Turn : {1,6,11,14})
    {
        const int32 Side = Turn==11 ? 1 : -1;
        for (int32 Distance=50; Distance<=(Turn==14 ? 200 : 150); Distance+=50)
        {
            const double S = shsim::Circuit::TurnS[Turn-1]-Distance;
            const auto Point = Circuit.at(S);
            const FVector Pole = At(Point,Side*19.45,0.);
            const FVector ToDriver = At(Circuit.at(S-55.),0,0)-Pole;
            const double Yaw = FMath::Atan2(-ToDriver.Y,-ToDriver.X);
            const FVector Face(-FMath::Cos(Yaw),-FMath::Sin(Yaw),0);
            const FVector Across(Face.Y,-Face.X,0);
            const FVector Center = Pole+FVector(0,0,4.96);
            Graphite.Box(Pole+FVector(0,0,2.56),{.095,.095,2.65},Yaw);
            Graphite.Box(Center,{.125,1.85,1.11},Yaw);
            White.Box(Center+Face*.13,{.02,1.78,1.04},Yaw);
            Red.Box(Center+Face*.16+FVector(0,0,-.95),{.012,1.78,.086},Yaw);
            // Seven-segment numerals remain readable at speed.
            auto Digit = [&](int32 Value, double X)
            {
                const int32 Bits = Value==0 ? 0x3f : Value==1 ? 0x06 : Value==2 ? 0x5b : 0x6d;
                const FVector Origin = Center+Face*.17+Across*X+FVector(0,0,.085);
                constexpr double Dots[][2] = {{0,.72},{.34,.36},{.34,-.36},
                                               {0,-.72},{-.34,-.36},{-.34,.36},{0,0}};
                for (int32 J=0; J<7; ++J)
                {
                    if (!(Bits&(1<<J))) continue;
                    const FVector Mid = Origin+Across*Dots[J][0]+FVector(0,0,Dots[J][1]);
                    const FVector U = Across*(Dots[J][0]==0. ? .425 : .085);
                    const FVector V(0,0,Dots[J][0]==0. ? .085 : .36);
                    Graphite.Quad(Mid-U-V,Mid+U-V,Mid+U+V,Mid-U+V,Face);
                }
            };
            if (Distance>=100) Digit(Distance/100,-1.12);
            Digit((Distance/10)%10,Distance>=100 ? 0. : -.56);
            Digit(0,Distance>=100 ? 1.12 : .56);
        }
    }
}

void AddTyreMarks(const shsim::Circuit& Circuit, FSurface& Rubber, FSurface& Scuff)
{
    // A few interrupted pairs of lock-up marks, not a painted guidance line.
    auto Trace = [&](double Start, int32 Segments, double Bias, double Drift)
    {
        for (int32 J=0; J<Segments; ++J)
        {
            if ((J+Segments)%13==0) continue;
            const auto A = Circuit.at(Start+3.*J), B = Circuit.at(Start+3.*J+3.);
            auto D = [&](const shsim::TrackPoint& Point, double T)
            {
                return shsim::surfaceAt(Point.station,0.).halfWidth*GrooveAt(Point.station)
                     + Bias+Drift*T*T;
            };
            const double Ax = D(A,double(J)/Segments), Bx = D(B,double(J+1)/Segments);
            for (double Tyre : {-.80,.80})
            {
                const double W = .09+.035*FMath::Cos(J*.6+Tyre);
                FSurface& Ink = (J<3 || J>Segments-4) ? Rubber : Scuff;
                Ink.Quad(At(A,Ax+Tyre-W,.009),At(A,Ax+Tyre+W,.009),
                         At(B,Bx+Tyre+W,.009),At(B,Bx+Tyre-W,.009),FVector::UpVector);
            }
        }
    };
    Trace(408.,21,.72,-1.18);
    Trace(717.,19,.38,-.92);
    Trace(1479.,26,-.30,.81);
    Trace(1506.,15,.86,-.48);
    Trace(3036.,24,-.78,1.43);
    Trace(4611.,39,.66,-.90);
    Trace(4692.,27,1.33,-2.06);
    Trace(4737.,14,-.58,1.12);

    for (int32 Slot=0; Slot<20; ++Slot)
    {
        const double Start = 83.-Slot*8.;
        const double Y = Slot%2 ? -3.85 : 3.85;
        const auto A = Circuit.at(Start-3.5), B = Circuit.at(Start+.7+Slot%4);
        for (double Tyre : {-.8,.8})
        {
            Rubber.Quad(At(A,Y+Tyre-.15,.008),At(A,Y+Tyre+.15,.008),
                        At(B,Y+Tyre+.035,.008),At(B,Y+Tyre-.035,.008),FVector::UpVector);
        }
    }
}

void AddBanks(const shsim::Circuit& Circuit, FSurface& Grass, FSurface& Turf,
              FSurface& White, FSurface& Red, FSurface& Glass, FSurface& Rail)
{
    // Outside bends only. Separate banks keep the crest clear of the adjacent
    // ribbons through T2/T3 and inside the tight T6 and T14 hairpins.
    struct FBank { int32 Start, End, Side; };
    for (const FBank& Bank : {FBank{294,714,-1},FBank{1320,1800,-1},
                               FBank{3090,3174,1},FBank{3240,3540,-1},
                               FBank{3702,4278,-1},FBank{4398,4998,-1}})
    {
        for (int32 S=Bank.Start; S<Bank.End; S+=6)
        {
            const auto A = Circuit.at(S), B = Circuit.at(S+6.);
            auto Ridge = [&](const shsim::TrackPoint& Point, double D, double H)
            {
                // Blend back to the distant ground at the far side of a bank.
                const double Blend = FMath::Sin(UE_DOUBLE_PI*(Point.station-Bank.Start)/(Bank.End-Bank.Start));
                FVector Vertex = At(Point,D*Bank.Side,0.);
                Vertex.Z = D>66. ? -7.1 : Vertex.Z+H*Blend;
                return Vertex;
            };
            auto Hill = [&](FSurface& Skin, double L, double H0, double R, double H1)
            {
                Skin.Quad(Ridge(A,L,H0),Ridge(A,R,H1),Ridge(B,R,H1),Ridge(B,L,H0),FVector::UpVector);
            };
            Hill(Grass,19.,-.24,28.,.25);
            Hill(Turf,28.,.25,46.,5.);
            Hill(Grass,46.,5.,59.,6.);
            Hill(Turf,59.,6.,67.,0.);
        }
    }

    // Petal canopies over freestanding spectator blocks outside the braking zones.
    for (double S : {477.,501.,525.,1404.,1428.,1452.,1476.,1500.,1524.,
                     3021.,3045.,3069.,4500.,4524.,4548.,4572.,4596.,4620.,
                     4644.,4668.,4692.,4716.,4740.,4764.})
    {
        const auto Axis = Circuit.at(S);
        const double Side = S>3000. && S<3100. ? 1. : -1.;
        const FVector Along(FMath::Cos(Axis.yaw),FMath::Sin(Axis.yaw),0);
        const FVector Out(-Along.Y*Side,Along.X*Side,0);
        const FVector Anchor = At(Axis,Side*29.,0.);
        for (int32 Row=0; Row<8; ++Row)
        {
            const double H = 2.55+Row*1.37;
            const FVector Step = Anchor+Out*(Row*1.75);
            White.Box(Step+FVector(0,0,(H-7.)*.5),{11.82,.88,(H+7.)*.5},Axis.yaw);
            for (double X : {-5.9,5.9})
                ((Row/2)%2 ? Glass : Red).Box(Step+Along*X+FVector(0,0,H+.25),
                                                {5.50,.49,.26},Axis.yaw);
        }
        const FVector Core = Anchor+Out*8.6;
        Rail.Box(Core+FVector(0,0,9.6),{.41,.41,10.8},Axis.yaw);
        auto Petal = [&](int32 I, double Radius)
        {
            const double Arc = UE_DOUBLE_PI*I/9.;
            return Core+(Along*(11.92*FMath::Cos(Arc))+Out*(12.6*FMath::Sin(Arc)))*Radius
                 + FVector(0,0,18.1-1.5*Radius+1.2*FMath::Sin(Arc)*Radius);
        };
        for (int32 K=0; K<18; ++K)
        {
            const FVector A = Petal(K,.025), B = Petal(K+1,.025);
            const FVector C = Petal(K+1,1.), D = Petal(K,1.);
            const FVector Lip(0,0,.29);
            White.Quad(A,B,C,D,FVector::UpVector);
            White.Quad(A-Lip,B-Lip,C-Lip,D-Lip,-FVector::UpVector);
            Rail.Quad(C,D,D-Lip,C-Lip,D-Core);
        }
    }
}
