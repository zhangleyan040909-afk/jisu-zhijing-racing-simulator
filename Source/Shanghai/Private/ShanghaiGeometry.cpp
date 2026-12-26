#include "ShanghaiRace.h"
#include "Sim/Walls.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace ShanghaiMesh
{
    // Work in simulation metres until emitting the actual Unreal vertices.
    struct FSurface
    {
        TArray<FVector> Positions;
        TArray<FVector> Normals;
        TArray<int32> Indices;

        void Quad(FVector A, FVector B, FVector C, FVector D, FVector Outward)
        {
            // Unreal front faces are clockwise when seen from outside.
            FVector N = FVector::CrossProduct(D-A, B-A).GetSafeNormal();
            if (FVector::DotProduct(N, Outward) < 0)
            {
                Swap(B,D);
                N = -N;
            }
            const int32 Start = Positions.Num();
            for (const FVector& V : {A,B,C,D})
            {
                Positions.Add(V*100.0);
                Normals.Add(N);
            }
            Indices.Append({Start,Start+1,Start+2, Start,Start+2,Start+3});
        }

        void Box(FVector Center, FVector Half, double Yaw = 0)
        {
            const FVector X = FVector(FMath::Cos(Yaw),FMath::Sin(Yaw),0) * Half.X;
            const FVector Y = FVector(-FMath::Sin(Yaw),FMath::Cos(Yaw),0) * Half.Y;
            const FVector Z(0,0,Half.Z);
            for (double Sign : {-1.0,1.0})
            {
                FVector P = Center + X*Sign;
                Quad(P-Y-Z,P+Y-Z,P+Y+Z,P-Y+Z,X*Sign);
                P = Center + Y*Sign;
                Quad(P-X-Z,P+X-Z,P+X+Z,P-X+Z,Y*Sign);
                P = Center + Z*Sign;
                Quad(P-X-Y,P+X-Y,P+X+Y,P-X+Y,Z*Sign);
            }
        }

        void Upload(UProceduralMeshComponent* Component, int32 Section,
                    UMaterialInterface* Paint, const FLinearColor& Colour) const
        {
            Component->CreateMeshSection_LinearColor(Section, Positions, Indices, Normals,
                TArray<FVector2D>(), TArray<FLinearColor>(), TArray<FProcMeshTangent>(), false, false);
            if (Paint)
            {
                auto* Instance = UMaterialInstanceDynamic::Create(Paint, Component);
                Instance->SetVectorParameterValue(TEXT("Color"), Colour);
                Component->SetMaterial(Section, Instance);
            }
        }
    };

    FVector At(const shsim::TrackPoint& Point, double Right, double Height)
    {
        return FVector(Point.x - FMath::Sin(Point.yaw)*Right,
                       Point.y + FMath::Cos(Point.yaw)*Right, Height);
    }

    #include "ShanghaiLandmarks.inl"
}

void AShanghaiCircuit::BuildRoad(const shsim::Circuit& Circuit)
{
    using namespace ShanghaiMesh;
    FSurface Grass, Road, White, Red, Teal, Graphite, Glass;
    Grass.Quad({-2400,-2400,-.08},{2400,-2400,-.08},{2400,2400,-.08},
               {-2400,2400,-.08},FVector::UpVector);
    for (int32 I=0; I<1817; ++I)
    {
        const double S = I*3.0;
        const auto A = Circuit.at(S), B = Circuit.at(S+3);
        auto Strip = [&](FSurface& Surface, double Left, double Right, double Z)
        {
            Surface.Quad(At(A,Left,Z),At(A,Right,Z),At(B,Right,Z),At(B,Left,Z),FVector::UpVector);
        };
        const bool bPitLane = S>=5049 || S<231;
        Strip(Road,-8,8,0);
        Strip(White,-8,-7.85,.012);
        Strip(I%2 ? White : Red,-9.1,-8,.018);
        if (bPitLane)
        {
            Strip(Road,8,18,0);
            Strip(White,17.85,18,.012);
            if ((S>=5160 || S<150) || I%3==0) Strip(White,7.85,8,.012);
            if (I%4==0) Strip(Teal,13.91,14.09,.014);
        }
        else
        {
            Strip(White,7.85,8,.012);
            Strip(I%2 ? White : Red,8,9.1,.018);
        }
    }

    // The same contact surfaces drive the C++ collision response at 240 Hz.
    for (const auto& Wall : shsim::wallsFor(Circuit))
    {
        const FVector A(Wall.a.x,Wall.a.y,0), B(Wall.b.x,Wall.b.y,0);
        const FVector Span = B-A;
        const double Angle = FMath::Atan2(Span.Y,Span.X);
        const double HalfLength = Span.Size()*.5;
        const FVector Center = (A+B)*.5;
        if (Wall.kind == shsim::WallKind::PitDivider)
        {
            White.Box(Center+FVector(0,0,.50), {HalfLength,Wall.radius-1.,.55},Angle);
            (Wall.station%40<10 ? Red : Graphite).Box(Center+FVector(0,0,.80),
                {HalfLength,.346,.16},Angle);
            Graphite.Box(Center+FVector(0,0,2.), {.045,.045,1.},Angle);
            Graphite.Box(Center+FVector(0,0,2.95), {HalfLength,.055,.055},Angle);
            continue;
        }
        if (Wall.kind == shsim::WallKind::EndCap)
        {
            const double Rear = Wall.side*(Wall.station == 282 ? .15 : -.15);
            const FVector Shift(-FMath::Sin(Angle)*Rear,FMath::Cos(Angle)*Rear,.52);
            Red.Box(Center+Shift,{HalfLength,.15,.6},Angle);
            continue;
        }
        const bool bService = Wall.kind == shsim::WallKind::PitOuter;
        const FVector Z(0,0,bService ? .74 : 1.12);
        const FVector Inward = FVector(Span.Y,-Span.X,0).GetSafeNormal()*Wall.side;
        FSurface& Face = bService ? Graphite : ((Wall.station/36)%4==1 ? Red : White);
        Face.Quad(A,B,B+Z,A+Z,Inward);
        Graphite.Quad(A+Z,B+Z,B+Z-Inward*.38,A+Z-Inward*.38,FVector::UpVector);
    }
    for (int32 Mark=0; Mark<5; ++Mark)
    {
        const auto Exit = Circuit.at(151.+15.*Mark);
        const double Heading = Exit.yaw-.125;
        const FVector Tip = At(Exit,14-1.8*Mark,.028);
        const FVector Forward(FMath::Cos(Heading),FMath::Sin(Heading),0);
        const FVector Right(-Forward.Y,Forward.X,0);
        Teal.Box(Tip-Forward*3.,{3.,.16,.01},Heading);
        for (double Sign : {-1.,1.})
            Teal.Box(Tip-Forward*.96+Right*(.54*Sign),{1.14,.16,.01},Heading-Sign*.51);
    }

    // The control line also crosses the pit lane. Timing is handled by Session.
    for (double S : {0.,1430.,2999.})
    {
        const auto Point = Circuit.at(S);
        White.Box(At(Point,S==0 ? 5 : 0,.014),{.15,S==0 ? 13.0 : 8.0,.009},Point.yaw);
    }
    for (double S : {5160.,150.})
    {
        const auto Point = Circuit.at(S);
        Red.Box(At(Point,13,.018),{.16,5,.01},Point.yaw);
    }
    const auto Pit = Circuit.at(shsim::Session::boxS);
    for (double Sign : {-1.,1.})
    {
        Teal.Box(At(Pit,14+Sign*1.75,.023),{4,.11,.01},Pit.yaw);
        const auto Edge = Circuit.at(shsim::Session::boxS+Sign*4.);
        Teal.Box(At(Edge,14,.023),{.11,1.75,.01},Edge.yaw);
    }
    const auto Control = Circuit.at(0);
    for (double Right : {-11.,20.})
        Graphite.Box(At(Control,Right,3.6),{.34,.34,3.6},Control.yaw);
    Graphite.Box(At(Control,4.5,7.4),{.54,16,.62},Control.yaw);
    Teal.Box(At(Control,4.5,6.8),{.56,16,.065},Control.yaw);
    for (int32 Bay=0; Bay<22; ++Bay)
    {
        const auto Point = Circuit.at(5230+Bay*13.);
        Graphite.Box(At(Point,26,3.3),{6.45,6,3.3},Point.yaw);
        White.Box(At(Point,25,7.3),{6.45,6.8,1.1},Point.yaw);
        Glass.Box(At(Point,18.15,7.3),{6.3,.08,.71},Point.yaw);
        Red.Box(At(Point,19.9,4.8),{6.35,.18,.105},Point.yaw);
        for (int32 Row=0; Row<7; ++Row)
        {
            const double Height = 1+Row*.66;
            (Row%2 ? White : Graphite).Box(At(Point,-16-Row*1.45,Height),
                                            {6.4,.72,Height},Point.yaw);
        }
    }
    for (double Turn : {550.,1580.,3141.,4796.})
    {
        for (int32 Distance=1; Distance<=3; ++Distance)
        {
            const auto Point = Circuit.at(Turn-50*Distance);
            const double Side = Turn==3141 ? 10.5 : -10.5;
            White.Box(At(Point,Side,.73),{.09,.89,.55},Point.yaw);
            for (int32 Mark=0; Mark<Distance; ++Mark)
            {
                const double Gap = (Mark-(Distance-1)*.5)*.43;
                Red.Box(At(Point,Side+Gap,.73),{.105,.104,.41},Point.yaw);
            }
        }
    }
    FSurface Foliage;
    AddLandmarks(Circuit,White,Red,Teal,Graphite,Glass);
    AddTrees(Circuit,Graphite,Foliage);
    Grass.Upload(Pavement,0,Paint,{.069f,.165f,.048f});
    Road.Upload(Pavement,1,Paint,{.060f,.068f,.079f});
    White.Upload(Pavement,2,Paint,{.85f,.88f,.92f});
    Red.Upload(Pavement,3,Paint,{.81f,.026f,.021f});
    Teal.Upload(Pavement,4,Paint,{.012f,.76f,.57f});
    Graphite.Upload(Pavement,5,Paint,{.03f,.046f,.069f});
    Glass.Upload(Pavement,6,Paint,{.046f,.151f,.225f});
    Foliage.Upload(Pavement,7,Paint,{.038f,.125f,.044f});
}

void AShanghaiCar::BuildCar()
{
    using namespace ShanghaiMesh;
    FSurface Shell, Carbon, Accent, Alloy, Dark, Helmet, Visor, Halo;
    const double Front = Drive.car.setup.frontArm;
    const double Rear = -Drive.car.setup.rearArm;

    // Successive rounded cross sections run from tail to nose, in metres.
    struct FRing { double X, Y, Z, HalfWidth, HalfHeight; };
    auto Loft = [](FSurface& Base, std::initializer_list<FRing> Sections,
                   FSurface* Stripe = nullptr, int32 Band = 0)
    {
        auto RingPoint = [](const FRing& R, int32 I)
        {
            const double A = UE_DOUBLE_PI*I/20.;
            auto Shape = [](double T) { return std::copysign(std::pow(std::abs(T),.72),T); };
            return FVector(R.X,R.Y+Shape(FMath::Sin(A))*R.HalfWidth,
                           R.Z+Shape(FMath::Cos(A))*R.HalfHeight);
        };
        const FRing* First = Sections.begin();
        const FRing* Last = Sections.end()-1;
        for (int32 I=0; I<40; ++I)
        {
            const int32 Arc = I<20 ? I : 39-I;
            FSurface& Skin = Stripe && Arc>=Band && Arc<Band+2 ? *Stripe : Base;
            for (const FRing* R=First; R<Last; ++R)
            {
                const FVector A = RingPoint(*R,I);
                const FVector B = RingPoint(*R,I+1);
                const FVector Radial(0,(A.Y+B.Y)*.5-R->Y,(A.Z+B.Z)*.5-R->Z);
                Skin.Quad(A,B,RingPoint(R[1],I+1),RingPoint(R[1],I),Radial);
            }
            if (I%2==0)
            {
                for (const FRing* R : {First,Last})
                    Base.Quad({R->X,R->Y,R->Z},RingPoint(*R,I),RingPoint(*R,I+1),
                              RingPoint(*R,I+2),{R==First ? -1. : 1.,0,0});
            }
        }
    };
    auto Tube = [](FSurface& Skin, FVector A, FVector B, double Radius)
    {
        const FVector Axis = (B-A).GetSafeNormal();
        const FVector Ref = FMath::Abs(Axis.Z)>.95 ? FVector(0,1,0) : FVector(0,0,1);
        const FVector U = FVector::CrossProduct(Axis,Ref).GetSafeNormal()*Radius;
        const FVector V = FVector::CrossProduct(Axis,U);
        FVector P=U;
        for (int32 I=1; I<=12; ++I)
        {
            const double Angle = UE_DOUBLE_PI*I/6.;
            const FVector Q = U*FMath::Cos(Angle)+V*FMath::Sin(Angle);
            Skin.Quad(A+P,A+Q,B+Q,B+P,P+Q);
            P=Q;
        }
    };

    // Venturi floor, central tub, shoulders and nose.
    Loft(Carbon,{{-2.18,0,.14,.49,.09},{-1.47,0,.087,.55,.04},{-1.15,0,.069,.79,.027},
                 {.42,0,.069,.82,.024},{.76,0,.101,.36,.047}});
    Loft(Shell,{{-2.13,0,.32,.16,.136},{-1.45,0,.325,.28,.207},{-.78,0,.367,.39,.266},
                {-.31,0,.339,.389,.246},{.21,0,.37,.351,.265},{.51,0,.399,.292,.222},
                {1.22,0,.421,.217,.138},{1.79,0,.386,.171,.112},{2.19,0,.304,.147,.093},
                {2.42,0,.244,.116,.076},{2.62,0,.19,.082,.046}},&Accent,3);
    Loft(Accent,{{2.4,0,.25,.124,.081},{2.59,0,.20,.102,.064},{2.68,0,.17,.066,.045}});
    Loft(Shell,{{-2.15,0,.429,.071,.065},{-1.67,0,.508,.145,.158},
                {-1.28,0,.561,.187,.232},{-.961,0,.656,.231,.326},
                {-.80,0,.702,.21,.405},{-.689,0,.746,.141,.328}},&Accent,5);
    Loft(Accent,{{-.96,0,.985,.089,.073},{-.78,0,1.047,.146,.118},{-.66,0,1.051,.123,.09}});
    Loft(Dark,{{-.663,0,1.051,.108,.078},{-.655,0,1.051,.106,.073}});
    Loft(Dark,{{-.76,0,.61,.27,.094},{-.299,0,.571,.302,.064},{.15,0,.569,.23,.072}});

    for (double S : {-1.,1.})
    {
        // Undercut sidepods, cooling ducts and cockpit surround.
        Loft(Shell,{{-1.51,S*.318,.277,.104,.096},{-1.261,S*.406,.305,.155,.151},
                    {-.981,S*.506,.337,.241,.198},{-.591,S*.534,.369,.267,.219},
                    {-.161,S*.539,.396,.275,.209},{.178,S*.541,.414,.266,.164},
                    {.321,S*.525,.443,.235,.111}},&Accent,7);
        Loft(Dark,{{.318,S*.525,.446,.215,.094},{.332,S*.525,.445,.213,.085}});
        Tube(Accent,{-1.115,S*.782,.094},{.39,S*.805,.093},.012);
        Loft(Shell,{{-.776,S*.299,.619,.096,.128},{-.357,S*.324,.614,.065,.096},
                    {.12,S*.289,.586,.072,.088},{.323,S*.267,.53,.043,.06}},&Accent,3);
        for (int32 J=0; J<6; ++J)
        {
            const double X=-.218-J*.072, Z=.611-J*.003;
            Tube(Carbon,{X,S*.455,Z-.014},{X-.067,S*.69,Z-.046},.011);
        }
        Tube(Carbon,{.041,S*.292,.59},{.074,S*.584,.712},.016);
        Loft(Shell,{{-.02,S*.608,.71,.104,.046},{.054,S*.608,.713,.098,.041},
                    {.101,S*.608,.71,.066,.023}},&Accent,5);
        Loft(Alloy,{{-.026,S*.608,.711,.09,.033},{-.018,S*.608,.711,.09,.034}});

        // Both arms terminate inside the hub and the tub. The hubs remain on
        // their steering axes when the wheel components rotate independently.
        for (double X : {Rear,Front})
        {
            const double Hub = S*Drive.car.setup.track*.5;
            Tube(Carbon,{X-.49,S*.118,.316},{X,Hub,.267},.024);
            Tube(Carbon,{X+.222,S*.09,.282},{X,Hub,.267},.024);
            Tube(Carbon,{X-.434,S*.092,.467},{X,Hub,.429},.022);
            Tube(Carbon,{X+.182,S*.077,.392},{X,Hub,.429},.022);
            Tube(Alloy,{X-.352,S*.121,.481},{X,Hub,.241},.015);
            Tube(Dark,{X+.075,S*.089,.357},{X+.082,Hub,.351},.014);
        }

        // Swept front wing elements, their endplates and nose pylons.
        for (int32 J=0; J<4; ++J)
        {
            auto Edge = [S,J](int32 K, bool bTrailing)
            {
                const double T=K/12.;
                return FVector(2.737-.111*T*T-.087*J-(bTrailing ? .114 : 0),S*.961*T,
                               .068+.047*J+.047*T*T+(bTrailing ? .038 : 0));
            };
            for (int32 K=0; K<12; ++K)
            {
                const FVector A=Edge(K,false), B=Edge(K,true), C=Edge(K+1,true), D=Edge(K+1,false);
                (J==3 ? Shell : Carbon).Quad(A,B,C,D,{0,0,1});
                Dark.Quad(A,B,C,D,{0,0,-1});
                Tube(J==0 ? Accent : Carbon,A,D,.0075);
            }
        }
        Loft(Shell,{{2.135,S*.952,.223,.014,.141},{2.339,S*.952,.214,.015,.132},
                    {2.554,S*.952,.161,.015,.092},{2.659,S*.952,.133,.011,.063}},&Accent,6);
        Tube(Carbon,{2.366,S*.073,.241},{2.604,S*.103,.104},.024);

        // Rear wing endplates, pylons and cockpit protection hoop.
        Loft(Shell,{{-2.601,S*.531,.801,.014,.195},{-2.38,S*.531,.739,.016,.226},
                    {-2.121,S*.531,.733,.012,.108}},&Accent,8);
        Tube(Carbon,{-1.85,S*.124,.287},{-2.411,S*.117,.781},.034);
        FVector Prev(-.748,S*.298,.697);
        for (FVector Next : {FVector(-.599,S*.297,.963),FVector(-.479,S*.293,.992),
                             FVector(-.218,S*.281,.989),FVector(.017,S*.217,.975),
                             FVector(.121,S*.119,.94),FVector(.163,0,.922)})
        {
            Tube(Halo,Prev,Next,.028);
            Prev=Next;
        }
    }
    Loft(Carbon,{{-2.446,0,.855,.53,.021},{-2.236,0,.761,.536,.047},{-2.142,0,.75,.53,.013}});
    Loft(Shell,{{-2.59,0,.969,.527,.018},{-2.395,0,.856,.532,.033}},&Accent,2);
    Loft(Carbon,{{-2.248,0,.355,.505,.028},{-2.07,0,.222,.491,.039}});
    for (int32 J=-3; J<=3; ++J)
        Loft(Carbon,{{-2.242,J*.151,.133,.009,.103},{-1.976,J*.151,.086,.01,.042}});
    Accent.Box({-2.251,0,.314},{.035,.065,.036});

    Tube(Halo,{.163,0,.922},{.204,0,.587},.025);
    Loft(Helmet,{{-.695,0,.721,.149,.101},{-.52,0,.704,.216,.127},{-.311,0,.632,.151,.095}});
    Loft(Helmet,{{-.662,0,.866,.071,.086},{-.572,0,.879,.133,.149},
                 {-.491,0,.882,.157,.163},{-.397,0,.868,.145,.151},
                 {-.317,0,.83,.126,.104},{-.274,0,.788,.085,.046}});
    Loft(Visor,{{-.508,0,.89,.161,.053},{-.393,0,.89,.153,.063},
                {-.296,0,.882,.109,.051},{-.271,0,.877,.069,.031}});

    const FLinearColor Bodies[] = {{.009f,.029f,.143f},{.463f,.546f,.61f},{.601f,.006f,.014f}};
    const FLinearColor Stripes[] = {{1.f,.124f,.004f},{.007f,.67f,.51f},{1.f,.7f,.071f}};
    Shell.Upload(Body,0,Paint,Bodies[Drive.paint]);
    Carbon.Upload(Body,1,Paint,{.011f,.015f,.021f});
    Accent.Upload(Body,2,Paint,Stripes[Drive.paint]);
    Alloy.Upload(Body,3,Paint,{.245f,.278f,.31f});
    Dark.Upload(Body,4,Paint,{.003f,.004f,.008f});
    Helmet.Upload(Body,5,Paint,Drive.paint==0 ? FLinearColor(1.f,.63f,.008f) : FLinearColor(.86f,.89f,.92f));
    Visor.Upload(Body,6,Paint,{.014f,.058f,.115f});
    Halo.Upload(Body,7,Paint,{.012f,.018f,.026f});

    // Rounded slick tyre shoulders, recessed ventilated wheel rims and hub nuts.
    for (int32 Index=0; Index<Wheels.Num(); ++Index)
    {
        auto* Wheel = Wheels[Index].Get();
        const bool bFront = Index<2;
        const double W = bFront ? .153 : .192;
        const double Lateral = Drive.car.setup.track * (Index%2==0 ? -.5 : .5);
        Wheel->SetRelativeLocation(FVector(bFront ? Front : Rear,Lateral,.36)*100.);
        FSurface Tyre, Rim, Hub, Marking;
        auto Arc = [](int32 K)
        {
            const double Angle=K*UE_DOUBLE_PI/30.;
            return FVector(FMath::Cos(Angle),0,FMath::Sin(Angle));
        };
        for (int32 J=0; J<60; ++J)
        {
            const FVector A=Arc(J), B=Arc(J+1);
            const FVector Sidewall(0,W-.032,0);
            Tyre.Quad(A*.36-Sidewall,A*.36+Sidewall,B*.36+Sidewall,B*.36-Sidewall,A+B);
            for (double S : {-1.,1.})
            {
                const FVector Axis(0,S,0);
                auto Ring = [&](FSurface& Layer, double R0, double Z0, double R1, double Z1, FVector Out)
                {
                    Layer.Quad(A*R0+Axis*Z0,B*R0+Axis*Z0,B*R1+Axis*Z1,A*R1+Axis*Z1,Out);
                };
                Ring(Tyre,.36,W-.032,.355,W-.013,A+B);
                Ring(Tyre,.355,W-.013,.336,W,Axis);
                Ring(Tyre,.336,W,.235,W,Axis);
                Ring(Marking,.317,W+.001,.309,W+.001,Axis);
                if (J%20<8) Ring(Marking,.294,W+.001,.277,W+.001,Axis);
                Ring(Rim,.242,W+.002,.225,W+.002,Axis);
                Ring(Hub,.225,W+.002,.216,W-.021,-A-B);
                Ring(Hub,.216,W-.021,.011,W-.021,Axis);
                if (J%5==0) Ring(Rim,.215,W-.011,.054,W-.011,Axis);
                Ring(Rim,.081,W-.009,.054,W-.009,Axis);
                Ring(Hub,.054,W-.009,.027,W,Axis);
                Ring(Marking,.028,W,.006,W,Axis);
            }
        }
        Tyre.Upload(Wheel,0,Paint,{.011f,.012f,.014f});
        Rim.Upload(Wheel,1,Paint,{.104f,.126f,.142f});
        Hub.Upload(Wheel,2,Paint,{.003f,.004f,.008f});
        Marking.Upload(Wheel,3,Paint,{.957f,.488f,.013f});
    }
}
