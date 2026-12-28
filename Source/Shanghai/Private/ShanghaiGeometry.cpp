#include "ShanghaiRace.h"
#include "Sim/Walls.h"
#include "Sim/VergeSegment.h"
#include "Sim/Canopy.h"
#include "Sim/Meadow.h"
#include "Sim/ShortGrass.h"
#include "Sim/AntingSky.h"
#include "Sim/AtmosphereMotion.h"
#include "Sim/VenuePlan.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Sim/Pavement.h"
#include "ShanghaiRoadFinish.h"
#include "Math/RandomStream.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Components/RectLightComponent.h"

#include <vector>
#include "ShanghaiPanelMap.h"

namespace ShanghaiMesh
{
    // Work in simulation metres until emitting the actual Unreal vertices.
    struct FSurface
    {
        TArray<FVector> Positions;
        TArray<FVector> Normals;
        TArray<int32> Indices;
        TArray<FVector2D> LineUV,SealUV;
        TArray<FLinearColor> Swatches;
        TArray<int32> QuadStarts;
        ShanghaiPanel::FLayout Layout;

        void Dress(FSurface& Part,const FVector& Waist,int32 Style,FLinearColor Tone,const FVector* Neck=nullptr)
        {
            const int32 Base=Positions.Num();
            const float Vary=.84f+.034f*float((Style*43)%10);
            const auto Room=shsim::exposure::gallery(Waist.X,Waist.Y);
            Tone.R*=Room.gain()+.12f*Room.reflected;
            Tone.G*=Room.gain();
            Tone.B*=Room.gain()+.038f*Room.shelter;
            const double Phase=shsim::ambient::audience(Waist.X,Waist.Y,Style);
            const double Sway=shsim::ambient::sway(Style);
            for(int32 I=0;I<Part.Positions.Num();++I)
            {
                const FVector& P=Part.Positions[I];
                const double H=P.Z*.01-Waist.Z;
                const float Fold=.74f+.23f*FMath::SmoothStep(-.08f,.38f,float(H))
                    +.08f*float(Part.Normals[I].Z);
                // Occlusion in the lap and under the chin is cooler than the top lighting.
                const float Shade=1.f-FMath::SmoothStep(-.35f,.56f,float(H)+.22f*float(Part.Normals[I].Z));
                float Lit=Fold*Vary;
                float Warmth=0.f;
                if(Neck){
                    const FVector D=P*.01-*Neck;
                    if(D.SizeSquared()<.066){
                        const float Elevation=float(D.Z);
                        const auto Band=[&](float Centre,float Span){
                            return 1.f-FMath::SmoothStep(0.f,Span,FMath::Abs(Elevation-Centre));
                        };
                        // Wrap the socket and under-jaw cavity. Vary the red
                        // channel across the cheek and ear, leaving hands alone.
                        const float Brim=Style%5>=2?.22f:.08f;
                        Lit*=.865f-.24f*Band(.106f,.025f)-.16f*Band(-.008f,.042f)
                            -Brim*FMath::SmoothStep(.064f,.15f,Elevation);
                        Warmth=.094f*Band(.074f,.047f);
                    }
                }
                if(Tone.A>.70f && Tone.A<.74f)
                    Lit*=.74f+.14f*float(Part.Normals[I].Z)+.095f*FMath::Sin(float(P.X*1.73+P.Y*1.61+P.Z*.54));
                Swatches.Emplace(Tone.R*Lit*(1.f-.15f*Shade+.49f*Warmth),Tone.G*Lit*(1.f-.075f*Shade-Warmth),
                    Tone.B*Lit*(1.f+.035f*Shade-Warmth),Tone.A);
                SealUV.Emplace(Phase,Sway*FMath::Clamp(H*2.1,0.,2.64));
            }
            Positions.Append(Part.Positions);
            Normals.Append(Part.Normals);
            for(int32 I:Part.Indices) Indices.Add(Base+I);
            Part.Positions.Reset();
            Part.Normals.Reset();
            Part.Indices.Reset();
        }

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
            QuadStarts.Add(Start);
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
                    UMaterialInterface* Paint, const FLinearColor& Colour,
                    float Layer=0.f, float Rough=.56f, float Metal=0.f, bool bTyre=false) const
        {
            TArray<FVector2D> UV, UvBlocks;
            UV.Reserve(Positions.Num());
            const bool bRotor=Layer>.39f && Layer<.49f;
            if(bRotor)
            {
                for(const FVector& P:Positions)UV.Emplace(P.X,P.Z);
            }
            else if(bTyre)
            {
                // Each quad carries its own unwrapped angle to avoid a seam at pi.
                // The rear casing is dished inboard. Derive the tread's centre
                // from its actual mesh, rather than the hub mounting plane.
                double YMin=0., YMax=0.;
                for (const FVector& V:Positions){YMin=FMath::Min(YMin,V.Y);YMax=FMath::Max(YMax,V.Y);}
                const double Centre=(YMin+YMax)*.5;
                double Reference=0.;
                for(int32 I=0;I<Positions.Num();++I)
                {
                    const FVector& P=Positions[I];
                    double T=FMath::Atan2(P.Z,P.X)/(2.*UE_DOUBLE_PI);
                    if(I%4==0) Reference=T;
                    if(T-Reference>.5) T-=1.;
                    if(T-Reference<-.5) T+=1.;
                    UV.Emplace(P.Y-Centre,T);
                }
            }
            else
            {
                // UE's procedural vertex stream uses half-precision UVs. A single
                // centimetre channel overflows beyond 655 m, including turns 11-13.
                // Interpolate both terms, then add them in the material. Shared
                // terrain vertices and road edges retain the same world phase.
                UvBlocks.Reserve(Positions.Num());
                for (const FVector& P : Positions)
                {
                    const FVector2D Position(P.X+.57*P.Z,P.Y+.71*P.Z);
                    const FVector2D Block(FMath::RoundToDouble(Position.X/512.),
                                          FMath::RoundToDouble(Position.Y/512.));
                    UvBlocks.Add(Block);
                    UV.Add(Position-Block*512.);
                }
            }
            // Orthogonalise the material's local U axis against the actual
            // smoothed normal. The default +X tangent degenerates on end caps.
            TArray<FProcMeshTangent> Basis;
            Basis.Reserve(Normals.Num());
            const FVector U=bTyre?FVector::RightVector:bRotor?FVector::ForwardVector:FVector(1.,0.,.57);
            for(int32 I=0; I<Normals.Num(); ++I)
            {
                const FVector N=Normals[I];
                FVector T=U-N*FVector::DotProduct(U,N);
                const FVector V=bTyre?FVector(-Positions[I].Z,0.,Positions[I].X):bRotor?FVector::UpVector:FVector(0.,1.,.71);
                if(T.SizeSquared()<.0001) T=FVector::CrossProduct(V,N);
                if(T.SizeSquared()<.0001) T=FVector::ForwardVector;
                Basis.Emplace(T.GetSafeNormal(),FVector::DotProduct(FVector::CrossProduct(N,T),V)<0.);
            }
            // Reuse the material's UV0 + 512 * UV1 convention. Dividing
            // the 32 cm block by 16 is exact in a half-precision channel.
            if(Layout.Enabled && !bTyre && !bRotor)
                Layout.Apply(Positions,Normals,[&](int32 I,const FVector2D& CM,const FVector& T,bool Flip){
                    const FVector2D Block(FMath::RoundToDouble(CM.X/32.),FMath::RoundToDouble(CM.Y/32.));
                    UV[I]=CM-Block*32.;
                    UvBlocks[I]=Block*(1./16.);
                    Basis[I]=FProcMeshTangent(T,Flip);
                });
            TArray<FVector2D> FacadeUV,GlazingUV;
            // Project the long axis of a vertical face against its height.
            // Limit magnitudes for the half floats used by the mesh proxy.
            if (Layer>.03f && Layer<.39f)
            {
                // Mixed batches also contain six-sided crowd shells. Each
                // real quad owns its origin, even after non-quad geometry.
                FacadeUV.SetNumZeroed(Positions.Num());
                const bool bGlass=Layer>=.25f && SealUV.IsEmpty();
                if(bGlass)GlazingUV.SetNumZeroed(Positions.Num());
                for(const int32 Start:QuadStarts)
                {
                    const FVector& A=Positions[Start];
                    const FVector& N=Normals[Start];
                    const bool bAlongY=FMath::Abs(N.X)>FMath::Abs(N.Y);
                    const double Block=FMath::FloorToDouble((bAlongY?A.Y:A.X)/10000.)*100.;
                    // Glass, glazed signs and spectator clothing share a draw.
                    // Limit recessed interiors to upright architectural panes.
                    const FVector Span=Positions[Start+2]-A;
                    const bool bWindow=bGlass && FMath::Abs(N.Z)<.5 && FMath::Abs(Span.Z)>60.
                        && Span.X*Span.X+Span.Y*Span.Y>6400.;
                    for(int32 I=Start; I<Start+4; ++I)
                    {
                        const FVector& P=Positions[I];
                        FacadeUV[I]={(bAlongY?P.Y:P.X)*.01-Block,P.Z*.01};
                        if(bWindow)GlazingUV[I]={N.X,N.Y};
                    }
                }
            }
            Component->CreateMeshSection_LinearColor(Section, Positions, Indices, Normals,
                UV, UvBlocks, FacadeUV.IsEmpty()?LineUV:FacadeUV, GlazingUV.IsEmpty()?SealUV:GlazingUV,
                Swatches, Basis, false, false);
            if (Section==34 && !Swatches.IsEmpty())
            {
                if(auto* Cloth=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finishes/M_Supporters.M_Supporters")))
                {
                    Component->SetMaterial(Section,Cloth);
                    return;
                }
            }
            if (Paint)
            {
                auto* Instance = UMaterialInstanceDynamic::Create(Paint, Component);
                Instance->SetVectorParameterValue(TEXT("Color"), Colour);
                if (Layer!=0.f || Rough!=.56f || Metal!=0.f)
                {
                    Instance->SetScalarParameterValue(TEXT("Layer"),Layer);
                    Instance->SetScalarParameterValue(TEXT("Roughness"),Rough);
                    Instance->SetScalarParameterValue(TEXT("Metallic"),Metal);
                }
                Component->SetMaterial(Section, Instance);
            }
        }
        // Each track batch is consumed exactly once. Release its staging
        // arrays before allocating the next component section and the crowd.
        void Consume(UProceduralMeshComponent* Component, int32 Section,
                     UMaterialInterface* Paint, const FLinearColor& Colour,
                     float Layer, float Rough, float Metal=0.f)
        {
            Upload(Component,Section,Paint,Colour,Layer,Rough,Metal);
            *this=FSurface{};
        }
    };

    FVector At(const shsim::TrackPoint& Point, double Right, double Height)
    {
        return FVector(Point.x - FMath::Sin(Point.yaw)*Right,
                       Point.y + FMath::Cos(Point.yaw)*Right,
                       shsim::surfaceAt(Point.station,Right).z+Height);
    }

    #include "ShanghaiFoliage.inl"
    #include "ShanghaiLandmarks.inl"
    #include "ShanghaiSurface.inl"
    #include "ShanghaiVenue.inl"
}

#include "ShanghaiMeadow.inl"
#include "ShanghaiVisibility.inl"

void AShanghaiCircuit::BuildRoad(const shsim::Circuit& Circuit)
{
    using namespace ShanghaiMesh;
    FSurface Grass, Road, White, Red, Teal, Graphite, Glass;
    FTrackLayers TrackLayers;
    AddTrackBed(Circuit,Grass,Road,White,Red,Teal,TrackLayers,Pavement,Paint);
    AddTyreMarks(Circuit,TrackLayers.Rubber,TrackLayers.Scuff);
    // Give only barrier faces a negative longitudinal UV. Paint on the
    // racing surface and vertical garage facades share the colour batches.
    const int32 WhiteStart=White.QuadStarts.Num(), RedStart=Red.QuadStarts.Num();
    FSurface Net;
    AddTrackWalls(Circuit,White,Red,Graphite,TrackLayers.Rail,Net);
    const int32 WhiteEnd=White.QuadStarts.Num(), RedEnd=Red.QuadStarts.Num();
    if(auto* Wire=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finishes/M_SafetyNet.M_SafetyNet")))
    {
        TArray<FVector2D> Weave;
        Weave.SetNumZeroed(Net.Positions.Num());
        for(int32 I:Net.QuadStarts)
        {
            // Quad may reverse the winding. Opposite strip endpoints
            // always differ in Z by the climb of the net, not the chord.
            const bool AlongFirst=FMath::Abs(Net.Positions[I+1].Z-Net.Positions[I].Z)<30.;
            const int32 U=I+(AlongFirst?1:3), V=I+(AlongFirst?3:1);
            const double Height=(Net.Positions[V]-Net.Positions[I]).Size()*.01;
            const double Width=(Net.Positions[U]-Net.Positions[I]).Size()*.01;
            Weave[U]={Width,0.};
            Weave[V]={0.,Height};
            Weave[I+2]={Width,Height};
        }
        Pavement->CreateMeshSection_LinearColor(37,Net.Positions,Net.Indices,Net.Normals,
            Weave,{}, {},false,false);
        Pavement->SetMaterial(37,Wire);
    }
    Net=FSurface{};
    AddDistanceBoards(Circuit,White,Red,Graphite);
    const int32 BeforeBanks=Grass.Positions.Num(),BeforeTurfBanks=TrackLayers.Turf.Positions.Num();
    AddInfield(Circuit,Grass);
    AddBanks(Circuit,Grass,TrackLayers.Turf);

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
        const auto A = Circuit.at(S-.15), B = Circuit.at(S+.15);
        const double HalfWidth = shsim::surfaceAt(S,0.).halfWidth;
        const double Right = S==0 ? 18. : HalfWidth;
        White.Quad(At(A,-HalfWidth,.015),At(A,Right,.015),At(B,Right,.015),
                   At(B,-HalfWidth,.015),FVector::UpVector);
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
    FSurface Foliage, LeafShade, LeafLight, Bark;
    const int32 GrassBefore=Grass.Positions.Num();
    // The Blender file is baked to flat, indexed material batches. Keep
    // load-time scratch and the bytes out of the persistent scene.
    shsim::VenuePlan Site;
    FSurface Pond,Granite,Promenade;
    {
        TArray<uint8> Bytes;
        FSurface* Palette[]={&Grass,&Road,&White,&Red,&TrackLayers.Rail,&Graphite,
                             &Glass,&Pond,&Granite,&Promenade,&TrackLayers.Gravel,&LeafShade};
        static_assert(UE_ARRAY_COUNT(Palette)==12);
        auto Append=[&](int Id,const shsim::VenuePlan::Corner* Corners){
            FSurface& Layer=*Palette[Id];
            const int32 FirstVertex=Layer.Positions.Num();
            for(int32 K=0;K<3;++K){
                const auto& V=Corners[K];
                Layer.Positions.Emplace(100.*V.x,100.*V.y,100.*V.z);
            }
            const auto& P=Layer.Positions;
            const auto N=FVector::CrossProduct(P[FirstVertex+2]-P[FirstVertex],
                                               P[FirstVertex+1]-P[FirstVertex]).GetSafeNormal();
            for(int32 K=0;K<3;++K)Layer.Normals.Add(N);
            Layer.Indices.Append({FirstVertex,FirstVertex+1,FirstVertex+2});
        };
        const FString File=FPaths::ProjectContentDir()/TEXT("Survey/Anting.sic");
        if(!FFileHelper::LoadFileToArray(Bytes,*File) || !Site.read(Bytes.GetData(),Bytes.Num(),Append)){
            UE_LOG(LogTemp,Error,TEXT("Invalid or missing Anting site geometry: %s"),*File);
        } else {
            UE_LOG(LogTemp,Display,TEXT("Loaded Anting site: %d setback areas"),int32(Site.zoneCount()));
            if(FParse::Param(FCommandLine::Get(),TEXT("ShanghaiGallery")))
            {
                const FString Report=FString::Printf(TEXT("Loaded Anting site: %d setback areas"),int32(Site.zoneCount()));
                FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("Site.txt")));
            }
        }
    }
    // Flatten only the remote ground grid and the backs of the berms;
    // the asphalt ribbon and collision surfaces are separate geometry.
    auto Grade=[&](FSurface& Ground,int32 Count){
        for(int32 I=0;I<Count;++I){
            auto& V=Ground.Positions[I];
            if(V.Z<=26.)continue;
            const double X=V.X*.01,Y=V.Y*.01;
            if(Site.reserved(X,Y,18.) && std::abs(Circuit.project(X,Y).offset)>22.)V.Z=26.;
        }
    };
    // Retention.r is pavement drainage only in the asphalt shader. In the
    // grass branch white leaves all existing ground and survey vertices alone.
    Grass.Swatches.Init(FLinearColor::White,Grass.Positions.Num());
    TrackLayers.Turf.Swatches.Init(FLinearColor::White,TrackLayers.Turf.Positions.Num());
    for(const auto& Strip:TrackLayers.Soil)
        for(int32 K=0;K<4;++K)Grass.Swatches[Strip.First+K].R=1.f-Strip.Coverage[K];
    Grade(Grass,GrassBefore);
    Grade(TrackLayers.Turf,TrackLayers.Turf.Positions.Num());
    // Recompute normals after the terrain has been cut for the road and
    // service foundations. Both turf colours share positions but use separate
    // index buffers, so accumulate by grid coordinate across the material seam.
    TArray<FVector> Slopes;
    Slopes.Init(FVector::ZeroVector,97*97);
    auto GridPass=[&](FSurface& Ground,bool bWrite){
        auto GridIndex=[](const FVector& V)->int32{
            const int32 X=FMath::RoundToInt(V.X/2400.)+48;
            const int32 Y=FMath::RoundToInt(V.Y/2400.)+38;
            if(X<0 || X>96 || Y<0 || Y>96 || FMath::Abs(V.X-(X-48)*2400.)>.01
                 || FMath::Abs(V.Y-(Y-38)*2400.)>.01)return INDEX_NONE;
            return Y*97+X;
        };
        for(int32 I=0;I<Ground.Indices.Num();I+=3){
            const auto* Id=Ground.Indices.GetData()+I;
            const auto& V=Ground.Positions;
            const int32 A=GridIndex(V[Id[0]]),B=GridIndex(V[Id[1]]),C=GridIndex(V[Id[2]]);
            if(A<0 || B<0 || C<0)continue;
            if(!bWrite){
                const auto N=FVector::CrossProduct(V[Id[2]]-V[Id[0]],V[Id[1]]-V[Id[0]]);
                if(N.Z>0.){Slopes[A]+=N; Slopes[B]+=N; Slopes[C]+=N;}
            }else{
                Ground.Normals[Id[0]]=Slopes[A].GetSafeNormal();
                Ground.Normals[Id[1]]=Slopes[B].GetSafeNormal();
                Ground.Normals[Id[2]]=Slopes[C].GetSafeNormal();
            }
        }
    };
    for(bool bWrite:{false,true}){
        GridPass(Grass,bWrite);
        GridPass(TrackLayers.Turf,bWrite);
    }
    AddLandmarks(Circuit,White,Red,Teal,Graphite,Glass,&Site);
    Meadow=MakeShared<FShanghaiMeadow>();
    MeadowCells.SetNum(shsim::meadow::Pool::capacity);
    using EGround=shsim::meadow::Kind;
    Meadow->Collect(Grass,EGround::Field,BeforeBanks,GrassBefore);
    Meadow->Collect(TrackLayers.Turf,EGround::Field,BeforeTurfBanks);
    Meadow->Collect(Pond,EGround::Water);
    for(const auto* Paved:{&Road,&TrackLayers.Apron,&TrackLayers.Runoff,&TrackLayers.Gravel,&Granite,&Promenade})
        Meadow->Collect(*Paved,EGround::Cover,-1,-1,.012);
    // Ignore small fittings on buildings, but mask their horizontal slabs.
    for(const auto* Built:{&Graphite,&White,&Red,&Glass})
        Meadow->Collect(*Built,EGround::Cover,-1,-1,.32);
    FCanopyMesh Crown;
    const FPlantGround Soil(Grass,TrackLayers.Turf);
    int32 HighCrowns=0;
    AddTrees(Circuit,Graphite,Foliage,LeafShade,LeafLight,Bark,[&](const FVector& Base,double H,double W,double Seed,double Range){
        Crown.Tree(Base,H,W,Seed,Range,Soil);
    },[&](const FVector& Base,double H,double W,double Phase,double Tone){
        const FVector Face=FVector(-Base.X,303.-Base.Y,0.).GetSafeNormal();
        const FVector Right(-Face.Y,Face.X,0.);
        Crown.Card(Base,Right*W,FVector::UpVector*H+Face*1.62,
            Face*.85+FVector::UpVector*.45,int32(Phase*9.7)%3,.78*FMath::Sin(Phase*.56),
            Tone,Phase*.02,.09,.23*FMath::Sin(Phase));
    },[&Site](double X,double Y,double Radius){return Site.reserved(X,Y,Radius);},&Soil,
        [&](const FVector& Base,double H,double W,double Phase,double Station){
            Meadow->Map.shelter(Base.X,Base.Y,W*.79);
            const bool Bank=Station>=408. && Station<735.;
            // Fully connected fork/crown geometry at braking backdrops.
            // Reassign the same detail share from remote shelterbelts.
            const bool BrakeView=(Station>4700. && Station<4870.) ||
                (Station>1490. && Station<1630.) || (Station>3080. && Station<3190.);
            const double Threshold=BrakeView?.61:.951;
            if(!Bank && FMath::Cos(Phase*.643)<=Threshold)return false;
            ++HighCrowns;
            auto Stem=[&](FVector A,FVector B,double Root,double End,double Twist,int32 Facets){
                AvenueWood(Bark,A,B,Root,End,Twist,Facets);
            };
            // Reuse existing high-detail slots across the lap. Preserve
            // upright specimens in narrow stands and along the promenade.
            const bool Broad=W>.229*H && FMath::Sin(Phase*1.37+.013*Station)>-.53;
            if(Bank || Broad || (BrakeView && W>.25*H))Crown.BankTree(Base,H,W,Phase,Soil,Stem);
            else Crown.Specimen(Base,H,W,Phase,Soil,false,Stem);
            return true;
        });
    int32 Planted=0;
    Site.forTrees([&](double X,double Y,double R,int32 Seed){
        if((std::abs(X)<260. && Y>-80. && Y<210.) || std::abs(Circuit.project(X,Y).offset)<34.)return;
        Meadow->Map.shelter(X,Y,R*.72);
        const double Phase=.7624*Seed;
        const double H=R*(2.56+.38*FMath::Sin(Phase*3.17));
        const bool OnPlaza=FMath::Square(X-155.)+FMath::Square(Y+387.)<220.*220.;
        const FVector Base(X,Y,OnPlaza?1.62:Soil.Height(X,Y)),Up=FVector::UpVector;
        const bool Detail=Y< -80. && Y> -378. && X>-250. && X<370.;
        if(Detail){
            auto Stem=[&](FVector A,FVector B,double Root,double End,double Twist,int32 Facets){
                AvenueWood(Bark,A,B,Root,End,Twist,Facets);
            };
            if(X>12. && X<254. && Y> -292. && Y< -142.){
                ++HighCrowns;
                Crown.Specimen(Base,H,R,Phase,Soil,OnPlaza,Stem);
            }else Crown.Avenue(Base,H,R,Phase,Soil,OnPlaza,Stem);
        } else {
            AvenueWood(Bark,Base-Up*.33,Base+Up*(H*.65),.14,.073,Phase,5);
            const bool Narrow=FMath::Cos(Phase*2.48)>.53;
            const double Height=H*(Narrow?1.19:.96),Spread=R*(Narrow?.584:.95);
            AddLeafClump(Seed%3?Foliage:LeafLight,Base+Up*(Height*.654),
                         {Spread*.365,Spread*.397,Height*.187},Phase);
            Crown.Tree(Base,Height,Spread,Phase,125.,Soil);
        }
        ++Planted;
    });
    UE_LOG(LogTemp,Display,TEXT("Anting avenue trees: %d"),Planted);
    UE_LOG(LogTemp,Display,TEXT("Open canopies including T2 and promenade: %d"),HighCrowns);
    Crown.Upload(Pavement,32,Spray);
    if(Spray)BranchWeather=Pavement->CreateDynamicMaterialInstance(32,Spray);
    Crown=FCanopyMesh{};
    // Road-local coordinates stay small in half precision. UV2 has lateral
    // metres and the tyre-line offset, UV3 has the longitudinal phase and
    // cycle index.    The zero sentinel keeps other mesh sections unmarked.
    for(FSurface* Layer:{&Road,&TrackLayers.Worn,&TrackLayers.Rubber,&TrackLayers.Scuff})
    {
        Layer->LineUV.SetNumZeroed(Layer->Positions.Num());
        Layer->SealUV.SetNumZeroed(Layer->Positions.Num());
        Layer->Swatches.Init(FLinearColor(.5f,0.f,0.f,1.f),Layer->Positions.Num());
    }
    for(const auto& Strip:TrackLayers.Ribbons)
    {
        auto Set=[&](int32 I,double T,double D){
            const double S=shsim::profile::station(Strip.S+T);
            const double Width=shsim::profile::interpolate(S,shsim::profile::widths).value;
            const auto State=shsim::paving::sample(S,D,Width,0.);
            // Encode signed drainage as UNORM, independent of the UV wrap.
            const auto Bed=shsim::surfaceAt(S,D);
            const double Hold=shsim::paving::retentionBase(Bed,shsim::paving::ripple(S,D));
            Strip.Layer->Swatches[Strip.First+I]=FLinearColor(float(.5+.5*Hold),float(.5+6.*Bed.bank),float((Width-6.9)*.7),1.f);
            Strip.Layer->LineUV[Strip.First+I]={D+16.,State.offset};
            // Ninety periods close the lap. Add T after wrapping so that
            // even a quad across phase zero interpolates in the travel sense.
            Strip.Layer->SealUV[Strip.First+I]={ShanghaiRoadFinish::localStation(Strip.S,T),
                ShanghaiRoadFinish::tyrePeriod(Strip.S,T,State.offset)};
        };
        const bool bReverse=Strip.A1<Strip.A0;
        Set(0,0.,Strip.A0);
        Set(bReverse?3:1,0.,Strip.A1);
        Set(2,Strip.Span,Strip.B1);
        Set(bReverse?1:3,Strip.Span,Strip.B0);
    }
    auto PanelUV=[](FSurface& Skin,int32 First,int32 End){
        Skin.LineUV.SetNumZeroed(Skin.Positions.Num());
        for(int32 Q=First;Q<End;++Q){
            const int32 I=Skin.QuadStarts[Q];
            if(FMath::Abs(Skin.Normals[I].Z)>.09) continue;
            const FVector A=Skin.Positions[I];
            const bool AlongFirst=FMath::Abs(Skin.Positions[I+1].Z-A.Z)<25.;
            const int32 U=I+(AlongFirst?1:3), V=I+(AlongFirst?3:1);
            const double Width=(Skin.Positions[U]-A).Size()*.01;
            const double Height=(Skin.Positions[V].Z-A.Z)*.01;
            if(Width<.82 || Height<.6) continue;
            Skin.LineUV[I]={-1.,0.};
            Skin.LineUV[U]={-1.-Width,0.};
            Skin.LineUV[V]={-1.,Height};
            Skin.LineUV[I+2]={-1.-Width,Height};
        }
    };
    PanelUV(White,WhiteStart,WhiteEnd);
    PanelUV(Red,RedStart,RedEnd);
    for(FSurface* Layer:{&White,&Red})Layer->SealUV.SetNumZeroed(Layer->Positions.Num());
    for(const auto& Rib:TrackLayers.Shoulders)
    {
        auto Set=[&](int32 I,int32 T,int32 Edge){
            Rib.Layer->LineUV[Rib.First+I]={ShanghaiRoadFinish::shoulderTag+.275*(Rib.Rib+Edge),
                                            double(Rib.S%3+T)};
            Rib.Layer->SealUV[Rib.First+I]={ShanghaiRoadFinish::kerbWear(Rib.S+T,Rib.Side),0.};
        };
        Set(0,0,0);
        Set(Rib.Side<0?3:1,0,1);
        Set(2,Rib.Step,1);
        Set(Rib.Side<0?1:3,Rib.Step,0);
    }
    Grass.Consume(Pavement,0,Paint,{.059f,.104f,.032f},4.f,.86f);
    Road.Consume(Pavement,1,Paint,{.037f,.042f,.049f},1.f,.79f);
    White.Consume(Pavement,2,Paint,{.85f,.88f,.92f},1.f,.58f);
    Red.Consume(Pavement,3,Paint,{.81f,.026f,.021f},1.f,.54f);
    Teal.Consume(Pavement,4,Paint,{.012f,.76f,.57f},1.f,.53f);
    Graphite.Consume(Pavement,5,Paint,{.03f,.046f,.069f},.2f,.52f,.18f);
    Glass.Consume(Pavement,6,Paint,{.046f,.151f,.225f},.3f,.15f,.58f);
    Foliage.Consume(Pavement,7,Paint,{.030f,.066f,.020f},4.32f,.76f);
    TrackLayers.Worn.Consume(Pavement,8,Paint,{.040f,.045f,.052f},1.04f,.74f);
    TrackLayers.Rubber.Consume(Pavement,9,Paint,{.038f,.043f,.050f},1.15f,.69f);
    TrackLayers.Scuff.Consume(Pavement,10,Paint,{.030f,.032f,.038f},1.24f,.67f);
    TrackLayers.Apron.Consume(Pavement,11,Paint,{.118f,.128f,.139f},1.f,.8f);
    TrackLayers.Runoff.Consume(Pavement,12,Paint,{.015f,.265f,.157f},1.f,.58f);
    TrackLayers.Gravel.Consume(Pavement,13,Paint,{.248f,.205f,.154f},5.f,.93f);
    TrackLayers.Rail.Consume(Pavement,14,Paint,{.117f,.143f,.162f},.2f,.36f,.61f);
    TrackLayers.Turf.Consume(Pavement,15,Paint,{.048f,.098f,.024f},4.f,.9f);
    LeafShade.Consume(Pavement,16,Paint,{.013f,.036f,.017f},4.32f,.81f);
    LeafLight.Consume(Pavement,17,Paint,{.062f,.105f,.028f},4.32f,.80f);
    Bark.Consume(Pavement,35,Paint,{.068f,.043f,.024f},.04f,.86f);
    AddVenue(Circuit,Pavement,Paint,&Site);
    if(Pavement->GetMaterial(34))CrowdWeather=Pavement->CreateDynamicMaterialInstance(34);
    Pond.Consume(Pavement,38,Paint,{.019f,.071f,.072f},6.f,.162f,.19f);
    Granite.Consume(Pavement,39,Paint,{.349f,.312f,.265f},7.f,.683f);
    Promenade.Consume(Pavement,40,Paint,{.156f,.166f,.173f},7.f,.727f);
    Meadow->MaskVenue(Pavement);
    ShanghaiVisibility::Partition(this,Pavement,VenueCells);
}

void AShanghaiCircuit::SetVerge(int32 Level,const shsim::Circuit& Circuit)
{
    // Independent bounds keep far-away blades out of the near shadow cascades.
    if(Meadow)Meadow->Quality=Level;
    if(!BladeWeather && !TuftWeather)
    {
        UMaterialInterface* Solid=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finishes/M_GrassBlade.M_GrassBlade"));
        if(Solid)BladeWeather=UMaterialInstanceDynamic::Create(Solid,this);
        if(Spray)TuftWeather=UMaterialInstanceDynamic::Create(Spray,this);
        for(auto* Layer:{BladeWeather.Get(),TuftWeather.Get()})if(Layer){
            Layer->SetScalarParameterValue(TEXT("VergeCover"),1.f);
            Layer->SetScalarParameterValue(TEXT("VergeMoisture"),FMath::Max(0,Moisture)*.01f);
        }
    }
    if(Level>0 && !bHasVerge)
    {
        constexpr int32 Step=144;
        for(int32 Begin=0;Begin<int32(shsim::Circuit::Length);Begin+=Step){
            const int32 End=FMath::Min(Begin+Step,int32(shsim::Circuit::Length));
            ShanghaiMesh::FCanopyMesh Blades,Band;
            if(BladeWeather)Blades.Grass(Circuit,Begin,End);
            if(Spray)Band.Tufts(Circuit,Begin,End);
            if(!Blades.Points.Num() && !Band.Points.Num())continue;
            auto* Cell=NewObject<UProceduralMeshComponent>(this);
            Cell->SetupAttachment(GetRootComponent());
            Cell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Cell->SetGenerateOverlapEvents(false);
            Cell->SetCanEverAffectNavigation(false);
            Cell->SetVisibleInRayTracing(false);
            Cell->SetCastShadow(true);
            Cell->bCastShadowAsTwoSided=true;
            Blades.Upload(Cell,0,BladeWeather);
            Band.Upload(Cell,1,TuftWeather);
            Cell->RegisterComponent();
            VergeCells.Add(Cell);
        }
        bHasVerge=true;
    }
    bActiveVerge=Level>0 || Meadow.IsValid();
    if(!bActiveVerge)ClearVergePath();
    for(auto& Cell:VergeCells){
        Cell->SetCullDistance(Level>1?33400.f:23300.f);
        Cell->SetVisibility(Level>0);
    }
}

void AShanghaiCircuit::StirVerge(double X,double Y,double Yaw,double Speed,double Now)
{
    if(!bActiveVerge)return;
    WheelWake.update(X,Y,Now);
    const FLinearColor Runner(float(X),float(Y),float(FMath::Max(0.,Speed)),1.f);
    const FLinearColor Bearing(float(FMath::Cos(Yaw)),float(FMath::Sin(Yaw)),1.f,1.f);
    const auto Trail=[&](int32 I){
        const auto& P=WheelWake.tail[I];
        return FLinearColor(float(P.x),float(P.y),shsim::field::projectedStrength(WheelWake,I),1.f);
    };
    static const FName Keys[]={TEXT("VergeRunner"),TEXT("VergeBearing"),TEXT("VergePrintA"),
                               TEXT("VergePrintB"),TEXT("VergePrintC")};
    const FLinearColor Values[]={Runner,Bearing,Trail(0),Trail(1),Trail(2)};
    for(auto* Layer:{BladeWeather.Get(),TuftWeather.Get()})if(Layer)
        for(int32 I=0;I<5;++I)Layer->SetVectorParameterValue(Keys[I],Values[I]);
}

void AShanghaiCircuit::SetLights(int32 Count)
{
    if (Lit==Count) return;
    Lit=Count;
    for (int32 I=0; I<5; ++I)
        if (auto* Light=Cast<UMaterialInstanceDynamic>(Pavement->GetMaterial(23+I)))
            Light->SetVectorParameterValue(TEXT("Color"), I<Count ?
                FLinearColor(12.f,.015f,.005f) : FLinearColor(.042f,.003f,.003f));
}

#include "ShanghaiCar.inl"
#include "ShanghaiCockpit.inl"
#include "ShanghaiGhost.inl"
#include "ShanghaiGloves.inl"
#include "ShanghaiPitCrew.inl"
#include "ShanghaiStage.inl"
