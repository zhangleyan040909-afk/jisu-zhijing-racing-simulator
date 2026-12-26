#include "ShanghaiRace.h"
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
    Grass.Upload(Pavement,0,Paint,{.095f,.23f,.076f});
    Road.Upload(Pavement,1,Paint,{.098f,.111f,.128f});
    White.Upload(Pavement,2,Paint,{.85f,.88f,.92f});
    Red.Upload(Pavement,3,Paint,{.81f,.026f,.021f});
    Teal.Upload(Pavement,4,Paint,{.012f,.76f,.57f});
    Graphite.Upload(Pavement,5,Paint,{.03f,.046f,.069f});
    Glass.Upload(Pavement,6,Paint,{.046f,.151f,.225f});
}

void AShanghaiCar::BuildCar()
{
    using namespace ShanghaiMesh;
    FSurface Shell, Carbon, Accent;
    struct FCrossSection { double X, Width, Bottom, Top; };
    const FCrossSection Hull[] = {
        {-2.17,.14,.12,.42},{-1.46,.31,.095,.56},{-.84,.4,.09,.75},
        {-.38,.38,.09,.64},{.30,.32,.105,.62},{1.34,.197,.241,.55},
        {2.45,.13,.123,.326},{2.71,.082,.123,.235}
    };
    auto Corner = [](FCrossSection P, double Sign, bool bTop)
    {
        return FVector(P.X,P.Width*Sign,bTop ? P.Top : P.Bottom);
    };
    for (int32 I=1; I<static_cast<int32>(UE_ARRAY_COUNT(Hull)); ++I)
    {
        const auto A = Hull[I-1], B = Hull[I];
        for (double Side : {-1.,1.})
            Shell.Quad(Corner(A,Side,false),Corner(A,Side,true),Corner(B,Side,true),
                       Corner(B,Side,false),{0,Side,0});
        Shell.Quad(Corner(A,-1,true),Corner(A,1,true),Corner(B,1,true),Corner(B,-1,true),
                   FVector::UpVector);
    }
    for (const FCrossSection End : {Hull[0],Hull[UE_ARRAY_COUNT(Hull)-1]})
        Shell.Quad(Corner(End,-1,false),Corner(End,-1,true),Corner(End,1,true),
                   Corner(End,1,false),{End.X,0,0});

    Carbon.Box({-.43,0,.081},{1.67,.746,.035});
    Carbon.Box({2.48,0,.109},{.236,.953,.024});
    Shell.Box({2.372,0,.193},{.156,.949,.023});
    Carbon.Box({-2.04,0,.54},{.091,.081,.403});
    Shell.Box({-2.24,0,.909},{.177,.555,.059});
    Accent.Box({-2.405,0,.934},{.036,.55,.038});
    Shell.Box({-1.,0,.76},{.296,.162,.272});
    Carbon.Box({-.713,0,.917},{.024,.128,.072});
    for (double Side : {-1.,1.})
    {
        Shell.Box({-.52,Side*.52,.332},{.682,.251,.208});
        Accent.Box({-.52,Side*.774,.408},{.681,.014,.043});
        Carbon.Box({.161,Side*.561,.399},{.03,.197,.083});
        Shell.Box({2.46,Side*.941,.178},{.235,.019,.11});
        Shell.Box({-2.16,Side*.54,.781},{.279,.019,.189});
        for (double X : {-Drive.car.setup.rearArm,Drive.car.setup.frontArm})
        {
            Carbon.Box({X,Side*.405,.327},{.06,.373,.03});
            Carbon.Box({X-.132,Side*.386,.416},{.041,.365,.019},Side*.26);
        }
    }
    Shell.Upload(Body,0,Paint,{.68f,.73f,.8f});
    Carbon.Upload(Body,1,Paint,{.015f,.018f,.027f});
    Accent.Upload(Body,2,Paint,{.024f,.76f,.61f});

    // Cylinders rotate about local Y. Each front wheel also steers about Z.
    for (int32 Index=0; Index<Wheels.Num(); ++Index)
    {
        auto* Wheel = Wheels[Index].Get();
        const bool bFront = Index<2;
        const double Width = bFront ? .153 : .192;
        const double Axle = bFront ? Drive.car.setup.frontArm : -Drive.car.setup.rearArm;
        const double Lateral = Drive.car.setup.track * (Index%2==0 ? -.5 : .5);
        Wheel->SetRelativeLocation(FVector(Axle,Lateral,.36)*100.);
        FSurface Tyre, Rim;
        for (int32 J=0; J<36; ++J)
        {
            auto Radial = [](int32 K)
            {
                const double Angle = K*UE_DOUBLE_PI/18.;
                return FVector(FMath::Cos(Angle),0,FMath::Sin(Angle));
            };
            const FVector A = Radial(J), B = Radial(J+1);
            const FVector Axis(0,Width,0);
            Tyre.Quad(A*.36-Axis,A*.36+Axis,B*.36+Axis,B*.36-Axis,A+B);
            for (double Sign : {-1.,1.})
            {
                const FVector Face = Axis*Sign;
                Tyre.Quad(A*.36+Face,A*.225+Face,B*.225+Face,B*.36+Face,Face);
                (J%3==0 ? Rim : Tyre).Quad(A*.225+Face,A*.024+Face,B*.024+Face,B*.225+Face,Face);
            }
        }
        Rim.Box({0,0,0},{.05,Width+.01,.05});
        Tyre.Upload(Wheel,0,Paint,{.019f,.022f,.025f});
        Rim.Upload(Wheel,1,Paint,{.36f,.40f,.47f});
    }
}
