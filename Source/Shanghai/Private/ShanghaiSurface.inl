#include "ShanghaiTrackDetail.inl"
#include "ShanghaiPavingDetail.inl"
#include "../Sim/AntingGround.inl"

// Included inside ShanghaiMesh. Parameters and all local vertices are in metres.
struct FTrackLayers
{
    FSurface Worn, Rubber, Scuff, Apron, Runoff, Gravel, Rail, Turf;
    struct FRibbon {
        FSurface* Layer;
        int32 First;
        double S, Span, A0, A1, B0, B1;
    };
    std::vector<FRibbon> Ribbons;
};

double GrooveAt(double Station)
{
    return shsim::paving::lineFraction(Station);
}

void AddTrackBed(const shsim::Circuit& Circuit, FSurface& Grass, FSurface& Road,
                 FSurface& White, FSurface& Red, FSurface& Teal, FTrackLayers& Layers,
                 UProceduralMeshComponent* Pavement, UMaterialInterface* Paint)
{
    TrackDetail::Surrounds(Circuit,Layers.Rail);
    TrackDetail::PitDrain(Circuit,Layers.Rail,Layers.Scuff,Layers.Apron);
    // A shallow continuous landscape, with a depressed corridor wide enough
    // for a complete cell diagonal, a wall and a safety margin at hairpins.
    // Keep these vertices below every physical road sample in that corridor.
    Grass.Quad({-3800,-3800,-7.6},{3800,-3800,-7.6},{3800,3800,-7.6},
               {-3800,3800,-7.6},FVector::UpVector);
    constexpr int32 Columns=97;
    FVector Field[2][Columns];
    // Cache the two rows straddling this strip in each material.
    int32 Samples[2][2][Columns];
    for(int32 Row=0;Row<=96;++Row)
    {
        auto& Current=Field[Row%2];
        for(int32 Col=0;Col<Columns;++Col)
        {
            const double X=(Col-48)*24., Y=(Row-38)*24.;
            const double Range=FMath::Abs(Circuit.project(X,Y).offset);
            // Filtered Copernicus relative heights, sampled on the same grid
            // as the Blender field. The racing ribbon has its own datum.
            const double Hill=.01*AntingRelief[Row][Col];
            const double Edge=FMath::Min(FMath::Min(Col,96-Col),FMath::Min(Row,96-Row));
            const double Gain=FMath::SmoothStep(0.,6.,Edge)*FMath::SmoothStep(54.,86.,Range);
            Current[Col]=FVector(X,Y,-7.18+Gain*(7.18+Hill));
            Samples[0][Row%2][Col]=Samples[1][Row%2][Col]=-1;
            if(Col && Row)
            {
                const int32 Patch=(Col/4+Row/6)%3 ? 0 : 1;
                FSurface& Mat=Patch==0 ? Grass : Layers.Turf;
                auto Corner=[&](int32 R,int32 C)
                {
                    int32& Index=Samples[Patch][R%2][C];
                    if(Index<0)
                    {
                        const auto& Pt=Field[R%2][C];
                        Index=Mat.Positions.Num();
                        Mat.Positions.Add(Pt*100.);
                        const int32 J=R;
                        const int32 Left=C>0?C-1:0,Right=C<96?C+1:96;
                        const int32 Back=J>0?J-1:0,Front=J<96?J+1:96;
                        const double Dx=(AntingRelief[J][Left]-AntingRelief[J][Right])/(2400.*(Right-Left));
                        const double Dy=(AntingRelief[Back][C]-AntingRelief[Front][C])/(2400.*(Front-Back));
                        Mat.Normals.Add(FVector(Dx,Dy,1.).GetSafeNormal());
                    }
                    return Index;
                };
                const int32 A=Corner(Row-1,Col-1), B=Corner(Row-1,Col);
                const int32 C=Corner(Row,Col), D=Corner(Row,Col-1);
                Mat.Indices.Append({A,D,C,A,C,B});
            }
        }
    }

    // Grade the two concourses up to the flat main straight. Keep the inner
    // edge just under the barrier and the outboard strips on a common axis
    // so the wide verges cannot fold back across T16.
    const auto Axis=Circuit.at(-208.);
    const FVector Along(FMath::Cos(Axis.yaw),FMath::Sin(Axis.yaw),0.);
    const FVector Across(-Along.Y,Along.X,0.);
    for(double Side : {-1.,1.})
    {
        const bool bPitSide=Side>0.;
        auto Ground=[&](double S,double D,double H)
        {
            const auto P=Circuit.at(S);
            const FVector Edge=At(P,Side*D,0.);
            const FVector Outer=At(Axis,0.,0.)+Along*(S+208.)+Across*(Side*D);
            FVector V=Edge+(Outer-Edge)*FMath::SmoothStep(19.,40.,D);
            const double Blend=FMath::SmoothStep(-282.,-255.,S)*(1.-FMath::SmoothStep(207.,234.,S));
            V.Z=-7.1+(7.1+H)*Blend;
            return V;
        };
        for(int32 S=-282; S<234; S+=3)
        {
            auto Band=[&](FSurface& Skin,double A,double HA,double B,double HB)
            {
                Skin.Quad(Ground(S,A,HA),Ground(S,B,HB),Ground(S+3.,B,HB),
                          Ground(S+3.,A,HA),FVector::UpVector);
            };
            const double Edge=bPitSide?18.42:12.94;
            Band(Layers.Apron,Edge,-.018,21.,-.027);
            Band(Layers.Apron,21.,-.027,34.,-.055);
            Band(Grass,34.,-.055,40.,-.081);
            Band(Layers.Apron,40.,-.081,66.,-.11);
            Band(Grass,66.,-.11,74.,.13);
            Band(Road,74.,.13,81.,.13);
            Band(Layers.Turf,81.,.13,92.,.48);
            Band(Grass,92.,.48,124.,-7.1);
        }
    }

    PavingDetail::FBatch Details;
    // Subdivide tight bends at one metre. Keep the ends of the runoffs on
    // the three-metre chords of the collision walls, even when subdividing.
    for (int32 Metre=0; Metre<shsim::Circuit::Length; )
    {
        if(Metre%72==0)Details.Flush(Pavement,Paint);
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
            const bool bRacing=(&Skin==&Layers.Rubber || &Skin==&Layers.Scuff ||
                &Skin==&Layers.Worn || (&Skin==&Road && FMath::Abs(A0)<WA-.16 && FMath::Abs(A1)<WA-.16));
            if(bRacing)Layers.Ribbons.push_back({&Skin,Skin.Positions.Num(),S,double(Step),A0,A1,B0,B1});
            auto SkinPoint=[&](const shsim::TrackPoint& P,double D,double Alpha) {
                FVector V=Vertex(P,D,Alpha);
                if(bRacing)V.Z+=shsim::paving::ripple(P.station,D);
                return V;
            };
            const PavingDetail::FPatch Patch{SkinPoint(A,A0,T0),SkinPoint(A,A1,T0),
                                               SkinPoint(B,B1,T1),SkinPoint(B,B0,T1)};
            if(&Skin==&Layers.Gravel)
                Details.Trap(Skin,Patch,int32(S),Step,A0>0.?1:-1);
            else
                Skin.Quad(Patch.A,Patch.B,Patch.C,Patch.D,FVector::UpVector);
            return Patch;
        };
        const bool bPit = shsim::pitPavement(S);
        const bool bBraking = (S>=395. && S<500.) || (S>=1430. && S<1565.) ||
                              (S>=2999. && S<3124.) || (S>=4610. && S<4780.);
        bool bJoint=false;
        for(const auto& Zone:shsim::paving::settlements){
            if(Zone.centre>=S+Step)break;
            if(Zone.centre>=S){ bJoint=true; break; }
        }
        bool bSettlement=false;
        for(const auto& Zone:shsim::paving::settlements)
        {
            if(S+Step<Zone.centre-Zone.halfSpan-4.)break;
            if(S<=Zone.centre+Zone.halfSpan+4.){ bSettlement=true; break; }
        }
        // On corner exit the centre band can also cross the falloff.
        if(bSettlement){
            for(int32 Part=-1;Part<=1;++Part){
                const double D=Part*.42;
                Strip(Layers.Worn,LineA+D-.21,LineA+D+.21,LineB+D-.21,LineB+D+.21);
            }
        } else Strip(Layers.Worn,LineA-.63,LineA+.63,LineB-.63,LineB+.63);
        for (int32 Side : {-1,1})
        {
            const double DA = Side*WA, DB = Side*WB;
            const double Tyre = 1.07+.043*FMath::Sin(S*.063);
            const double NextTyre = 1.07+.043*FMath::Sin((S+Step)*.063);
            Strip(bBraking ? Layers.Scuff : Layers.Rubber,
                  LineA+Side*.63,LineA+Side*Tyre,LineB+Side*.63,LineB+Side*NextTyre);
            Strip(Layers.Worn,LineA+Side*Tyre,LineA+Side*1.6,LineB+Side*NextTyre,LineB+Side*1.6);
            // A wide strip would bridge the entire 5-7 m falloff of a
            // settlement. Add cross-sections only where the road deforms.
            // Start and stop in flat cells so the end vertices stay coplanar.
            double InnerA=LineA+Side*1.6, InnerB=LineB+Side*1.6;
            const bool bOutside = shsim::hasRunoff(S,Side);
            auto Course=[&](double AX,double AY,double BX,double BY){
                const auto Patch=Strip(Road,AX,AY,BX,BY);
                Details.Course(Patch,int32(S),Step,Side,Side*(AY-AX),Side*(BY-BX),
                    FMath::Min(Side*(AX-LineA),Side*(BX-LineB)),FMath::Max(WA-Side*AY,WB-Side*BY),
                    bBraking,bOutside,bJoint);
            };
            if(bSettlement)
            {
                // As the line runs out to the white stripe, preserve a
                // positive width even when an endpoint passes a cut.
                for(double D:{5.,5.5,6.,6.5,6.8}) {
                    const double NextA=Side*(std::max)(D,Side*InnerA+.024);
                    const double NextB=Side*(std::max)(D,Side*InnerB+.024);
                    Course(InnerA,NextA,InnerB,NextB);
                    InnerA=NextA;
                    InnerB=NextB;
                }
            }
            Course(InnerA,DA-Side*.17,InnerB,DB-Side*.17);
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
                const auto RibPatch=Strip(Shoulder,DA+D0,DA+D1,DB+D0,DB+D1);
                if(bKerb)Details.Kerb(Layers.Apron,RibPatch,int32(S),Side,Rib,Step);
                // Seal only full-height paired blocks. Interpolate the actual
                // ribbon chords so paint never bridges over a tight radius.
                if(bKerb && Metre-Step==I*3 && I%2==0 &&
                    shsim::kerbZone(S,Side)>.99 && shsim::kerbZone(S+Step,Side)>.99)
                {
                    const FVector U=At(A,DA+D0,.008),V=At(A,DA+D1,.008);
                    const double Fraction=.038/Step;
                    Layers.Scuff.Quad(U,V,V+(At(B,DB+D1,.008)-V)*Fraction,
                        U+(At(B,DB+D0,.008)-U)*Fraction,FVector::UpVector);
                }
            }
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
    Details.Flush(Pavement,Paint);
    UE_LOG(LogTemp,Display,TEXT("Paving: %d cells, %d gravel clasts, %d marbles, %d kerb chips, %d repair strips"),
        Details.Cells,Details.Stones,Details.Marbles,Details.Spalls,Details.Joints);
}

void AddTrackWalls(const shsim::Circuit& Circuit, FSurface& White, FSurface& Red,
                   FSurface& Graphite, FSurface& Rail, FSurface& Net)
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
            TrackDetail::Divider(Rail,Graphite,Center,Span.GetSafeNormal(),
                FVector(-FMath::Sin(Angle),FMath::Cos(Angle),0.));
            White.Box(Center+FVector(0,0,.50),{HalfLength,Wall.radius-1.006,.55},Angle);
            (Wall.station%40<10 ? Red : Graphite).Box(Center+FVector(0,0,.80),
                {HalfLength,Wall.radius-1.,.16},Angle);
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

        const bool bMain=Wall.station>5180 || Wall.station<282;
        const bool bHeavy=(Wall.station>378 && Wall.station<811) ||
                          (Wall.station>1440 && Wall.station<1630) ||
                          (Wall.station>3010 && Wall.station<3170) ||
                          (Wall.station>4400 && Wall.station<4920);
        // Precast bases with expansion cuts and dark toe seals. The coloured
        // impact cassettes sit on the face, retaining the simulation outline.
        const FVector Seal=Inward*.012;
        Graphite.Quad(A+Seal,B+Seal,B+Seal+FVector(0,0,.105),A+Seal+FVector(0,0,.105),Inward);
        if(bMain || bHeavy)
        {
            const FVector Joint=A+Span.GetSafeNormal()*.028;
            Rail.Quad(A+Seal,Joint+Seal,Joint+Seal+Top,A+Seal+Top,Inward);
            if(!bMain && shsim::hasRunoff(Wall.station,Wall.side))
            {
                for(int32 K=0; K<3; ++K)
                {
                    const FVector C=A+Span*((K+.015)/3.)+Inward*.031;
                    const FVector D=C+Span*(.97/3.);
                    const FVector Up=FVector::UpVector;
                    FSurface& Sleeve=(Wall.station/12)%2 ? Red : White;
                    Sleeve.Quad(C+Up*.16,D+Up*.16,D+Up*1.06,C+Up*1.06,Inward);
                    Rail.Quad(C+Up*.52,D+Up*.52,D+Up*.567,C+Up*.567,Inward);
                }
            }
        }

        // Open catch fence with tension cables and a short inward cant.
        const FVector Foot = Back*.43+Top;
        const FVector Tip = Foot+FVector(0,0,2.50);
        const FVector Lip = Tip+Inward*.43+FVector(0,0,.44);
        // Two fabric strips follow the same wall chord as the cables.
        // Recess the mesh slightly so that it never flickers against the posts.
        const FVector Setback=Inward*.018;
        Net.Quad(A+Foot-Setback,B+Foot-Setback,B+Tip-Setback,A+Tip-Setback,Inward);
        Net.Quad(A+Tip-Setback,B+Tip-Setback,B+Lip-Setback,A+Lip-Setback,Inward);
        for (double H : {.51,1.17,1.83,2.49})
        {
            const FVector Shift = Foot+FVector(0,0,H);
            // Bundle the tension wires so distant spans survive sub-pixel sampling.
            const FVector Width(0,0,.028);
            Rail.Quad(A+Shift,B+Shift,B+Shift+Width,A+Shift+Width,Inward);
        }
        Rail.Quad(A+Lip,B+Lip,B+Lip+FVector(0,0,.056),A+Lip+FVector(0,0,.056),Inward);
        if(bMain || bHeavy)
        {
            // Diagonal bracing only where catch fencing is close enough to
            // resolve. Staggered panels share a single projected cable edge.
            const FVector Delta(0.,0.,.018);
            for(int32 K=0;K<3;++K)
            {
                const FVector L=A+Foot+Span*(K/3.)+Inward*.056;
                const FVector R=L+Span/3.;
                const FVector Rise(0.,0.,2.49);
                Rail.Quad(L,R+Rise,R+Rise+Delta,L+Delta,Inward);
                Rail.Quad(R,L+Rise,L+Rise+Delta,R+Delta,Inward);
            }
        }
        if (Wall.station%6==0)
        {
            Rail.Box(A+Foot+FVector(0,0,1.24),{.047,.047,1.27},Angle);
            if(bMain || Wall.station%48==0 || (bHeavy && Wall.station%12==0))
                TrackDetail::Bracket(Rail,Graphite,A+Foot,A+Tip,A+Lip,Inward,
                Span.GetSafeNormal());
            const FVector W = Span.GetSafeNormal()*.05;
            Rail.Quad(A+Tip-W,A+Tip+W,A+Lip+W,A+Lip-W,Inward);
        }
    }
}

void AddDistanceBoards(const shsim::Circuit& Circuit, FSurface& White,
                       FSurface& Red, FSurface& Graphite)
{
    TrackDetail::WingBoards(Circuit,White,Graphite);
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
    Trace(4575.,32,-.48,1.36);
    Trace(4656.,22,1.93,-1.13);
    Trace(438.,17,1.36,-1.14);
    Trace(867.,14,1.18,-.67);
    TrackDetail::ForGrates([&](double S,double D)
    {
        TrackDetail::Drain(Circuit,Rubber,Scuff,S,D);
    });

    // Small broken streaks where tyres clip the painted kerb. Sample the
    // same parabolic ridge as the tyre solver, including entry and exit ramps.
    for(const auto& Band:shsim::profile::kerbs)
    {
        for(double S=Band.start+8.; S<Band.end-7.; S+=3.)
        {
            const double Phase=S*.427;
            if(FMath::Cos(Phase)<-.34) continue;
            const auto P=Circuit.at(S);
            const auto Q=Circuit.at(S+.92+.62*FMath::Sin(Phase));
            const double From=.48+.26*FMath::Sin(Phase*2.);
            auto Cut=[&](const shsim::TrackPoint& Point,double D)
            {
                const double Edge=shsim::surfaceAt(Point.station,0.).halfWidth;
                return At(Point,Band.side*(Edge+D),.004);
            };
            Rubber.Quad(Cut(P,From-.076),Cut(P,From+.076),Cut(Q,From+.146),
                        Cut(Q,From+.078),FVector::UpVector);
        }
    }

    TrackDetail::Launch(Circuit,Rubber,Scuff);
}

// Connect the back of the concrete to the landscape. Project each strip
// against the whole lap, as a wide verge may meet the next turn. Reject
// inverted and folded cells before they can form spikes at the hairpins.
void AddInfield(const shsim::Circuit& Circuit, FSurface& Grass)
{
    for(int32 S=282;S<5181;S+=3)for(double Side:{-1.,1.}){
        const auto A=Circuit.at(S), B=Circuit.at(S+3.);
        auto Edge=[&](const shsim::TrackPoint& P,double D,double Down){
            auto V=At(P,D*Side,0.);
            V.Z=Down>7.?-7.14:V.Z-Down+.06*FMath::Sin(P.station*.062+D*.331);
            return V;
        };
        FVector L=Edge(A,19.12,.13),R=Edge(B,19.12,.13);
        for(double D:{25.,32.,43.,57.}){
            const double H=D<26.?.25:D<33.?.48:D<44.?2.6:8.;
            const auto EndL=Edge(A,D,H),EndR=Edge(B,D,H);
            const auto Edge0=R-L,Edge1=EndR-EndL;
            if(Edge0.X*Edge1.X+Edge0.Y*Edge1.Y<.04) break;
            const auto Centre=(L+R+EndL+EndR)*.25;
            const double Distance=FMath::Abs(Circuit.project(Centre.X,Centre.Y).offset);
            double Radius=0.;
            for(const auto& Corner:{L,R,EndL,EndR}){
                const auto Diff=Centre-Corner;
                const double R2=Diff.X*Diff.X+Diff.Y*Diff.Y;
                if(R2>Radius)Radius=R2;
            }
            if(Distance<17.5+FMath::Sqrt(Radius))break;
            Grass.Quad(L,R,EndR,EndL,FVector::UpVector);
            L=EndL;R=EndR;
        }
    }
}

void AddBanks(const shsim::Circuit& Circuit, FSurface& Grass, FSurface& Turf)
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
}
