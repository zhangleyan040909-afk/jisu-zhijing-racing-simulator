// Included from ShanghaiGeometry.cpp, after ShanghaiCar.inl. All authored
// coordinates below are metres in a pit-local frame (+X following race traffic).
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/RectLightComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/Texture2D.h"

namespace ShanghaiStage
{
    using ShanghaiMesh::FSurface;
    using ShanghaiCoachwork::Tube;

    constexpr int32 CrewCount=4;
    constexpr int32 Stride=9;
    constexpr int32 SignalIndex=CrewCount*Stride;
    constexpr int32 FirstParticle=SignalIndex+1;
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
        Floor.Upload(Room,0,Paint,{.109f,.124f,.142f},1.f,.43f,.09f);
        Silver.Upload(Room,1,Paint,{.388f,.423f,.464f},0.f,.29f,.67f);
        Steel.Upload(Room,2,Paint,{.111f,.137f,.172f},0.f,.37f,.57f);
        Ink.Upload(Room,3,Paint,{.014f,.019f,.027f},0.f,.57f);
        Red.Upload(Room,4,Paint,{.745f,.033f,.023f},0.f,.28f,.16f);
        Gold.Upload(Room,5,Paint,{.9f,.312f,.026f},0.f,.37f,.08f);
        Wall.Upload(Room,6,Paint,{.67f,.704f,.75f},0.f,.28f,.18f);
        Glass.Upload(Room,7,Paint,{.014f,.039f,.054f},0.f,.17f,.58f);
        Lacquer.Upload(Room,8,Paint,{.027f,.049f,.081f},0.f,.26f,.39f);
        Glow.Upload(Room,9,Light,{2.65f,2.92f,3.32f});
        Monitor.Upload(Room,10,Light,{.16f,1.32f,1.69f});
        Amber.Upload(Room,11,Light,{2.4f,.37f,.068f});

        for (int32 I=0;I<3;++I)
        {
            auto* Lamp=NewObject<URectLightComponent>(Course);
            Lamp->SetupAttachment(Room);
            Lamp->SetMobility(EComponentMobility::Movable);
            Lamp->SetRelativeLocation(FVector((I-1)*360.,I==1 ? 533. : 8.,405.));
            Lamp->SetRelativeRotation(FRotator(I==1 ? -85. : -58., I==1 ? 96. : I==0 ? 0. : 180.,0.));
            Lamp->SetIntensityUnits(ELightUnits::Lumens);
            Lamp->SetIntensity(I==1 ? 890.f : 1190.f);
            Lamp->SetSourceWidth(342.f);
            Lamp->SetSourceHeight(22.f);
            Lamp->SetAttenuationRadius(870.f);
            Lamp->SetLightColor(I==0 ? FLinearColor(.76f,.88f,1.f) : FLinearColor(1.f,.902f,.78f));
            Lamp->SetCastShadows(false);
            Lamp->RegisterComponent();
        }
        auto* Haze=NewObject<UExponentialHeightFogComponent>(Course);
        Haze->SetupAttachment(Course->GetRootComponent());
        Haze->SetMobility(EComponentMobility::Movable);
        Haze->SetFogDensity(.009f);
        Haze->SetFogHeightFalloff(.36f);
        Haze->SetFogMaxOpacity(.33f);
        Haze->SetStartDistance(1300.f);
        Haze->SetFogInscatteringColor({.53f,.592f,.663f});
        Haze->SetDirectionalInscatteringColor({.97f,.657f,.391f});
        Haze->SetDirectionalInscatteringExponent(13.f);
        Haze->SetDirectionalInscatteringStartDistance(400.f);
        Haze->RegisterComponent();
    }


    // The pit team is modelled in a kneeling posture, facing local -Y. Upper
    // arms and forearms are independent meshes and solved to glove positions.
    // The work suit has stitched shoulder caps, a three-piece collar, a broad
    // lap belt and two protective knee cups, all with smooth round profiles.
    void Suit(UProceduralMeshComponent* Mesh, UMaterialInterface* Paint)
    {
        FSurface Fabric, Trim, Pads, Tape;
        const FVector Waist(0.,.054,.532), Neck(0.,-.137,.926);
        Round(Fabric,Waist,{.178,.144,.124},16);
        Round(Fabric,{0.,-.014,.678},{.17,.136,.212},16);
        Round(Fabric,{0.,-.087,.831},{.201,.141,.184},18);
        Round(Pads,{0,.041,.587},{.189,.147,.045},16);
        Pads.Box({0,-.103,.59},{.064,.018,.034});
        Trim.Box({0,-.126,.59},{.041,.005,.011});
        // A low knee board with four inset rollers supports the wheel-gun
        // operator's lateral travel without moving either knee through a tyre.
        Pads.Box({0.,-.02,.002},{.294,.321,.013});
        for(double X : {-.258,.258})
            for (double Y : {-.29,.25})
                Round(Pads,{X,Y,-.004},{.035,.028,.014},8);
        Tube(Fabric,Neck,Neck+FVector(0,-.043,.142),.091);
        Tube(Trim,{0,-.143,.964},{0,-.152,.993},.108);
        Tube(Tape,{0,-.168,.984},{0,-.174,1.004},.105);
        for(double S : {-1.,1.})
        {
            const FVector Hip(.103*S,.057,.515);
            const FVector Knee=S<0. ? FVector(-.18,-.182,.095) : FVector(.228,-.364,.411);
            const FVector Ankle=S<0. ? FVector(-.211,.216,.083) : FVector(.231,-.198,.082);
            const FVector Shoulder(.183*S,-.107,.91);
            const FVector Boot=Ankle+FVector(0.,S<0. ? .088 : -.052,-.016);
            Tube(Fabric,Hip,Knee,.09);
            Tube(Fabric,Knee,Ankle,.071);
            Round(Fabric,Knee,{.092,.091,.084});
            Round(Pads,Knee+FVector(0.,-.048,-.015),{.085,.06,.071});
            Round(Pads,Boot,{.062,.142,.063});
            Round(Fabric,Ankle+FVector(0,0,.025),{.069,.073,.067});
            Tube(Trim,Boot+FVector(.06*S,-.051,.022),Boot+FVector(.06*S,.044,-.022),.009);
            Round(Fabric,Shoulder,{.081,.089,.085},16);
            Tube(Trim,{.145*S,-.181,.977},{.084*S,-.201,.96},.012);
            Tube(Trim,{.142*S,.001,.947},{.092*S,.033,.923},.017);
            Tube(Tape,{.127*S,.037,.889},{.031*S,.067,.882},.011);
            Tube(Trim,Hip+FVector(.087*S,0.,0.),Knee+FVector(.068*S,.028,.056),.009);
            Tube(Tape,Hip+FVector(.084*S,.022,0.),Knee+FVector(.054*S,.045,.051),.006);
            Trim.Box({S*.124,-.199,.887},{.032,.011,.012});
        }
        Tube(Trim,{-.056,-.238,.855},{.046,-.238,.855},.009);
        Tube(Tape,{.046,-.238,.855},{.073,-.235,.886},.009);
        Fabric.Upload(Mesh,0,Paint,{.025f,.049f,.093f},3.f,.65f);
        Trim.Upload(Mesh,1,Paint,{.86f,.071f,.018f},0.f,.39f,.21f);
        Pads.Upload(Mesh,2,Paint,{.008f,.014f,.019f},2.f,.45f);
        Tape.Upload(Mesh,3,Paint,{.643f,.69f,.724f},0.f,.34f,.22f);
    }

    void Helmet(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint)
    {
        FSurface Shell, Visor, Edge, Comms;
        Round(Shell,{0,0,.011},{.137,.159,.151},24);
        Round(Shell,{0,-.082,-.054},{.121,.111,.076},18);
        Round(Visor,{0,-.075,.009},{.135,.124,.086},24);
        Round(Comms,{0,.009,-.089},{.124,.123,.058},16);
        for(int32 I=0;I<20;++I)
        {
            auto Line=[](double A){return FVector(.139*FMath::Cos(A),.161*FMath::Sin(A),.09-.019*FMath::Sin(A));};
            Tube(Edge,Line(I*UE_DOUBLE_PI*.1),Line((I+1)*UE_DOUBLE_PI*.1),.007);
        }
        for(double S : {-1.,1.})
        {
            Round(Comms,{.132*S,-.012,-.014},{.029,.066,.063},12);
            Round(Edge,{.154*S,-.014,-.009},{.013,.043,.042},12);
            Tube(Edge,{.123*S,-.141,-.047},{.015*S,-.191,-.067},.008);
        }
        Tube(Comms,{-.142,0.,-.029},{-.14,.087,.052},.008);
        Tube(Comms,{-.14,.087,.052},{-.135,.09,.193},.005);
        Shell.Upload(Mesh,0,Paint,{.59f,.66f,.74f},0.f,.23f,.38f);
        Visor.Upload(Mesh,1,Paint,{.014f,.032f,.046f},0.f,.11f,.66f);
        Edge.Upload(Mesh,2,Paint,{.978f,.103f,.027f},0.f,.26f,.32f);
        Comms.Upload(Mesh,3,Paint,{.009f,.015f,.026f},2.f,.39f);
    }

    // Limbs use the local X axis. Nominal length is one third of a metre.
    void Sleeve(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint,bool bForearm)
    {
        FSurface Fabric, Black, Trim;
        const double R=bForearm ? .056 : .069;
        Tube(Fabric,{0.,0.,0.},{.304,0.,0.},R);
        Round(Fabric,{.061,0,0},{.099,R*1.035,R*1.035});
        if (bForearm)
        {
            Tube(Trim,{.18,0,0},{.203,0,0},R*1.061);
            Tube(Black,{.229,0,0},{.293,0,0},R*1.07);
            Round(Black,{.336,0,0},{.088,.047,.052});
            Round(Black,{.322,0,.036},{.048,.031,.042});
        }
        else
        {
            Tube(Trim,{.046,0,0},{.081,0,0},R*1.076);
            Tube(Trim,{.093,0,0},{.104,0,0},R*1.056);
            Round(Black,{.306,0.,0.},{.074,.068,.071});
        }
        Fabric.Upload(Mesh,0,Paint,{.027f,.055f,.105f},3.f,.56f);
        Black.Upload(Mesh,1,Paint,{.015f,.016f,.021f},3.f,.54f);
        Trim.Upload(Mesh,2,Paint,{.964f,.086f,.02f},0.f,.34f,.17f);
    }

    void Gun(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint)
    {
        FSurface Alloy, Dark, BodyShell;
        Tube(BodyShell,{0,-.109,0},{0,.134,0},.061);
        Round(Dark,{0,.128,0},{.062,.052,.061});
        Tube(Alloy,{0,-.215,0},{0,-.071,0},.047);
        Tube(Dark,{0,-.222,0},{0,-.167,0},.055);
        Tube(Dark,{0,.049,-.035},{0,.094,-.19},.031);
        Tube(Alloy,{0,.083,-.19},{0,.105,-.233},.023);
        Tube(Alloy,{0,-.063,0},{.135,-.063,0},.018);
        Tube(Dark,{.135,-.063,0},{.135,-.063,-.113},.024);
        Alloy.Upload(Mesh,0,Paint,{.43f,.456f,.49f},0.f,.25f,.76f);
        Dark.Upload(Mesh,1,Paint,{.016f,.021f,.029f},3.f,.54f);
        BodyShell.Upload(Mesh,2,Paint,{.921f,.094f,.018f},0.f,.32f,.19f);
    }

    void Blanket(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint,double Half)
    {
        FSurface Cloth, Seam, Band;
        const FVector Z=FVector::ZeroVector;
        constexpr double A=-1.13, B=UE_DOUBLE_PI+1.13;
        Hoop(Cloth,Z,.381,.381,-Half,Half,A,B);
        for(double S : {-1.,1.})
        {
            Hoop(Cloth,Z,.381,.357,S*Half,S*(Half+.017),A,B);
            Hoop(Cloth,Z,.357,.073,S*(Half+.017),S*(Half+.021),A,B);
            Hoop(Seam,Z,.382,.382,S*(Half-.023),S*(Half-.004),A,B);
            Hoop(Seam,Z,.322,.316,S*(Half+.023),S*(Half+.025),A,B);
            Hoop(Band,Z,.221,.178,S*(Half+.025),S*(Half+.028),A,B);
        }
        for(int32 I=0; I<19; ++I)
        {
            const double R=A+(B-A)*I/18.;
            Tube(Seam,{.382*FMath::Cos(R),-Half,.382*FMath::Sin(R)},
                {.382*FMath::Cos(R),Half,.382*FMath::Sin(R)},.0039);
        }
        for (double S : {-1.,1.})
            Tube(Band,{.11*S,.016,.364},{.082*S,.016,.426},.017);
        Tube(Band,{-.082,.016,.426},{.082,.016,.426},.017);
        Cloth.Upload(Mesh,0,Paint,{.022f,.034f,.051f},3.f,.76f);
        Seam.Upload(Mesh,1,Paint,{.101f,.136f,.193f},2.f,.59f);
        Band.Upload(Mesh,2,Paint,{.927f,.112f,.033f},3.f,.49f);
    }

    void Spare(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint,double Half)
    {
        FSurface Rubber,Alloy,Mark;
        SpareTyre(Rubber,Alloy,Mark,FVector::ZeroVector,Half);
        Rubber.Upload(Mesh,0,Paint,{.015f,.016f,.019f},3.f,.63f);
        Alloy.Upload(Mesh,1,Paint,{.16f,.21f,.25f},0.f,.31f,.76f);
        Mark.Upload(Mesh,2,Paint,{.91f,.49f,.011f});
    }

    // Rig-local signal gantry. The red light clears only after the service
    // timer has elapsed, rather than anticipating the final wheel operation.
    void Lollipop(UProceduralMeshComponent* Mesh, UMaterialInterface* Paint, UMaterialInterface* Light)
    {
        FSurface Steel, Panel, Stop, Go;
        Tube(Steel,{0,2.37,0},{0,2.37,2.35},.044);
        Tube(Steel,{0,2.37,2.35},{0,0,2.35},.035);
        Tube(Steel,{0,2.37,1.3},{0,1.47,2.35},.022);
        Tube(Steel,{0,0,2.35},{0,0,1.754},.026);
        Panel.Box({0.,0.,1.809},{.049,.294,.148});
        Panel.Box({-.061,0.,1.957},{.118,.298,.021});
        for (double Side : {-1.,1.})
        {
            Round(Side<0. ? Stop : Go,{-.058,.139*Side,1.811},{.034,.106,.106},16);
            Panel.Box({0,2.37+Side*.08,.044},{.29,.042,.033});
        }
        Steel.Upload(Mesh,0,Paint,{.331f,.344f,.396f},0.f,.32f,.72f);
        Panel.Upload(Mesh,1,Paint,{.015f,.019f,.023f},2.f,.41f,.16f);
        Stop.Upload(Mesh,2,Light,{4.4f,.032f,.014f});
        Go.Upload(Mesh,3,Light,{.026f,3.42f,.547f});
    }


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
            for(double Side : {-1.,1.})
                for(double Axle : {-1.56,1.84})
                    Sheet(Axle,.805*Side,.011,.429,.286);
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

    // Two-link arm solver in the kneeling operator's coordinates. Clamping the
    // wrist target before solving the elbow keeps both limb lengths constant.
    void Reach(UProceduralMeshComponent* Upper,UProceduralMeshComponent* Lower,
               const FTransform& Pose,double Side,FVector Target)
    {
        const FVector Origin(.183*Side,-.107,.91);
        constexpr double L1=.319,L2=.354;
        const FVector D=Target-Origin;
        const FVector Axis=D.GetSafeNormal();
        const double Dist=FMath::Clamp(D.Size(),.19,L1+L2-.003);
        const double Along=(L1*L1-L2*L2+Dist*Dist)/(2.*Dist);
        const double Out=FMath::Sqrt(FMath::Max(0.,L1*L1-Along*Along));
        const FVector Bias(.74*Side,.37,-.27);
        const FVector Bend=(Bias-Axis*FVector::DotProduct(Bias,Axis)).GetSafeNormal();
        const FVector Elbow=Origin+Axis*Along+Bend*Out;
        auto Limb=[&](UProceduralMeshComponent* Mesh,FVector P,FVector Q,double Size)
        {
            const FVector Aim=Pose.TransformVectorNoScale(Q-P);
            Mesh->SetWorldLocationAndRotation(Pose.TransformPosition(P*100.),Aim.Rotation());
            Mesh->SetWorldScale3D({Size/.33,1.,1.});
        };
        Limb(Upper,Origin,Elbow,L1);
        Limb(Lower,Elbow,Origin+Axis*Dist,L2);
    }
}

void AShanghaiCar::BuildStage()
{
    using namespace ShanghaiStage;
    if (!IsValid(Raceway) || !StageParts.IsEmpty()) return;
    const auto Pit=Drive.track.at(shsim::Session::boxS);
    UMaterialInterface* Lamps=DisplayPaint ? DisplayPaint.Get() : Paint.Get();
    Workshop(Raceway,Paint,Lamps,Pit);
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
        Suit(NewPart(),Paint);
        Helmet(NewPart(),Paint);
        for(int32 Arm=0;Arm<2;++Arm)
        {
            Sleeve(NewPart(),Paint,false);
            Sleeve(NewPart(),Paint,true);
        }
        Gun(NewPart(),Paint);
        Blanket(NewPart(),Paint,I<2 ? .166 : .205);
        Spare(NewPart(),Paint,I<2 ? .153 : .192);
    }
    Lollipop(NewPart(),Paint,Lamps);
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
    const double Before=StageTime;
    StageTime+=FMath::Clamp(double(DeltaSeconds),0.,.12);
    const double Dt=StageTime-Before;
    const bool bBoard=BoardingSeconds>=0.f;
    const bool bWork=Drive.run.servicing() && !bGarage;
    if (bWork) ServiceAfterglow=2.46f;
    else if (bGarage || Drive.run.stops==0) ServiceAfterglow=0.f;
    else ServiceAfterglow=FMath::Max(0.f,ServiceAfterglow-float(Dt));

    const bool bDone=!bWork && ServiceAfterglow>0.f;
    const bool bOnStandby=Drive.run.requested && !bGarage;
    const bool bTeam=bWork || bOnStandby || bDone || bBoard;
    const auto AtBox=Drive.track.at(shsim::Session::boxS);
    const FTransform ServiceOrigin(FRotator(0.,FMath::RadiansToDegrees(AtBox.yaw),0.),
        ShanghaiMesh::At(AtBox,shsim::Session::boxOffset,0.)*100.);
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

    const double ServiceLength=double(shsim::Session::serviceTicks)/shsim::Session::hz;
    const double T=bWork ? (ServiceLength-Drive.run.serviceLeft)/ServiceLength : bDone ? 1. : 0.;
    if (!bTeam)
    {
        if (StageParts[0]->IsVisible())
            for (int32 K=0;K<SignalIndex;++K) SetPart(K,false);
    }
    else if (!bDone)
    {
        // During a service the crew meets the real four contact points, even
        // for a legal stop a little ahead, behind, or askew in the box.
        const double Approach=(bBoard ? 1. : SplineRamp(T,0.,.14));
        const FTransform Basis=bWork || bBoard ? Chassis : ServiceOrigin;
        const double Out=SplineRamp(T,.78,.979);
        for (int32 I=0;I<CrewCount;++I)
        {
            const int32 Base=I*Stride;
            const double S=(I%2==0) ? -1. : 1.;
            const double Axle=I<2 ? Drive.car.setup.frontArm : -Drive.car.setup.rearArm;
            const double TyreY=Drive.car.setup.track*.5;
            const double Half=I<2 ? .153 : .192;
            const FVector Hub(Axle,TyreY*S,.36);
            const FRotator Inward(0,S>0. ? 0. : 180.,0.);
            const FQuat LocalQ=Basis.GetRotation()*Inward.Quaternion();
            const double Lift=SplineRamp(BoardingSeconds,1.3+.32*I,2.04+.32*I);
            const double Pull=SplineRamp(BoardingSeconds,1.74+.32*I,3.09+.32*I);
            const double Back=SplineRamp(BoardingSeconds,2.41+.32*I,4.11+.32*I);
            const double Idle=FMath::Sin(StageTime*2.96+I*1.384);
            const double Socket=SplineRamp(T,.185,.355)-SplineRamp(T,.678,.783);
            const double Offset=bBoard ? (.71+.84*Pull+.48*Back) : 1.56-.84*Approach+.81*Out+.94*Socket;
            const double Away=bBoard ? .46*Back : 0.;
            const double StartX=Axle+(I<2 ? 1. : -1.)*Away;
            const FVector Foot(StartX,(TyreY+Offset)*S,.018);
            const FVector Root=Basis.TransformPosition(Foot*100.);
            const FTransform Pose(LocalQ,Root);
            auto* Operator=SetPart(Base,true);
            Operator->SetWorldTransform(Pose);
            auto* Head=SetPart(Base+1,true);
            const double Nod=FMath::Sin(2.*StageTime+1.2*I)*3.8;
            Head->SetWorldLocationAndRotation(Pose.TransformPosition({0.,-20.,110.+Idle*.77}),
                LocalQ*FRotator(0.,Nod*1.8,10.+Nod+8.*Approach-12.*Out).Quaternion());

            const double LooseOut=SplineRamp(T,.227,.394);
            const double LooseRoll=SplineRamp(T,.369,.578);
            const double SpareRoll=SplineRamp(T,.386,.599);
            const double Fit=SplineRamp(T,.58,.73);
            const double SocketY=Half+.209+.245*Socket+.84*(1.-Approach)+.81*Out+.94*Socket;
            FVector GripTarget(0.,SocketY-Offset,.342+.219*Socket+.073*Out);
            const double Vibration=.004*FMath::Sin(StageTime*99.)*(1.-Socket)*Approach;
            if (bBoard)
                GripTarget=FVector(0.,.052+.584*Pull+.426*Pull*Pull+.31*Back-Offset,
                    .342+.136*Lift-.093*Pull+.426*(1.-.49*Pull));
            for(int32 Arm=0; Arm<2; ++Arm)
            {
                const double Sign=Arm==0 ? -1. : 1.;
                const FVector Grip=bBoard ? FVector(Sign*.107,.002,-.006) :
                    (Arm==0 ? FVector(-.052,.066,-.039) : FVector(.134,-.059,-.018));
                Reach(SetPart(Base+2+Arm*2,true),SetPart(Base+3+Arm*2,true),
                      Pose,Sign,GripTarget+Grip+FVector(0.,0.,Vibration));
            }
            if (auto* AirGun=SetPart(Base+6,!bBoard); !bBoard)
            {
                AirGun->SetWorldLocationAndRotation(Pose.TransformPosition(
                    (GripTarget+FVector(0.,0.,Vibration))*100.),LocalQ);
            }
            if (auto* Cover=SetPart(Base+7,bBoard); bBoard)
            {
                const FVector Shift(.03*Pull,.026+.584*Pull+.426*Pull*Pull,.136*Lift-.093*Pull);
                const FVector O=Hub+FVector(StartX-Axle,S*(Shift.Y-.026+.31*Back),Shift.Z);
                Cover->SetWorldLocationAndRotation(Basis.TransformPosition(O*100.),
                    LocalQ*FRotator(12.*Pull,8.*Pull,11.*Lift).Quaternion());
                Cover->SetWorldScale3D({1.-.56*Pull,1.+.24*Pull,1.-.49*Pull});
            }

            if (auto* Next=SetPart(Base+8,!bBoard); !bBoard)
            {
                FLinearColor Compounds[3]={{.87f,.018f,.014f},{.957f,.488f,.013f},{.88f,.90f,.93f}};
                const double Lane=I<2 ? -1. : 1.;
                // The removed assembly rolls away while the selected spare
                // travels along the opposite arc. The streams never teleport.
                const FVector Old=Hub+FVector(.866*Lane*LooseRoll,S*(.454*LooseOut+.56*LooseRoll),0.);
                const FVector Fresh=Hub+FVector(-.87*Lane*(1.-SpareRoll),S*(.484*(1.-Fit)+.643*(1.-SpareRoll)),0.);
                if (bWork)
                {
                    Wheels[I]->SetRelativeLocation(Old*100.);
                    if (LooseRoll>0.)
                        Wheels[I]->SetRelativeRotation(FRotator(-136.*Lane*LooseRoll,0.,0.));
                }
                Next->SetWorldLocationAndRotation(Basis.TransformPosition(Fresh*100.),
                    Basis.GetRotation()*FRotator(137.*Lane*(1.-SpareRoll),0.,0.).Quaternion());
                if (auto* Ring=Cast<UMaterialInstanceDynamic>(Next->GetMaterial(2)))
                    Ring->SetVectorParameterValue(TEXT("Color"),Compounds[FMath::Clamp(Drive.run.selected,0,2)]);
            }
        }
    }
    if (bDone)
    {
        // Keep the mechanics and discarded wheels grounded after release.
        for(int32 I=0;I<CrewCount;++I) SetPart(I*Stride+8,false);
    }
    if (auto* Signal=SetPart(SignalIndex,bTeam && !bBoard); bTeam && !bBoard)
    {
        if (!bDone)
        {
            const FTransform Anchor=bWork ? Chassis : ServiceOrigin;
            Signal->SetWorldLocationAndRotation(Anchor.TransformPosition({366.,0.,0.}),Anchor.GetRotation());
        }
        Signal->SetMeshSectionVisible(2,!bDone);
        Signal->SetMeshSectionVisible(3,bDone);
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
