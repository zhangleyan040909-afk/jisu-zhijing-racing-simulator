// Included from ShanghaiGeometry.cpp, after ShanghaiCar.inl. All authored
// coordinates below are metres in a pit-local frame (+X following race traffic).
#include "Components/RectLightComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/Texture2D.h"
#include "Sim/OpeningBlanket.h"

namespace ShanghaiStage
{
    using ShanghaiMesh::FSurface;
    using ShanghaiCoachwork::Tube;

    constexpr int32 CrewCount=4;
    // Per-technician component order in BuildStage. Actual pit service has
    // its own rig in ShanghaiPitCrew.inl and manipulates wheels independently.
    constexpr int32 FirstArm=3, ArmParts=4; // upper, forearm, palm, digits
    constexpr int32 BlanketSlot=FirstArm+ArmParts*2, Stride=BlanketSlot+2;
    constexpr int32 FirstParticle=CrewCount*Stride;
    constexpr int32 ParticleCount=32;
    constexpr int32 ContactIndex=FirstParticle+ParticleCount;

    double SplineRamp(double T, double Low, double High)
    {
        const double V=FMath::Clamp((T-Low)/(High-Low),0.,1.);
        return V*V*(3.-2.*V);
    }

    // Smooth ellipsoid for protective pads, gloves and helmet shells. The radius
    // used for the normals is independent on each axis, including the visor.
    void Round(FSurface& Skin,FVector Centre,FVector Radius,int32 Steps=12)
    {
        const int32 Levels=Steps/2;
        auto P=[&](double Angle,double Lat)
        {
            return Centre+Radius*FVector(FMath::Cos(Angle)*FMath::Cos(Lat),
                FMath::Sin(Angle)*FMath::Cos(Lat),FMath::Sin(Lat));
        };
        for (int32 I=0; I<Steps; ++I)
        {
            const double A=I*2.*UE_DOUBLE_PI/Steps, B=(I+1)*2.*UE_DOUBLE_PI/Steps;
            for (int32 K=0; K<Levels; ++K)
            {
                const double L=(double(K)/Levels-.5)*3.138;
                const double H=(double(K+1)/Levels-.5)*3.138;
                const FVector V=P(A,L), W=P(B,H);
                Skin.Quad(V,P(B,L),W,P(A,H),V+W-Centre*2.);
                const int32 End=Skin.Positions.Num();
                for (int32 J=End-4; J<End; ++J)
                    Skin.Normals[J]=((Skin.Positions[J]*.01-Centre)/(Radius*Radius)).GetSafeNormal();
            }
        }
    }

    // A wheel, a rubber shoulder and an open-sided wheel cover all share this
    // revolved section. Independent radii permit rounded shoulders and tyre beads.
    void Hoop(FSurface& Skin,FVector O,double R1,double R2,double Y1,double Y2,
              double Start=0.,double End=2.*UE_DOUBLE_PI,int32 Segments=36)
    {
        auto Unit=[](double A){return FVector(FMath::Cos(A),0.,FMath::Sin(A));};
        const FVector Y=FVector::RightVector;
        for(int32 I=0;I<Segments;++I)
        {
            const FVector U=Unit(Start+(End-Start)*I/Segments);
            const FVector V=Unit(Start+(End-Start)*(I+1)/Segments);
            Skin.Quad(O+Y*Y1+U*R1,O+Y*Y1+V*R1,O+Y*Y2+V*R2,O+Y*Y2+U*R2,
                (U+V)*FMath::Abs(Y2-Y1)+Y*(Y2>Y1 ? R1-R2 : R2-R1));
        }
    }

    void SpareTyre(FSurface& Tyre,FSurface& Alloy,FSurface& Label,FVector Centre,
                   double Half=.17)
    {
        Hoop(Tyre,Centre,.36,.36,-Half+.032,Half-.032);
        for(double Side : {-1.,1.})
        {
            Hoop(Tyre,Centre,.36,.34,Side*(Half-.032),Side*Half);
            Hoop(Tyre,Centre,.34,.233,Side*Half,Side*(Half+.005));
            Hoop(Alloy,Centre,.233,.218,Side*(Half+.005),Side*(Half+.013));
            Hoop(Alloy,Centre,.218,.194,Side*(Half+.013),Side*(Half-.05));
            Hoop(Label,Centre,.31,.295,Side*(Half+.007),Side*(Half+.008));
            const FVector Hub=Centre+FVector(0,Side*(Half-.075),0);
            for (int32 Spoke=0; Spoke<9; ++Spoke)
            {
                const double A=Spoke*2.*UE_DOUBLE_PI/9.;
                Tube(Alloy,Hub,Hub+FVector(.21*FMath::Cos(A),.03*Side,.21*FMath::Sin(A)),.013);
            }
            Round(Alloy,Hub,{.062,.030,.062});
        }
        Hoop(Alloy,Centre,.195,.195,-Half+.05,Half-.05);
    }

    UProceduralMeshComponent* Part(AActor* Owner)
    {
        auto* P=NewObject<UProceduralMeshComponent>(Owner);
        P->SetMobility(EComponentMobility::Movable);
        P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        P->SetCanEverAffectNavigation(false);
        P->SetupAttachment(Owner->GetRootComponent());
        P->RegisterComponent();
        return P;
    }

    void Workshop(AShanghaiCircuit* Course,UMaterialInterface* Paint,
                  UMaterialInterface* Light, const shsim::TrackPoint& Pit)
    {
        auto* Room=Part(Course);
        // Local origin maps exactly to the displayed car, ten metres from the
        // service stop. There is room for a complete orbit under the roof.
        Room->SetWorldLocationAndRotation(ShanghaiMesh::At(Pit,24.,0.)*100.,
            FRotator(0.,FMath::RadiansToDegrees(Pit.yaw),0.));
        FSurface Silver, Steel, Ink, Red, Gold, Wall, Glass, Lacquer, Glow, Monitor, Amber, Floor;
        const FVector Up=FVector::UpVector;
        Floor.Box({-3,3.86,-.064},{19.63,9.39,.063});
        Ink.Box({-3,4.,5.99},{19.59,8.8,.205});
        Ink.Box({-3,13.,2.85},{19.55,.31,2.99});
        for (double X : {-22.4,16.4})
        {
            Ink.Box({X,4.,2.85},{.25,8.8,3.});
            for (double H : {.29,2.58,4.54})
                Silver.Box({X+(X<0.?.26:-.26),4.,H},{.02,8.72,.035});
        }

        // Poured slab joints, inset rubber perimeter and narrow stop guides.
        for (int32 I=-11; I<=8; ++I)
            Ink.Box({2.*I+0.42,3.6,.0005},{.004,9.,.0005});
        for (int32 I=-2; I<=6; ++I)
            Ink.Box({-3,2.*I-.22,.0005},{19.5,.004,.0005});
        Ink.Box({-3,-4.28,.002},{19.4,.14,.002});
        for (int32 I=-132; I<=132; ++I)
            Steel.Box({-3.+I*.145,-4.28,.005},{.014,.129,.0015});
        for (double Side : {-1.,1.})
        {
            Wall.Box({.05,Side*1.67,.003},{3.48,.022,.001});
            Wall.Box({.05+Side*3.52,0,.003},{.022,1.69,.001});
            for (double Corner : {-1.,1.})
            {
                Red.Box({.05+3.27*Corner,Side*1.72,.004},{.31,.036,.0015});
                Red.Box({.05+3.54*Corner,Side*1.45,.004},{.041,.3,.0015});
            }
            for (double Axle : {-1.56,1.84})
                Ink.Box({Axle,.813*Side,.002},{.224,.23,.001});
            for (int32 J=0;J<10;++J)
                Steel.Box({Side*4.17,-4.+.68*J,.003},{.031,.175,.001});
        }
        Gold.Box({-3,-3.13,.003},{19.29,.024,.001});
        for(int32 J=0;J<26;++J)
            Red.Box({-20.+J*1.4,-4.77,.002},{.32,.03,.001});

        // Retracted doors, trusses and suspended task light channels.
        for(double X : {-21.99,-10.2,10.24,16.05})
        {
            Ink.Box({X,-4.04,2.9},{.30,.29,2.9});
            Steel.Box({X,-4.35,2.98},{.29,.04,2.95});
            Gold.Box({X,-4.418,.61},{.245,.032,.54});
            for(int32 K=0;K<4;++K)
                Ink.Box({X,-4.46,.29+.219*K},{.246,.024,.053});
        }
        Steel.Box({-3,-3.96,4.98},{19.5,.4,.59});
        for(int32 J=0; J<7; ++J)
            Ink.Box({-3,-3.546,4.5+.155*J},{19.44,.041,.021});
        Red.Box({-3,-3.901,4.395},{19.44,.34,.033});
        Amber.Box({-3,-3.562,4.36},{19.44,.012,.015});
        for (int32 J=0;J<13;++J)
        {
            const double X=J*3.-21.;
            Steel.Box({X,4.,5.41},{.091,8.7,.289});
            Ink.Box({X,4.,5.115},{.186,8.7,.047});
            for (int32 K=0; K<4; ++K)
            {
                const FVector A(X,1.9*K-3.,5.08);
                Tube(Silver,A,A+FVector(2.95,0,.57),.039);
            }
        }
        for (double Y : {-2.7,.15,3.9,7.96,11.2})
        {
            Steel.Box({-3,Y,4.88},{19.3,.124,.072});
            for (int32 I=-5;I<=3;++I)
                Glow.Box({4.*I,Y,4.794},{1.866,.077,.02});
        }
        for(double X : {-3.9,3.9})
        {
            for (double Y : {-1.33,1.34})
                Tube(Silver,{X,Y,4.17},{X,Y,5.59},.017);
            Ink.Box({X,0.,4.14},{.118,1.83,.064});
            Glow.Box({X,0.,4.069},{.069,1.78,.018});
        }

        // Racing operations consoles. Alternating thin faceplates, latches,
        // worktops, handles and lit telemetry traces on recessed displays.
        auto Console=[&](double X,double Y)
        {
            Ink.Box({X,Y,.58},{1.62,.62,.53});
            Silver.Box({X,Y,1.13},{1.69,.68,.044});
            Steel.Box({X,Y,1.184},{1.67,.665,.019});
            for(double Side : {-1.,1.})
            {
                for(int32 J=0;J<5;++J)
                {
                    const double H=.235+J*.183;
                    Lacquer.Box({X+Side*.809,Y-.633,H},{.791,.02,.083});
                    Silver.Box({X+Side*.809,Y-.669,H+.041},{.425,.017,.012});
                }
                const double Q=X+.804*Side;
                Steel.Box({Q,Y,1.52},{.046,.047,.365});
                Ink.Box({Q,Y-.113,1.83},{.741,.092,.411});
                Glass.Box({Q,Y-.211,1.83},{.701,.015,.374});
                Amber.Box({Q-.31,Y-.23,2.119},{.303,.009,.015});
                for (int32 K=0;K<21;++K)
                {
                    const double H=.041+.096*(1.+FMath::Sin(.58*K+Q));
                    Monitor.Box({Q-.578+K*.055,Y-.23,1.579+H*.5},{.018,.007,H*.5});
                    Silver.Box({Q-.578+K*.055,Y-.23,1.946+.047*FMath::Cos(K*.54)},
                        {.026,.007,.006});
                }
            }
        };
        for (int32 I=-5;I<=3;++I)
        {
            const double X=I*3.8;
            Wall.Box({X,12.5,2.72},{1.878,.138,2.66});
            Steel.Box({X,12.34,3.15},{1.874,.031,.47});
            Red.Box({X,12.289,2.676},{1.874,.031,.026});
            Console(X,11.47);
        }
        for (double X : {-10.9,11.09})
        {
            for (int32 J=0;J<3;++J)
            {
                const double Y=J*3.64-1.3;
                Lacquer.Box({X,Y,1.38},{.61,1.8,1.38});
                for (int32 K=-1;K<=1;++K)
                {
                    const double D=X>0. ? -1. : 1.;
                    Steel.Box({X+D*.635,Y+K*1.2,1.38},{.031,.584,1.347});
                    Silver.Box({X+D*.696,Y+K*1.2+.48,1.36},{.035,.025,.26});
                    Glow.Box({X+D*.676,Y+K*1.2,2.63},{.012,.428,.015});
                }
            }
        }
        // Spare wheels on two mobile racks near the edge of the bay.
        for (double X : {-8.98,8.98})
        {
            for (double H : {.11,.98})
            {
                for (double Side : {-1.,1.})
                {
                    Tube(Silver,{X+.21*Side,-1.21,H},{X+.21*Side,1.21,H},.038);
                    Tube(Steel,{X,-1.2*Side,.06},{X,-1.2*Side,1.69},.042);
                }
                for (int32 W=-2;W<=2;++W)
                    SpareTyre(Ink,Steel,H>.5 ? Wall : Red,{X,.449*W,H+.352});
            }
        }
        // Suspend hoses beyond the complete 360-degree camera envelope,
        // including the outermost showroom zoom and the raised camera.
        for(double Side : {-1.,1.})
        {
            const double X=7.92*Side;
            Tube(Steel,{X,1.65,4.92},{X,1.65,3.09},.043);
            Tube(Gold,{X,1.65,3.09},{X,1.65,2.57},.039);
            for (int32 I=0;I<26;++I)
            {
                auto Cable=[&](int32 K){return FVector(X+.068*FMath::Cos(K*1.2),
                    1.65+.068*FMath::Sin(K*1.2),2.57-.044*K);};
                Tube(Ink,Cable(I),Cable(I+1),.019);
            }
        }
        // Localisation by colour keeps the car readable during the factory tour.
        Floor.Upload(Room,0,Paint,{.079f,.092f,.111f},1.08f,.51f,.06f);
        Silver.Upload(Room,1,Paint,{.357f,.392f,.435f},0.f,.31f,.76f);
        Steel.Upload(Room,2,Paint,{.111f,.137f,.172f},0.f,.37f,.57f);
        Ink.Upload(Room,3,Paint,{.014f,.019f,.027f},0.f,.57f);
        Red.Upload(Room,4,Paint,{.745f,.033f,.023f},0.f,.28f,.16f);
        Gold.Upload(Room,5,Paint,{.9f,.312f,.026f},0.f,.37f,.08f);
        Wall.Upload(Room,6,Paint,{.67f,.704f,.75f},0.f,.28f,.18f);
        Glass.Upload(Room,7,Paint,{.014f,.039f,.054f},0.f,.17f,.58f);
        Lacquer.Upload(Room,8,Paint,{.022f,.037f,.057f},0.f,.31f,.35f);
        Glow.Upload(Room,9,Light,{2.65f,2.92f,3.32f});
        Monitor.Upload(Room,10,Light,{.16f,1.32f,1.69f});
        Amber.Upload(Room,11,Light,{2.4f,.37f,.068f});

        // Match the actual suspended strips. A warm back edge separates
        // the tyre from the bay, a diffuse row lights the consoles, and the
        // cool nose strip is the only local light that renders a shadow.
        struct FStrip
        {
            FVector Source,Aim;
            FLinearColor Colour;
            float Flux,Width,Height,Radius,Specular;
            bool bShadow;
        };
        const FStrip Strips[]={
            {{-368,-270,476},{-96,  0,65},{1.f,.721f,.446f},1090.f,326.f,19.f,777.f,.87f,false},
            {{   0, 794,476},{  0,935,93},{.71f,.822f,1.f}, 717.f,362.f,32.f,817.f,.62f,false},
            {{ 389,   0,403},{ 14, 12,53},{.84f,.924f,1.f},1260.f,351.f,17.f,738.f,.75f,true}
        };
        for (const auto& Strip:Strips)
        {
            auto* Lamp=NewObject<URectLightComponent>(Course);
            Lamp->SetupAttachment(Room);
            Lamp->SetMobility(EComponentMobility::Movable);
            Lamp->SetRelativeLocationAndRotation(Strip.Source,(Strip.Aim-Strip.Source).Rotation());
            Lamp->SetIntensityUnits(ELightUnits::Lumens);
            Lamp->SetIntensity(Strip.Flux);
            Lamp->SetSourceWidth(Strip.Width);
            Lamp->SetSourceHeight(Strip.Height);
            Lamp->SetAttenuationRadius(Strip.Radius);
            Lamp->SetLightColor(Strip.Colour);
            Lamp->SetSpecularScale(Strip.Specular);
            Lamp->SetCastShadows(Strip.bShadow);
            Lamp->ShadowResolutionScale=.6f;
            // Cull all three lights outside the bay approach.
            Lamp->SetMaxDrawDistance(3150.f);
            Lamp->SetMaxDistanceFadeRange(950.f);
            Lamp->RegisterComponent();
        }
    }


    #include "ShanghaiBoarding.inl"

    // Two runtime masks. The billboards use an engine translucent material with
    // a texture and a tint parameter; no external particle assets or modules.
    UTexture2D* Mask(bool bContact)
    {
        constexpr int32 Resolution=96;
        TArray<uint8> Pixels;
        Pixels.SetNumUninitialized(Resolution*Resolution*4);
        auto Hash=[](int32 X,int32 Y)
        {
            uint32 V=uint32(X)*61471u+uint32(Y)*13217u+35111u;
            V=(V^(V>>15))*2246822519u;
            return (V&65535u)/65535.;
        };
        auto Noise=[&Hash](double X,double Y)
        {
            const int32 I=FMath::FloorToInt(X),J=FMath::FloorToInt(Y);
            const double U=SplineRamp(X-I,0.,1.),V=SplineRamp(Y-J,0.,1.);
            return FMath::Lerp(FMath::Lerp(Hash(I,J),Hash(I+1,J),U),
                               FMath::Lerp(Hash(I,J+1),Hash(I+1,J+1),U),V);
        };
        for(int32 V=0;V<Resolution;++V)
        {
            for(int32 U=0;U<Resolution;++U)
            {
                const int32 Base=(V*Resolution+U)*4;
                const double X=2.*(U+.5)/Resolution-1.,Y=2.*(V+.5)/Resolution-1.;
                const double Radial=FMath::Sqrt(X*X+Y*Y);
                double Alpha;
                if (bContact)
                {
                    const double Q=FMath::Pow(FMath::Abs(X),3.)+FMath::Pow(FMath::Abs(Y),3.);
                    Alpha=.87*(1.-SplineRamp(Q,.034,.97));
                }
                else
                {
                    const double F=.54*Noise(X*4.,Y*4.)+.29*Noise(X*9.,Y*9.)+
                        .12*Noise(X*20.,Y*20.)+.05*Noise(X*37.,Y*37.);
                    Alpha=(1.-SplineRamp(Radial,.018,.996))*FMath::Clamp(1.44*F-.17,0.,1.);
                }
                Pixels[Base]=Pixels[Base+1]=Pixels[Base+2]=255;
                Pixels[Base+3]=uint8(FMath::RoundToInt(Alpha*255.));
            }
        }
        auto* T=UTexture2D::CreateTransient(Resolution,Resolution,PF_B8G8R8A8,NAME_None,
            TConstArrayView64<uint8>(Pixels.GetData(),Pixels.Num()));
        if (T) T->UpdateResource();
        return T;
    }

    void AlphaQuad(UProceduralMeshComponent* Mesh,UMaterialInterface* Template,
                   UTexture2D* Tex, bool bContact)
    {
        Mesh->SetCastShadow(false);
        if (!Template || !Tex) return;
        TArray<FVector> V,N;
        TArray<FVector2D> UV;
        TArray<int32> Triangles;
        auto Sheet=[&](double X,double Y,double Height,double HalfX,double HalfY)
        {
            const int32 Base=V.Num();
            auto Point=[&](double A,double B)
            {
                if (bContact)
                    V.Emplace((X+A*HalfX)*100.,(Y+B*HalfY)*100.,Height*100.);
                else
                    V.Emplace(0.,A*100.,B*100.);
                UV.Emplace(.5+.5*A,.5+.5*B);
                N.Add(bContact ? FVector::UpVector : FVector::ForwardVector);
            };
            Point(-1.,-1.); Point(-1.,1.); Point(1.,1.); Point(1.,-1.);
            Triangles.Append({Base,Base+1,Base+2,Base,Base+2,Base+3});
        };
        if (!bContact) Sheet(0.,0.,0.,1.,1.);
        else
        {
            Sheet(-.11,0.,.009,2.38,.875);
            const shsim::VehicleSetup Chassis;
            for(double Side : {-1.,1.})
                for(bool Front : {false,true})
                    Sheet(Front ? Chassis.frontArm : -Chassis.rearArm,
                        .5*Chassis.contactTrack(Front)*Side,.011,.429,.286);
        }
        Mesh->CreateMeshSection_LinearColor(0,V,Triangles,N,UV,TArray<FLinearColor>(),
            TArray<FProcMeshTangent>(),false,false);
        auto* MID=UMaterialInstanceDynamic::Create(Template,Mesh);
        MID->SetTextureParameterValue(TEXT("SlateUI"),Tex);
        MID->SetVectorParameterValue(TEXT("TintColorAndOpacity"),bContact ?
            FLinearColor(.003f,.005f,.009f,.69f) : FLinearColor(.83f,.877f,.925f,.75f));
        MID->SetScalarParameterValue(TEXT("OpacityFromTexture"),1.f);
        Mesh->SetMaterial(0,MID);
    }

}

#include "ShanghaiBoardingArm.inl"

void AShanghaiCar::BuildStage()
{
    using namespace ShanghaiStage;
    if (!IsValid(Raceway) || !StageParts.IsEmpty()) return;
    const auto Pit=Drive.track.at(shsim::Session::boxS);
    UMaterialInterface* Lamps=DisplayPaint ? DisplayPaint.Get() : Paint.Get();
    Workshop(Raceway,Paint,Lamps,Pit);
    BuildBoardingArm();
    auto NewPart=[&]() -> UProceduralMeshComponent*
    {
        auto* Mesh=Part(Raceway);
        Mesh->SetVisibility(false);
        StageParts.Add(Mesh);
        return Mesh;
    };
    StageParts.Reserve(ContactIndex+1);
    for(int32 I=0;I<CrewCount;++I)
    {
        Kneeboard(NewPart(),Paint);
        Jacket(NewPart(),Paint);
        Helmet(NewPart(),Paint);
        for(int32 Arm=0;Arm<2;++Arm)
        {
            Sleeve(NewPart(),Paint,false);
            Sleeve(NewPart(),Paint,true);
            Glove(NewPart(),Paint,Arm==0?-1.:1.);
            Fingers(NewPart(),Paint,Arm==0?-1.:1.);
        }
        Blanket(NewPart(),Paint,I<2,FRemoval(0.,I));
        PullBars(NewPart(),Paint);
    }
    UTexture2D* Plume=Mask(false);
    for(int32 I=0;I<ParticleCount;++I)
        AlphaQuad(NewPart(),SmokePaint,Plume,false);
    auto* Shadow=NewPart();
    AlphaQuad(Shadow,SmokePaint,Mask(true),true);
}


void AShanghaiCar::AnimateStage(float DeltaSeconds,float BoardingSeconds)
{
    using namespace ShanghaiStage;
    if (StageParts.Num()!=ContactIndex+1) return;
    PoseBoardingHand();
    const double Before=StageTime;
    StageTime+=FMath::Clamp(double(DeltaSeconds),0.,.12);
    const double Dt=StageTime-Before;
    if (bOpeningStage && !bGarage) UpdateCockpit();
    const bool bBoard=bOpeningStage && bGarage && BoardingSeconds>=0.f;
    const FTransform Chassis=GetActorTransform();
    auto SetPart=[&](int32 K,bool bShow)
    {
        UProceduralMeshComponent* P=StageParts[K].Get();
        if (P->IsVisible()!=bShow) P->SetVisibility(bShow);
        return P;
    };
    // Ambient contact only in the garage: on-track shadows must follow
    // independent wheel travel rather than an assumed flat floor.
    if (auto* Shadow=SetPart(ContactIndex,bGarage); bGarage)
        Shadow->SetWorldTransform(Chassis);

    // Never animate the on-track pit crew from this rig. In particular, a
    // transition straight from Walk to a race must put every blanket away.
    if (!bBoard)
    {
        if (StageParts[0]->IsVisible())
            for (int32 K=0;K<FirstParticle;++K) SetPart(K,false);
    }
    else
    {
        const bool bEnter=!StageParts[0]->IsVisible();
        for (int32 I=0;I<CrewCount;++I)
        {
            const int32 Base=I*Stride;
            const double S=(I%2==0) ? -1. : 1.;
            const double Axle=I<2 ? Drive.car.setup.frontArm : -Drive.car.setup.rearArm;
            const double TyreY=Drive.car.setup.contactTrack(I<2)*.5;
            const FRemoval Cue(BoardingSeconds,I);
            const FQuat Inward=FRotator(0,S>0. ? 0. : 180.,0.).Quaternion();
            const FQuat LocalQ=Chassis.GetRotation()*Inward;
            const double X=Axle+(I<2 ? Cue.rootX() : -Cue.rootX());
            const FVector Foot(X,(TyreY+Cue.operatorY())*S,.018);
            const FTransform Pose(LocalQ,Chassis.TransformPosition(Foot*100.));
            // Shift the chest over the handles for the initial latch, then
            // return upright as the blanket clears the tyre and takes weight.
            const double Breath=FMath::Sin(Cue.time*2.81+I*1.384);
            const double Lean=Cue.lean(I);
            const FQuat Tilt(FVector::ForwardVector,Lean);
            const FTransform Spine(Tilt,HipPivot-Tilt.RotateVector(HipPivot));
            SetPart(Base,true)->SetWorldTransform(Pose);
            SetPart(Base+1,true)->SetWorldLocationAndRotation(
                Pose.TransformPosition(Spine.GetTranslation()*100.),LocalQ*Tilt);
            const double Check=SplineRamp(Cue.time,3.2,4.1)*(1.-SplineRamp(Cue.time,5.2,6.1));
            const FQuat Look=FRotator(0.,S*Check*27.+Breath*2.,17.+6.*Cue.grip-11.*Cue.pull
                +3.*FMath::Sin(Cue.time*2.2+1.3*I)).Quaternion();
            SetPart(Base+2,true)->SetWorldLocationAndRotation(
                Pose.TransformPosition(Spine.TransformPosition(FVector(0.,-.169,1.10))*100.),LocalQ*Tilt*Look);
            for(int32 Arm=0;Arm<2;++Arm)
            {
                const int32 Slot=Base+FirstArm+Arm*ArmParts;
                Reach(SetPart(Slot,true),SetPart(Slot+1,true),SetPart(Slot+2,true),SetPart(Slot+3,true),
                      Pose,Spine,Arm==0 ? -1. : 1.,Cue);
            }
            const FVector Centre(X,S*(TyreY+Cue.clothY()),.36+Cue.lift());
            const FTransform CoverPose(LocalQ,Chassis.TransformPosition(Centre*100.));
            auto* Cover=SetPart(Base+BlanketSlot,true);
            Cover->SetWorldTransform(CoverPose);
            SetPart(Base+BlanketSlot+1,true)->SetWorldTransform(CoverPose);
            // Repose once after a skip or replay, and only stream vertices
            // during the peel. Transport and grips stay at the game rate.
            const int32 Frame=Cue.clothFrame();
            if(bEnter || LastBlanketFrame[I]!=Frame)
            {
                Blanket(Cover,Paint,I<2,FRemoval::clothPose(Frame));
                LastBlanketFrame[I]=Frame;
            }
            if(bEnter)
                for(int32 PartIndex=0;PartIndex<Stride;++PartIndex) {
                    const bool bGarment=PartIndex<FirstArm ||
                        (PartIndex<BlanketSlot && (PartIndex-FirstArm)%ArmParts<2);
                    TeamColours(StageParts[Base+PartIndex].Get(),Drive.paint,bGarment);
                }
        }
    }

    // Recycle a bounded pool. Particles are owned by the circuit, never by a
    // rotating tyre or the car. Their expanding diameter stores the age so
    // every puff continues drifting after the brake is released.
    const FVector Eye=Camera->GetComponentLocation();
    for(int32 K=0;K<ParticleCount;++K)
    {
        auto* Puff=StageParts[FirstParticle+K].Get();
        if(!Puff->IsVisible()) continue;
        const double Age=(Puff->GetComponentScale().Y-.185)/.813+Dt;
        if(Age>.868 || bGarage)
        {
            Puff->SetVisibility(false);
            continue;
        }
        const double Size=.185+.813*Age;
        const double Drift=FMath::Sin(K*3.8334+Age*3.);
        const FVector At=Puff->GetComponentLocation()+FVector(64.+37.*Drift,47.*Drift,68.+11.*Drift)*Dt;
        FRotator Facing=(Eye-At).Rotation();
        Facing.Roll=K*29.+Age*48.;
        Puff->SetWorldLocationAndRotation(At,Facing);
        Puff->SetWorldScale3D({1.,Size,Size*.873});
        if(auto* M=Cast<UMaterialInstanceDynamic>(Puff->GetMaterial(0)))
            M->SetVectorParameterValue(TEXT("TintColorAndOpacity"),
                FLinearColor(.79f,.835f,.876f,float(.83*(1.-SplineRamp(Age,.017,.849)))));
    }
    if (!bGarage && Drive.car.speed>12. && FMath::FloorToInt(StageTime*34.)>FMath::FloorToInt(Before*34.))
    {
        for(int32 I=0;I<4;++I)
        {
            if (Drive.car.wheels[I].brakeLock<=.75) continue;
            auto* Puff=SetPart(FirstParticle+StageSeed,true);
            StageSeed=(StageSeed+1)%ParticleCount;
            const double S=(I%2==0) ? -1. : 1.;
            const FVector At=Wheels[I]->GetComponentLocation()+Chassis.TransformVectorNoScale(
                {-9.,S*(11.+9.*FMath::Sin(StageTime*27.)),-20.});
            Puff->SetWorldLocationAndRotation(At,(Eye-At).Rotation());
            Puff->SetWorldScale3D({1.,.185,.167});
            if(auto* M=Cast<UMaterialInstanceDynamic>(Puff->GetMaterial(0)))
                M->SetVectorParameterValue(TEXT("TintColorAndOpacity"),FLinearColor(.79f,.835f,.876f,.91f));
        }
    }
}
