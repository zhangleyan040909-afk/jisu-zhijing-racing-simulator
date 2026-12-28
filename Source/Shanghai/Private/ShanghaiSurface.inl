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
    // Painted shoulder quads already follow the four rib chords.
    // Keep a separate UV range so wall panels and pit stripes stay untouched.
    struct FShoulder {
        FSurface* Layer;
        int32 First, S, Step, Side, Rib;
    };
    std::vector<FShoulder> Shoulders;
    struct FSoil {int32 First; float Coverage[4];};
    std::vector<FSoil> Soil;
};

#include "ShanghaiVergeRelief.inl"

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
                Details.BrakeScatter(Patch,int32(S),Step,Side,Side*(AX-LineA),Side*(AY-LineA),
                                     Side*(BX-LineB),Side*(BY-LineB));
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
                if(bKerb)
                {
                    Layers.Shoulders.push_back({&Shoulder,Shoulder.Positions.Num()-4,int32(S),Step,Side,Rib});
                    Details.Kerb(Layers.Apron,RibPatch,int32(S),Side,Rib,Step);
                }
            }
            const double Outer = Side*((S>=5181. || S<282.) ? 13. : 19.);
            if(ShanghaiVergeRelief::Active(S,Side) && !bOutside)
            {
                auto Verge=[&](double A0,double A1,double B0,double B1,bool Inner){
                    const double T0=(S-Cell)/3.,T1=(S+Step-Cell)/3.;
                    const PavingDetail::FPatch Patch{Vertex(A,A0,T0),Vertex(A,A1,T0),
                                                    Vertex(B,B1,T1),Vertex(B,B0,T1)};
                    const int32 First=Grass.Positions.Num();
                    ShanghaiVergeRelief::Sward(Circuit,Grass,Layers,Patch,int32(S),Step,Side,Inner,bKerb);
                    // A single flat normal on compressed hairpin triangles
                    // reads as a step. Shade the outer grass with the grade
                    // of the same surface the wheels use, shortening its
                    // longitudinal tangent on the inside of the bend.
                    if(!Inner && Step==1)for(int32 K=First;K<Grass.Positions.Num();++K)
                    {
                        const auto V=Grass.Positions[K]*.01;
                        const auto Q=Circuit.project(V.X,V.Y);
                        const auto P=Circuit.at(Q.s);
                        const double Curve=.5*FMath::Sin(Circuit.at(Q.s+1.).yaw-Circuit.at(Q.s-1.).yaw);
                        const double Grade=shsim::surfaceAt(Q.s,Q.offset).grade/std::max(.24,1.-Curve*Q.offset);
                        Grass.Normals[K]=FVector(-FMath::Cos(P.yaw)*Grade,-FMath::Sin(P.yaw)*Grade,1.).GetSafeNormal();
                    }
                };
                if(bKerb)Strip(Layers.Runoff,DA+Side*1.10,Side*10.,DB+Side*1.10,Side*10.);
                else Verge(DA+Side*1.10,Side*10.,DB+Side*1.10,Side*10.,true);
                Verge(Side*10.,Outer,Side*10.,Outer,false);
                continue;
            }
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
        // The projected turf elevation can dip below a straight wall chord.
        // Seat just the face into the grass. Rail, fence and collision stay put.
        const bool bTurf=Wall.kind==shsim::WallKind::Outer && ShanghaiVergeRelief::Active(Wall.station,Wall.side) &&
                         !shsim::hasRunoff(Wall.station,Wall.side);
        const FVector Embed(0.,0.,bTurf?.05:0.);
        Face.Quad(A-Embed,B-Embed,B+Top,A+Top,Inward);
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
        Graphite.Quad(A+Seal-Embed,B+Seal-Embed,B+Seal+FVector(0,0,.105),A+Seal+FVector(0,0,.105),Inward);
        if(bMain || bHeavy)
        {
            const FVector Joint=A+Span.GetSafeNormal()*.028;
            Rail.Quad(A+Seal,Joint+Seal,Joint+Seal+Top,A+Seal+Top,Inward);
        }
        if(!bMain && shsim::hasRunoff(Wall.station,Wall.side))
        {
            // Same 31 mm clearance to the collision wall as the original
            // flat sleeves. Seat the strap, turn the top cover over the
            // shoulder and return the exposed edges to close the profile.
            const FVector Up=FVector::UpVector;
            FSurface& Sleeve=(Wall.station/12)%2 ? Red : White;
            const bool Hairpin=Wall.station>=4710 && Wall.station<4905;
            const int32 Sections=bHeavy?3:2;
            for(int32 K=0;K<Sections;++K){
                const auto C=A+Span*((K+.014)/Sections)+Inward*.029;
                const auto D=C+Span*(.972/Sections);
                const auto Fold=Up*.049-Inward*.027;
                const auto L=C+Up*1.047,R=D+Up*1.047;
                Sleeve.Quad(C+Up*.142,D+Up*.142,R,L,Inward);
                Sleeve.Quad(L,R,R+Fold,L+Fold,Up+Inward);
                const FVector Low=Up*.514+Inward*.002;
                const FVector High=Low+Up*.059;
                Rail.Quad(C+Low,D+Low,D+High,C+High,Inward);
                if(Hairpin || K==0){
                    const auto End=C+Up*.142;
                    const auto Lip=Inward*.027;
                    Graphite.Quad(End-Lip,End,L,L-Lip,-Span);
                    if(Hairpin){
                        const auto Heel=D+Up*.142;
                        Graphite.Quad(Heel-Lip,Heel,R,R-Lip,Span);
                    }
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
            // Hollow square tubes socket into concrete at the bottom and
            // meet the canted rail at the top. Four walls replace six faces.
            const FVector Post=A+Foot-FVector(0.,0.,.03);
            const FVector W=FVector(FMath::Cos(Angle),FMath::Sin(Angle),0.)*.047;
            const FVector T=Inward*.047,Height(0.,0.,2.54);
            for(double End:{-1.,1.})
            {
                const auto Outer=Post+W*End,Edge=Post+T*End;
                Rail.Quad(Outer-T,Outer+T,Outer+T+Height,Outer-T+Height,W*End);
                Rail.Quad(Edge-W,Edge+W,Edge+W+Height,Edge-W+Height,T*End);
            }
            if(bMain || Wall.station%48==0 || (bHeavy && Wall.station%12==0))
                TrackDetail::Bracket(Rail,Graphite,A+Foot,A+Tip,A+Lip,Inward,
                Span.GetSafeNormal());
            const FVector R = Span.GetSafeNormal()*.05;
            Rail.Quad(A+Tip-R,A+Tip+R,A+Lip+R,A+Lip-R,Inward);
        }
    }
}

#include "ShanghaiDriverBoards.inl"

void AddDistanceBoards(const shsim::Circuit& Circuit, FSurface& White,
                       FSurface& Red, FSurface& Graphite)
{
    TrackDetail::WingBoards(Circuit,White,Graphite);
    ShanghaiBoards::Pit(Circuit,White,Red,Graphite);
    // Boards are attached to the catch fence, outside the collision envelope.
    for (int32 Turn : {1,6,11,14})
    {
        const int32 Side = Turn==11 ? 1 : -1;
        for (int32 Distance=50; Distance<=200; Distance+=50)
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
            const ShanghaiBoards::FFace Plate{Center+Face*.17,Across,Face};
            if(Distance>=100)Plate.Numeral(Graphite,Distance/100,-1.12);
            Plate.Numeral(Graphite,(Distance/10)%10,Distance>=100?0.:-.56);
            Plate.Numeral(Graphite,0,Distance>=100?1.12:.56);
            if(Distance==50)Plate.Chevron(Red,-Side,-Side*1.37,.44);
            // Opposed gussets support the long wings of each board.
            const auto Up=FVector::UpVector;
            for(double Sign:{-1.,1.})
            {
                const FVector Base=Center-Up*1.86+Across*(Sign*.093)-Face*.044;
                const FVector End=Center-Up*1.083+Across*(Sign*1.316)-Face*.044;
                Graphite.Quad(Base,End,End+Up*.082,Base+Up*.082,Face);
                Graphite.Quad(Base,End,End-Face*.057,Base-Face*.057,-Up);
                for(double H:{-.771,.909})
                {
                    const FVector Rivet=Plate.Centre+Up*H+Across*(Sign*1.675);
                    const FVector W=Across*.028,L=Up*.028;
                    Graphite.Quad(Rivet-W-L,Rivet+W-L,Rivet+W+L,Rivet-W+L,Face);
                }
            }
        }
    }
}

void AddTyreMarks(const shsim::Circuit& Circuit, FSurface& Rubber, FSurface& Scuff)
{
    // Old brake streaks and kerb transfers are shaded directly on the
    // supporting triangles. Do not float opaque ribbons over the camber.
    TrackDetail::ForGrates([&](double S,double D)
    {
        TrackDetail::Drain(Circuit,Rubber,Scuff,S,D);
    });

    TrackDetail::Launch(Circuit,Rubber,Scuff);
}

// Connect the back of the concrete to the landscape. Project each strip
// against the whole lap, as a wide verge may meet the next turn. Reject
// inverted and folded cells before they can form spikes at the hairpins.
void AddInfield(const shsim::Circuit& Circuit, FSurface& Grass)
{
    for(double Side:{-1.,1.})for(int32 S=282;S<5181;){
        const auto A=Circuit.at(S);
        // Halve the number of sections behind long straight walls.
        // Keep every 3 m chord around tight bends and the first sector.
        const int32 Step=(S+6<=378 || S>=1062) && S+6<=5181 && FMath::Abs(FMath::Sin(Circuit.at(S+6.).yaw-A.yaw))<.049?6:3;
        const auto B=Circuit.at(S+Step);
        auto Edge=[&](const shsim::TrackPoint& P,double D,double Down){
            auto V=At(P,D*Side,0.);
            V.Z=Down>7.?-7.14:V.Z-Down+.06*FMath::Sin(P.station*.062+D*.331)
                +ShanghaiVergeRelief::Apron(P.station,D,Side);
            return V;
        };
        auto Lip=[&](const shsim::TrackPoint& P){
            // Allow the chord to bow inwards at the hairpin, but leave
            // the lip inside the wall thickness (19 to 19.38 metres).
            return Edge(P,19.12+.12*ShanghaiVergeRelief::Gain(P.station),.13);
        };
        FVector L=Lip(A),R=Lip(B);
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
            // Behind T2 the upper and lower terraces face each other.
            // The raw 43 m grid intersects T3 before lateral setback.
            // Check the compressed toe there, not the untrimmed grid.
            const bool ReturnSlope=Side<0. && S>=771 && S<810 && D==43.;
            if(!ReturnSlope && Distance<17.5+FMath::Sqrt(Radius))break;
            if(Distance<26.5+FMath::Sqrt(Radius))
            {
                using ShanghaiVergeRelief::Setback;
                const auto P=Setback(Circuit,L,S),Q=Setback(Circuit,R,S+Step);
                const auto U=Setback(Circuit,EndL,S),V=Setback(Circuit,EndR,S+Step);
                if(FVector::CrossProduct(Q-P,V-P).Z*FVector::CrossProduct(V-P,U-P).Z<=0.)break;
                if(ReturnSlope)
                {
                    // A rounded shoulder and a shallow foot, pinched back to
                    // the original straight profile at both ends of the bank.
                    auto Ramp=[](FVector Crest,FVector Toe,double Station,double T){
                        const double W=FMath::SmoothStep(771.,780.,Station)*(1.-FMath::SmoothStep(801.,810.,Station));
                        auto Point=Crest+(Toe-Crest)*T;
                        Point.Z+=(Toe.Z-Crest.Z)*W*(FMath::SmoothStep(0.,1.,T)-T);
                        return Point;
                    };
                    auto Normal=[](FVector Crest,FVector Toe,double Station,double T){
                        const double W=FMath::SmoothStep(771.,780.,Station)*(1.-FMath::SmoothStep(801.,810.,Station));
                        const auto Span=Toe-Crest;
                        const double Rise=-Span.Z*(1.-W+W*(6.*T*(1.-T)));
                        const double Run2=Span.X*Span.X+Span.Y*Span.Y;
                        return FVector(Span.X*Rise,Span.Y*Rise,Run2).GetSafeNormal();
                    };
                    FVector Left=P,Right=Q;
                    double StartT=0.;
                    for(double T:{.25,.75,1.}){
                        const auto X=Ramp(P,U,S,T),Y=Ramp(Q,V,S+Step,T);
                        const int32 Base=Grass.Positions.Num();
                        Grass.Quad(Left,Right,Y,X,FVector::UpVector);
                        const bool Flip=(Grass.Positions[Base+1]-X*100.).Size()<.001;
                        Grass.Normals[Base]=Normal(P,U,S,StartT);
                        Grass.Normals[Base+(Flip?3:1)]=Normal(Q,V,S+Step,StartT);
                        Grass.Normals[Base+2]=Normal(Q,V,S+Step,T);
                        Grass.Normals[Base+(Flip?1:3)]=Normal(P,U,S,T);
                        StartT=T;
                        Left=X;Right=Y;
                    }
                }
                else Grass.Quad(P,Q,V,U,FVector::UpVector);
            }
            else Grass.Quad(L,R,EndR,EndL,FVector::UpVector);
            L=EndL;R=EndR;
        }
        S+=Step;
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
            ShanghaiVergeRelief::Berm(Circuit,Grass,Turf,S,Bank.Start,Bank.End,Bank.Side);
        }
    }
}
