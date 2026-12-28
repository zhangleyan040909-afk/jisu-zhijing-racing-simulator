#include "Sim/Ingress.h"
#include "Sim/CockpitFit.h"
// Included after ShanghaiMesh::FSurface in ShanghaiGeometry.cpp.
// Cockpit dimensions in millimetres. The driver faces +X; the front of the
// display is the -X face. All parts share the same tilted steering spindle.
namespace ShanghaiCockpit
{
    using ShanghaiMesh::FSurface;
    constexpr int32 LampCount = 15;
    enum EPart : int32
    {
        Fascia, Edge, Rubber, Seam, Silver, Glass, PaintRed, PaintAmber, PaintAqua,
        Weave, Marking, Lcd, PitLamp, LimitLamp, FirstLamp, FirstDigit = FirstLamp + LampCount
    };

    constexpr int32 NeutralGlyph=FirstDigit+40;
    constexpr int32 ReverseGlyph=NeutralGlyph+1,FirstBand=ReverseGlyph+1;
    constexpr int32 ChargeCount=5,FirstCharge=FirstBand+5;
    constexpr int32 WingLamp=FirstCharge+ChargeCount,TeamStamp=WingLamp+1;

    static FVector Spindle()
    {
        return FVector(100.*shsim::cockpit::spindleX,0.,100.*shsim::cockpit::spindleZ);
    }

    static FVector MM(double X, double Y, double Z)
    {
        return FVector(X,Y,Z)*.001;
    }

    // A stroke on the driver-facing surface, with constant thickness.
    static void Stroke(FSurface& Layer, double X, double Y, double Z,
                       double EndY, double EndZ, double Width)
    {
        const FVector A=MM(X,Y,Z), B=MM(X,EndY,EndZ);
        const FVector Half=FVector(0,Z-EndZ,EndY-Y).GetSafeNormal()*(.0005*Width);
        Layer.Quad(A-Half,A+Half,B+Half,B-Half,{-1,0,0});
    }

    // Machined circular buttons, bezel rings and quick-release spindle.
    static void Drum(FSurface& Layer, double X, double Y, double Z, double Radius,
                     double Depth, int32 Sides=20)
    {
        const FVector Base=MM(X,Y,Z), Back=MM(Depth,0,0);
        auto Radial=[Radius,Sides](double I)
        {
            const double Angle=I*(2.*UE_DOUBLE_PI/Sides);
            return MM(0,Radius*FMath::Sin(Angle),Radius*FMath::Cos(Angle));
        };
        for(int32 I=0; I<Sides; ++I)
        {
            const FVector A=Radial(I), B=Radial(I+1);
            Layer.Quad(Base+A,Base+B,Base+B+Back,Base+A+Back,A+B);
            if(I%2==0)
            {
                const FVector C=Radial(I+2);
                Layer.Quad(Base,Base+A,Base+B,Base+C,{-1,0,0});
                Layer.Quad(Base+Back,Base+A+Back,Base+B+Back,Base+C+Back,{1,0,0});
            }
        }
    }

    // Bevelled faceplate formed from a star-shaped perimeter on the Y/Z plane.
    static void Plate(FSurface& Skin, FSurface& Bevel)
    {
        static constexpr double Outline[][2]={
            {0,71},{56,71},{72,67},{96,62},{125,65},{135,50},{109,37},
            {88,28},{82,10},{87,-20},{104,-39},{127,-50},{118,-63},
            {93,-67},{62,-65},{39,-74},{0,-76}
        };
        for(double Side : {-1.,1.})
        {
            auto Point=[Side](int32 I,double X,double Scale)
            {
                return MM(X,Side*Outline[I][0]*Scale,Outline[I][1]*Scale);
            };
            for(int32 I=0; I+1<static_cast<int32>(UE_ARRAY_COUNT(Outline)); ++I)
            {
                const FVector A=Point(I,-14,.967), B=Point(I+1,-14,.967);
                const FVector C=Point(I,-10,1), D=Point(I+1,-10,1);
                const FVector E=Point(I,14,.975), F=Point(I+1,14,.975);
                const FVector Out(0,Side*(C.Z-D.Z),Side*(D.Y-C.Y));
                Skin.Quad(MM(-14,0,0),A,(A+B)*.5,B,{-1,0,0});
                Bevel.Quad(A,B,D,C,Out-FVector(.02,0,0));
                Skin.Quad(C,D,F,E,Out);
                Skin.Quad(MM(14,0,0),E,(E+F)*.5,F,{1,0,0});
            }
        }
    }

    // Swept, scalloped handles with a thumb rest and narrow contrast bands.
    static void Grip(FSurface& Skin, FSurface& Stitch, FSurface& Trim, double Side)
    {
        struct FRib { double X, Y, Z, R; };
        static constexpr FRib Ribs[]={
            {0,112,51,11},{0,121,55,14},{-1,130,55,15},{-2,136,51,16},
            {-3,140,44,16.8},{-4,141,37,17.2},{-6,141,32,17.4},
            {-6,141,30,17.4},{-6,141,24,16.8},{-5,140,12,15.3},
            {-4,140,2,15.7},{-4,140,-11,16.5},{-3,140,-23,17.1},
            {-3,139,-35,17.4},{-3,138,-39,17.1},{-2,137,-41,17},
            {-2,134,-48,16.8},{-1,127,-54,15},{0,119,-56,13},{0,109,-53,10}
        };
        constexpr int32 Count=static_cast<int32>(UE_ARRAY_COUNT(Ribs));
        auto Center=[Side](int32 I){return MM(Ribs[I].X,Side*Ribs[I].Y,Ribs[I].Z);};
        auto Section=[&](int32 I,int32 J)
        {
            const FVector T=Center(I==Count-1 ? I : I+1)-Center(I==0 ? I : I-1);
            const FVector Across=FVector(0,-T.Z,T.Y).GetSafeNormal();
            const double Angle=J*UE_DOUBLE_PI/10.;
            return Center(I)+(FVector(1.11,0,0)*FMath::Cos(Angle)
                          + Across*FMath::Sin(Angle))*(Ribs[I].R*.001);
        };
        for(int32 I=0; I<Count-1; ++I)
            for(int32 J=0; J<20; ++J)
            {
                const FVector A=Section(I,J), B=Section(I,J+1);
                FSurface& Layer=(I==6 || I==14) ? Trim : (J==12 && I%3 ? Stitch : Skin);
                Layer.Quad(A,B,Section(I+1,J+1),Section(I+1,J),A+B-Center(I)*2.);
            }
    }

    static void Dial(FSurface& Rim, FSurface& Cap, FSurface& Detail, FSurface& Index,
                     double Y, double Z, double R, double Position)
    {
        Drum(Rim,-17,Y,Z,R,4,32);
        Drum(Cap,-27,Y,Z,R*.79,11,32);
        for(int32 J=-5; J<=5; ++J)
        {
            const double V=J*UE_DOUBLE_PI/6.;
            const double C=FMath::Cos(V), S=FMath::Sin(V);
            Stroke(Detail,-14.5,Y+S*(R+1),Z+C*(R+1),Y+S*(R+3.6),Z+C*(R+3.6),1.15);
        }
        for(int32 J=0; J<16; ++J)
        {
            const double V=J*UE_DOUBLE_PI/8.;
            const double C=FMath::Cos(V), S=FMath::Sin(V);
            Stroke(Detail,-27.35,Y+S*R*.62,Z+C*R*.62,Y+S*R*.755,Z+C*R*.755,.84);
        }
        // Machined flutes down the selector skirt. Keep them in the existing
        // rim batch so all five selectors still submit as shared geometry.
        for(int32 Tooth=0;Tooth<24;++Tooth)
        {
            const double T=Tooth*UE_DOUBLE_PI/12.;
            auto Land=[&](double X,double A,double Scale) {
                return MM(X,Y+FMath::Sin(A)*R*Scale,Z+FMath::Cos(A)*R*Scale);
            };
            const FVector Front=Land(-26.9,T,.835),Back=Land(-18.,T,.835);
            for(double Sign:{-1.,1.})
                Rim.Quad(Front,Back,Land(-18.,T+Sign*.092,.78),Land(-26.9,T+Sign*.092,.78),
                    Front-MM(-26.9,Y,Z));
        }
        Stroke(Index,-27.7,Y,Z,Y+FMath::Sin(Position)*R*.71,Z+FMath::Cos(Position)*R*.71,2.6);
    }

    // A rotating thumb barrel between two anodised journals. Its axis is
    // transverse to the display spindle. Faces alternate between rib and gap.
    static void Barrel(FSurface& Body,FSurface& Lugs,FSurface& Knurl,FSurface& Tick,double Y)
    {
        Body.Box(MM(-16,Y,-39),MM(2.,10.,5.1));
        for(double Sign:{-1.,1.})
            Lugs.Box(MM(-19,Y+Sign*8.7,-39),MM(3.1,1.1,4.7));
        auto Groove=[Y](int32 Step,double Along) {
            const double T=Step*UE_DOUBLE_PI/20.;
            const double R=(Step%2)==0?4.5:3.85;
            return MM(-19.-R*FMath::Cos(T),Y+Along,-39.+R*FMath::Sin(T));
        };
        for(int32 K=0;K<40;++K)
        {
            FSurface& Surface=(K==0||K==39)?Tick:(K%2?Knurl:Body);
            const FVector A=Groove(K,-7.65),B=Groove(K,7.65);
            Surface.Quad(A,B,Groove(K+1,7.65),Groove(K+1,-7.65),A+B-MM(-38.,2.*Y,-78.));
        }
    }

    static void Number(FSurface& Layer, int32 Value, double Y, double Height)
    {
        static constexpr int32 Segments[]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
        const double Z=20, H=Height*.5, W=Height*.278, Thickness=Height*.105;
        const int32 Mask=Segments[Value];
        auto Line=[&](int32 Bit,double A,double B,double C,double D)
        {
            if((Mask&(1<<Bit))!=0)
                Stroke(Layer,-20,Y+A*W,Z+B*H,Y+C*W,Z+D*H,Thickness);
        };
        Line(0,-.90,1,.90,1);
        Line(1,1,.94,1,.06);
        Line(2,1,-.06,1,-.94);
        Line(3,-.90,-1,.90,-1);
        Line(4,-1,-.06,-1,-.94);
        Line(5,-1,.94,-1,.06);
        Line(6,-.90,0,.90,0);
    }

    // Three-by-five label glyphs, readable without any font or texture asset.
    static void Caption(FSurface& Layer, double X, double Y, double Z, double Cell,
                        std::initializer_list<int32> Glyphs)
    {
        for(int32 Bits : Glyphs)
        {
            for(int32 J=0; J<5; ++J)for(int32 K=0; K<3; ++K)
                if(Bits & (1<<(14-J*3-K)))
                    Stroke(Layer,X,Y+K*Cell,Z-J*Cell,Y+(K+1)*Cell,Z-J*Cell,Cell);
            Y+=Cell*4.;
        }
    }
}

void AShanghaiCar::BuildCockpit()
{
    using namespace ShanghaiCockpit;
    SteeringWheel->SetRelativeLocation(Spindle());
    SteeringWheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    FSurface Parts[FirstDigit];
    Plate(Parts[Fascia],Parts[Edge]);
    Drum(Parts[Rubber],12,0,0,36,16,32);
    Drum(Parts[Silver],25,0,0,29,12,32);
    Drum(Parts[PaintAmber],35,0,0,25,9,32);
    Drum(Parts[Edge],43,0,0,17,260,28);

    for(double Side : {-1.,1.})
    {
        Grip(Parts[Rubber],Parts[Seam],Parts[PaintAqua],Side);
        for(double Level : {-25.,23.})
        {
            // Recessed hinge, anodised shifter blade and carbon finger pad.
            Parts[Edge].Box(MM(24,Side*50,Level),MM(10,18,7));
            Parts[Silver].Box(MM(36,Side*85,Level),MM(2.3,38,10),Side*.09);
            Parts[Rubber].Box(MM(33,Side*108,Level),MM(2.5,17,8),Side*.09);
        }
        Stroke(Parts[Marking],-16,Side*107,51,Side*116,51,1.8);
        if(Side>0)Stroke(Parts[Marking],-16,111.5,46.5,111.5,55.5,1.8);

        for(int32 I=0; I<4; ++I)
        {
            const double Y=Side*(I==0 ? 94. : 72.);
            const double Z=I==0 ? 48. : 49.-(I-1)*19.;
            Drum(Parts[Silver],-16,Y,Z,8,3);
            Drum(Parts[Rubber],-18,Y,Z,7,3);
            const auto Colour=I==0 ? PaintAmber : (I==2 ? Marking :
                ((I==1)==(Side<0.) ? PaintRed : PaintAqua));
            Drum(Parts[Colour],-22,Y,Z,5.65,5);
        }
        // Guarded pictograms and thumb adjusters flank the LCD. The white
        // button uses a dark centre so the symbols survive direct sunlight.
        Barrel(Parts[Rubber],Parts[Silver],Parts[Edge],Parts[PaintAmber],Side*79.);
        Stroke(Parts[Glass],-22.3,Side*72.-2.7,30.,Side*72.+2.7,30.,1.22);
        if(Side>0.)Stroke(Parts[Glass],-22.3,72.,27.3,72.,32.7,1.22);
        for(double Z : {-20.,48.})
        {
            Drum(Parts[Silver],-19.4,Side*59.,Z,1.58,2.2,12);
            Drum(Parts[Glass],-19.65,Side*59.,Z,.87,.34,6);
        }
        for(double Y : {61.,73.})
        {
            Drum(Parts[Silver],-15.2,Y*Side,62,2.1,2,10);
            Drum(Parts[Glass],-15.6,Y*Side,62,1,1,6);
        }
        Dial(Parts[PaintAmber],Parts[Rubber],Parts[Silver],Parts[Marking],Side*73,-20,10.7,Side*.84);
        Dial(Parts[Side<0 ? PaintRed : PaintAqua],Parts[Rubber],Parts[Silver],Parts[Marking],
             Side*42,-45,13.2,-Side*.53);
        // A low-contrast diagonal twill over the exposed composite shell.
        for(int32 Row=0; Row<38; ++Row)
        {
            const double Z=54.-Row*3.;
            const double Width=Z>=-24. ? 78. : (Z>=-42. ? 84. : 98.);
            for(int32 Col=0; Col*3.+2.<=Width; ++Col)
            {
                const double Y=Col*3.+1.5;
                if((Z>=-24. && Y<64.) || (Z<=-42. && Z>=-54. && Y>=70.))continue;
                const double Twist=((Col+Row)%4<2 ? .95 : -.95)*Side;
                Stroke(Parts[Weave],-14.15,Side*Y-.95,Z-Twist,Side*Y+.95,Z+Twist,1.2);
            }
        }
    }
    Dial(Parts[Silver],Parts[PaintRed],Parts[Rubber],Parts[Marking],0,-49,16.5,.15);

    // A stepped instrument recess, one tall gear digit and a three-digit speed.
    Parts[Edge].Box(MM(-15,0,14),MM(1.6,61,36));
    Parts[Silver].Box(MM(-16.8,0,14),MM(.47,59,34.8));
    Parts[Glass].Box(MM(-18.1,0,14),MM(1,57.8,33.4));
    Stroke(Parts[PaintAqua],-19.7,-23,-16,-23,43,1.3);
    Stroke(Parts[Edge],-19.7,-18,-1,53,-1,1.1);
    // GEAR, KM/H.
    Caption(Parts[Lcd],-20,-52.55,-6,1.65,{0x796f,0x79e7,0x2bed,0x6bad});
    Caption(Parts[Lcd],-20,3,-6,1.8,{0x5bad,0x5fed,0x12a4,0x5bed});
    // Thin ERS strip above the speed readout. No standalone percentage next
    // to the tyre status lamps. Five independently addressable lamps.
    Caption(Parts[Lcd],-20,-19.,44.5,1.28,{0x79e7,0x6bad,0x79cf});
    for(int32 I=0;I<ChargeCount;++I)
        Stroke(Parts[Edge],-19.68,-3.+11.35*I,42.,7.+11.35*I,42.,4.25);
    // PIT and LIM status windows.
    Caption(Parts[PitLamp],-15,-91,-46,1.6,{0x6ba4,0x7497,0x7492});
    Caption(Parts[LimitLamp],-15,73,-46,1.6,{0x4927,0x7497,0x5fed});
    for(int32 I=0; I<LampCount; ++I)
    {
        const double Y=(I-7)*7.75;
        Drum(Parts[Rubber],-15.8,Y,57,3.65,2.5,16);
        Drum(Parts[Seam],-16.2,Y,57,2.97,.8,16);
        Drum(Parts[FirstLamp+I],-16.65,Y,57,2.95,.65,16);
    }

    const FLinearColor Colours[]={
        {.018f,.024f,.034f},{.083f,.101f,.124f},{.006f,.008f,.011f},
        {.075f,.091f,.11f},{.35f,.403f,.45f},{.001f,.004f,.009f},
        {.94f,.022f,.007f},{1.f,.5f,.008f},{.014f,.83f,.74f},{.032f,.041f,.053f},
        {.84f,.91f,.97f},
        {.37f,.87f,1.4f},{1.8f,.37f,.025f},{.12f,1.72f,1.9f}
    };
    static_assert(UE_ARRAY_COUNT(Colours)==FirstLamp);
    auto* Light=DisplayPaint ? DisplayPaint.Get() : Paint.Get();
    // Real highlights on the brightwork and cover glass, softer response
    // on the handles. Emissive sections remain entirely separate.
    for(int32 I=0; I<FirstLamp; ++I)
    {
        const float Layer=I==Fascia || I==Weave ? 2.f : I==Rubber ? 3.f : 0.f;
        const float Rough=I==Glass ? .17f : I==Rubber ? .79f : I==Fascia ? .38f :
            I==Silver ? .25f : I==Edge ? .37f : I>=Lcd ? .56f : .46f;
        const float Metal=I==Silver ? .83f : I==Edge ? .50f : I==Glass ? .15f : 0.f;
        Parts[I].Upload(SteeringWheel,I,I>=Lcd ? Light : Paint.Get(),Colours[I],Layer,Rough,Metal);
    }
    for(int32 I=0; I<LampCount; ++I)
    {
        const FLinearColor V=I<5 ? FLinearColor(.025f,2.8f,.17f) :
            (I<10 ? FLinearColor(3.f,.025f,.005f) : FLinearColor(.065f,.68f,3.f));
        Parts[FirstLamp+I].Upload(SteeringWheel,FirstLamp+I,Light,V);
    }
    // Build once. UpdateCockpit only toggles changed sections, never allocates
    // procedural vertices or materials as the player accelerates.
    for(int32 Column=0; Column<4; ++Column)for(int32 Value=0; Value<10; ++Value)
    {
        FSurface Numeral;
        Number(Numeral,Value,Column==0 ? -40. : -6.+(Column-1)*22.,Column==0 ? 32. : 26.);
        Numeral.Upload(SteeringWheel,FirstDigit+Column*10+Value,Light,
                       Column==0 ? FLinearColor(.05f,1.85f,1.55f) : FLinearColor(1.68f,1.8f,1.92f));
    }
    FSurface Neutral;
    Stroke(Neutral,-20,-49,4,-49,36,3.3); Stroke(Neutral,-20,-49,36,-31,4,3.3);
    Stroke(Neutral,-20,-31,4,-31,36,3.3);
    Neutral.Upload(SteeringWheel,NeutralGlyph,Light,{.06f,1.8f,1.32f});
    FSurface Reverse;
    Stroke(Reverse,-20,-49,4,-49,36,3.3); Stroke(Reverse,-20,-49,36,-32,36,3.3);
    Stroke(Reverse,-20,-32,36,-32,21,3.3); Stroke(Reverse,-20,-32,21,-49,21,3.3);
    Stroke(Reverse,-20,-43,21,-30,4,3.3);
    Reverse.Upload(SteeringWheel,ReverseGlyph,Light,{1.85f,.62f,.07f});
    const FLinearColor Bands[]={{3.f,.04f,.005f},{2.7f,1.5f,.023f},{1.8f,1.8f,1.8f},{.05f,2.f,.36f},{.06f,.61f,3.f}};
    for(int32 C=0;C<5;++C){
        FSurface Band;
        Stroke(Band,-20.2,-18.+C*14.,-13.,-7.+C*14.,-13.,4.);
        Band.Upload(SteeringWheel,FirstBand+C,Light,Bands[C]);
    }
    for(int32 I=0;I<ChargeCount;++I)
    {
        FSurface Bar;
        Stroke(Bar,-20.1,-3.+11.35*I,42.,7.+11.35*I,42.,4.25);
        Bar.Upload(SteeringWheel,FirstCharge+I,Light,{.43f,1.77f,.055f});
    }
    FSurface Wing;
    Caption(Wing,-20,-49.,44.5,1.28,{0x6b6e,0x6bad,0x79cf});
    Wing.Upload(SteeringWheel,WingLamp,Light,{.05f,2.35f,.43f});
    UpdateCockpit();
}

void AShanghaiCar::UpdateCockpit()
{
    using namespace ShanghaiCockpit;
    const auto& Sim=Drive.car;
    // Positive UE roll moves the top of the rim towards +Y: clockwise for
    // the driver. Use the selected virtual lock for a physical wheel.
    const double RollDegrees=Drive.input.steeringSource==shsim::SteeringSource::Rim
        ? .5*FMath::Clamp(WheelLock,180.f,900.f)*Sim.steering/shsim::Vehicle::rackLock
        : FMath::Clamp(FMath::RadiansToDegrees(Sim.steering)*5.2,-145.,145.);
    // Hold the rim displaced until the splined hub is seated. Both gloves
    // are children of the rim, so grip and sleeve IK remain registered.
    const auto Join=Screen==EDriveScreen::Power && Hands && !bClay
        ? shsim::ingress::column(Intro) : shsim::ingress::Coupling{};
    SteeringWheel->SetRelativeLocationAndRotation(Spindle()+FVector(Join.x,Join.y,Join.z),
        FRotator(-15.+Join.pitch,0.,RollDegrees+Join.roll));
    if(!bGarage && Hands && !bClay) PoseForearms();
    auto Show=[this](int32 Section,bool bVisible)
    {
        if(SteeringWheel->IsMeshSectionVisible(Section)!=bVisible)
            SteeringWheel->SetMeshSectionVisible(Section,bVisible);
    };
    const bool Test=bOpeningStage && !bGarage;
    const bool On=!bGarage && (!Test || Intro>31.8f);
    Show(Lcd,On);
    Show(PitLamp,On && (Drive.run.requested || (Test && Intro>31.9f && Intro<34.f)));
    Show(LimitLamp,On && Drive.limiter);
    Show(WingLamp,On && Sim.drsOpen);
    for(int32 I=0;I<ChargeCount;++I)Show(FirstCharge+I,On && Sim.ersCharge*ChargeCount>I);
    for(int32 I=0; I<LampCount; ++I)Show(FirstLamp+I,!bGarage && (Test ? Intro>=31.5f+I*.13f && Intro<34.1f+I*.045f : Sim.rpm>=6100.+405.*I));
    const int32 Kph=FMath::Clamp(FMath::RoundToInt(FMath::Abs(Sim.speed)*3.6),0,999);
    const bool Neutral=Test || Drive.prologue.waiting() || Drive.run.servicing();
    Show(NeutralGlyph,Neutral && On);
    Show(ReverseGlyph,!Neutral && On && Sim.gear<0);
    for(int32 I=0;I<5;++I)Show(FirstBand+I,On && Drive.run.requested && I==Drive.run.selected);
    const int32 Digits[]={Neutral?-1:Sim.gear,Kph/100,Kph/10%10,Kph%10};
    for(int32 Column=0; Column<4; ++Column)for(int32 Value=0; Value<10; ++Value)
        Show(FirstDigit+Column*10+Value,On && Digits[Column]==Value);
}
