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
            // Cross products are in square metres, including millimetre-sized LCD strokes.
            FVector N = FVector::CrossProduct(D-A, B-A).GetSafeNormal(1.e-24);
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

#include "ShanghaiCar.inl"
#include "ShanghaiCockpit.inl"
