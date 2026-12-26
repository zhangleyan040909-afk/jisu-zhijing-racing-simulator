// Included after ShanghaiMesh::FSurface in ShanghaiGeometry.cpp.
#include "Sim/BodyProfiles.h"
#include <initializer_list>
#include <vector>

namespace ShanghaiCoachwork
{
    using ShanghaiMesh::FSurface;
    using shsim::coachwork::BodyProfile;

    // A superellipse section. Taper narrows the bottom of an undercut duct.
    struct FRing
    {
        double X,Y,Z,Width,Height;
        double Round=.72, Taper=0;
        FVector Point(int32 Index) const
        {
            const double A = UE_DOUBLE_PI*Index/20.;
            const auto Shape = [this](double Value)
            {
                return std::copysign(std::pow(std::abs(Value),Round),Value);
            };
            const double V=Shape(FMath::Cos(A));
            return {X,Y+Shape(FMath::Sin(A))*Width*(1+Taper*V),Z+Height*V};
        }
    };

    // Reuse the normals on both sides of a paint boundary. Hard edges are
    // retained at caps, duct lips and separate panels.
    void Loft(FSurface& Base, std::initializer_list<FRing> Sections,
              FSurface* Stripe=nullptr, int32 Band=0, bool bOpenFront=false)
    {
        using FLoop = std::array<FVector,40>;
        const int32 Last = static_cast<int32>(Sections.size())-1;
        std::vector<FLoop> Points(Sections.size()), Smooth(Sections.size());
        const FRing* Rings=Sections.begin();
        for (int32 K=0; K<=Last; ++K)
            for (int32 I=0; I<40; ++I)
                Points[K][I]=Rings[K].Point(I);
        for (int32 K=0; K<=Last; ++K)
        {
            for (int32 I=0; I<40; ++I)
            {
                const FVector Along=Points[K<Last ? K+1 : K][I]-Points[K>0 ? K-1 : K][I];
                const FVector Around=Points[K][(I+1)%40]-Points[K][(I+39)%40];
                Smooth[K][I]=FVector::CrossProduct(Along,Around).GetSafeNormal(1.e-18);
            }
        }
        for (int32 I=0; I<40; ++I)
        {
            const int32 Arc=I<20 ? I : 39-I;
            const int32 J=(I+1)%40;
            FSurface& Skin=Stripe && Arc>=Band && Arc<Band+2 ? *Stripe : Base;
            for (int32 K=0; K<Last; ++K)
            {
                const FVector A=Points[K][I], B=Points[K][J], C=Points[K+1][J], D=Points[K+1][I];
                // Increasing X and increasing angle give this exact clockwise winding.
                Skin.Quad(A,B,C,D,FVector::CrossProduct(D-A,B-A));
                const int32 N=Skin.Normals.Num()-4;
                Skin.Normals[N]=Smooth[K][I];
                Skin.Normals[N+1]=Smooth[K][J];
                Skin.Normals[N+2]=Smooth[K+1][J];
                Skin.Normals[N+3]=Smooth[K+1][I];
            }
            if (I%2==0)
            {
                for (int32 K : {0,Last})
                {
                    if (K==Last && bOpenFront) continue;
                    const FRing& R=Rings[K];
                    Base.Quad({R.X,R.Y,R.Z},Points[K][I],Points[K][J],Points[K][(I+2)%40],{K==0 ? -1. : 1.,0,0});
                }
            }
        }
    }

    // An actual recessed opening. The lip, tunnel and inner blank are separate.
    void Duct(FSurface& Lip, FSurface& Tunnel, FSurface& Blank, const FRing& Mouth, double Depth)
    {
        FRing Inner=Mouth;
        Inner.Width*=.90; Inner.Height*=.83; Inner.X+=.006;
        FRing Back=Inner;
        Back.Width*=.86; Back.Height*=.78; Back.X-=Depth;
        const FVector Center(Back.X,Back.Y,Back.Z);
        for (int32 I=0; I<40; ++I)
        {
            Lip.Quad(Mouth.Point(I),Mouth.Point(I+1),Inner.Point(I+1),Inner.Point(I),{1,0,0});
            Tunnel.Quad(Inner.Point(I),Inner.Point(I+1),Back.Point(I+1),Back.Point(I),Center-Back.Point(I));
            if (I%2==0) Blank.Quad(Center,Back.Point(I),Back.Point(I+1),Back.Point(I+2),{1,0,0});
        }
    }

    void Tube(FSurface& Skin, FVector A, FVector B, double Radius)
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
    }

    void BuildWheel(UProceduralMeshComponent* Wheel, UMaterialInterface* Paint, bool bFront,
                    const BodyProfile& Shape, int32 Variant)
    {
        const double W=bFront ? .153 : .192;
        FSurface Tyre, Rim, Hub, Marking;
        auto Radial=[](double Angle) { return FVector(FMath::Cos(Angle),0,FMath::Sin(Angle)); };
        for (int32 J=0; J<72; ++J)
        {
            const FVector A=Radial(J*UE_DOUBLE_PI/36.), B=Radial((J+1)*UE_DOUBLE_PI/36.);
            const FVector Edge(0,W-.034,0);
            Tyre.Quad(A*.36-Edge,A*.36+Edge,B*.36+Edge,B*.36-Edge,A+B);
            const int32 First=Tyre.Normals.Num()-4;
            for (int32 K=0; K<4; ++K)
            {
                FVector Normal=Tyre.Positions[First+K];
                Normal.Y=0;
                Tyre.Normals[First+K]=Normal.GetSafeNormal();
            }
            for (double S : {-1.,1.})
            {
                const FVector Axis(0,S,0);
                auto Ring=[&](FSurface& Layer, double R0, double Z0, double R1, double Z1, FVector Out)
                {
                    Layer.Quad(A*R0+Axis*Z0,B*R0+Axis*Z0,B*R1+Axis*Z1,A*R1+Axis*Z1,Out);
                };
                Ring(Tyre,.36,W-.034,.357,W-.018,A+B);
                Ring(Tyre,.357,W-.018,.349,W-.006,Axis);
                Ring(Tyre,.349,W-.006,.335,W,Axis);
                Ring(Tyre,.335,W,.236,W,Axis);
                Ring(Marking,.316,W+.0015,.308,W+.0015,Axis);
                if (J%24<9) Ring(Marking,.295,W+.0015,.274,W+.0015,Axis);
                Ring(Rim,.244,W+.002,.227,W+.002,Axis);
                Ring(Hub,.227,W+.002,.215,W-.049,-A-B);
                Ring(Hub,.215,W-.049,.011,W-.049,Axis);
                Ring(Rim,.176,W-.045,.158,W-.045,Axis);
                Ring(Rim,.083,W-.012,.052,W-.002,Axis);
                Ring(Hub,.052,W-.002,.026,W+.004,Axis);
                Ring(Marking,.027,W+.004,.006,W+.004,Axis);
            }
        }
        // The spoke roots attach to an inset barrel. Silver has swept turbine
        // vanes while Scarlet divides each spoke into a pair toward the rim.
        for (double S : {-1.,1.})
        {
            const FVector Axis(0,S,0);
            for (int32 I=0; I<Shape.spokes; ++I)
            {
                const double T=2*UE_DOUBLE_PI*I/Shape.spokes;
                const int32 Count=Shape.split ? 2 : 1;
                for (int32 J=0; J<Count; ++J)
                {
                    const double Turn=Variant==1 ? .26 : (Shape.split ? (J==0 ? -.17 : .17) : 0.);
                    const double Width=Variant==1 ? .097 : .042;
                    const FVector A=Radial(T-.122)*.061+Axis*(W-.011);
                    const FVector B=Radial(T+.122)*.061+Axis*(W-.011);
                    const FVector C=Radial(T+Turn+Width)*.222+Axis*(W-.016);
                    const FVector D=Radial(T+Turn-Width)*.222+Axis*(W-.016);
                    Rim.Quad(A,B,C,D,Axis);
                    Hub.Quad(A,D,D-Axis*.012,A-Axis*.012,-Radial(T+UE_DOUBLE_PI*.5));
                    Hub.Quad(B,C,C-Axis*.012,B-Axis*.012, Radial(T+UE_DOUBLE_PI*.5));
                }
            }
        }
        Hub.Box({0,0,0},{.014,W+.003,.014});
        const FLinearColor Metal[]={{.151f,.179f,.192f},{.25f,.32f,.366f},{.204f,.186f,.167f}};
        Tyre.Upload(Wheel,0,Paint,{.016f,.017f,.019f},3.f,.68f);
        Rim.Upload(Wheel,1,Paint,Metal[Variant],0.f,.29f,.78f);
        Hub.Upload(Wheel,2,Paint,{.003f,.004f,.008f});
        Marking.Upload(Wheel,3,Paint,{.957f,.488f,.013f});
    }
}

void AShanghaiCar::BuildCar()
{
    using namespace ShanghaiCoachwork;
    FSurface Shell, Carbon, Accent, Alloy, Dark, Helmet, Visor, Halo;
    const double Front=Drive.car.setup.frontArm;
    const double Rear=-Drive.car.setup.rearArm;
    const int32 Variant=Drive.paint;
    const BodyProfile& Style=shsim::coachwork::profiles[Variant];
    const bool bSilver=Variant==1, bScarlet=Variant==2;
    const auto& Nose=Style.nose;
    const auto& Wing=Style.front;
    const auto& Tail=Style.tail;

    // Layered floor and cell. The wheel, its column and the driver's view
    // occupy a clear volume above the cockpit liner.
    Loft(Carbon,{{-2.18,0,.14,.49,.09},{-1.47,0,.087,.55,.04},{-1.15,0,.069,.79,.027},
                 {.42,0,.069,.82,.024},{.76,0,.101,.36,.047}});
    Loft(Shell,{{-2.13,0,.32,.16,.136},{-1.45,0,.325,.28,.207},{-.78,0,.367,.39,.266},
                {-.31,0,.339,.389,.246},{.21,0,.37,.351,.265},{.51,0,.399,.292,.222},
                {1.11,0,bSilver?.439:.413,Nose.waist+.056,.141},
                {1.58,0,bSilver?.427:.384,Nose.waist+.018,.115},
                {1.962,0,bSilver?.394:.349,Nose.waist,.097,bScarlet?.49:.83},
                {2.197,0,Nose.height+.123,Nose.halfWidth+.058,.079},
                {Nose.tip-.17,0,Nose.height+.041,Nose.halfWidth+.032,.068},
                {Nose.tip,0,Nose.height,Nose.halfWidth,Nose.halfDepth,bScarlet?.42:.9}},
                &Accent,bSilver ? 1 : (bScarlet ? 6 : 3));
    if (bSilver)
    {
        Loft(Carbon,{{2.25,0,.286,.038,.033},{2.486,0,.19,.039,.058},{2.6,0,.127,.022,.026}});
    }
    else if (bScarlet)
    {
        Loft(Carbon,{{2.305,0,.206,.144,.047},{2.604,0,.124,.163,.031},
                     {2.734,0,.122,.135,.018}});
    }
    else
    {
        Loft(Accent,{{2.401,0,.249,.128,.081},{2.59,0,.20,.109,.064},{2.692,0,.17,.069,.046}});
    }
    Loft(Dark,{{-.76,0,.61,.27,.094},{-.299,0,.563,.302,.059},{.15,0,.563,.23,.063}});

    // Three different engine covers and ram-air openings.
    if (bSilver)
    {
        Loft(Shell,{{-2.15,0,.365,.087,.058},{-1.39,0,.469,.136,.174},
                    {-.94,0,.646,.158,.296},{-.736,0,.71,.097,.313}},&Accent,2);
        for (double S : {-1.,1.})
        {
            const FRing Opening{-.672,.117*S,1.019,.09,.073,.68};
            Loft(Carbon,{{-1.11,.048*S,.742,.07,.119},{-.825,.11*S,.948,.103,.121},Opening},
                 &Accent,4,true);
            Duct(Accent,Carbon,Dark,Opening,.069);
        }
    }
    else if (bScarlet)
    {
        Loft(Shell,{{-2.14,0,.43,.099,.078},{-1.55,0,.511,.217,.186},
                    {-1.19,0,.624,.25,.271},{-.749,0,.726,.231,.34}},&Accent,8);
        Loft(Shell,{{-1.87,0,.535,.017,.082},{-1.382,0,.762,.018,.129},
                    {-.864,0,.916,.023,.166}},&Accent,2);
        const FRing Opening{-.666,0,1.052,.176,.112,.67,-.35};
        Loft(Shell,{{-1.128,0,.812,.131,.109},{-.827,0,1.013,.195,.141},Opening},
             &Accent,7,true);
        Duct(Carbon,Carbon,Dark,Opening,.062);
        Tube(Carbon,{-.664,0,.943},{-.664,0,1.16},.011);
    }
    else
    {
        Loft(Shell,{{-2.15,0,.429,.071,.065},{-1.67,0,.508,.145,.158},
                    {-1.28,0,.561,.187,.232},{-.961,0,.656,.231,.326},
                    {-.80,0,.702,.21,.405},{-.75,0,.714,.16,.249}},&Accent,5);
        const FRing Opening{-.659,0,1.051,.133,.104,.98};
        Loft(Accent,{{-.96,0,.905,.089,.087},{-.78,0,1.032,.155,.129},Opening},nullptr,0,true);
        Duct(Accent,Carbon,Dark,Opening,.078);
    }

    for (double S : {-1.,1.})
    {
        const auto& In=Style.side;
        const FRing Opening{In.x,In.y*S,In.z,In.halfWidth,In.halfHeight,In.rounding,In.taper};
        if (bSilver)
        {
            // A tall, thin intake body with an individual outboard floor fence.
            Loft(Shell,{{-1.462,S*.28,.268,.103,.097},{-1.069,S*.381,.31,.144,.133},
                        {-.668,S*.42,.302,.181,.188},{-.338,S*.442,.356,.17,.209},
                        {.051,S*.464,.37,.136,.182,.56},Opening},&Accent,11,true);
            Loft(Carbon,{{-1.017,S*.748,.119,.018,.048},{-.485,S*.77,.158,.017,.087},
                         {.296,S*.778,.103,.012,.036}},&Accent,3);
            Tube(Accent,{-.93,S*.468,.396},{-.369,S*.545,.508},.012);
            Tube(Accent,{-.369,S*.545,.508},{.19,S*.531,.51},.012);
        }
        else if (bScarlet)
        {
            // Broad shoulder, a deep lower scoop and an overhanging lip.
            Loft(Shell,{{-1.494,S*.33,.289,.119,.092},{-1.21,S*.414,.335,.177,.139},
                        {-.939,S*.531,.402,.261,.165,.69,.15},{-.462,S*.544,.435,.286,.184,.61,.21},
                        {.096,S*.551,.461,.292,.154,.59,.23},{.312,S*.549,.478,.28,.122,.55,.16},
                        Opening},&Accent,13,true);
            Loft(Carbon,{{-.739,S*.421,.178,.141,.087},{-.189,S*.461,.207,.177,.102},
                         {.371,S*.465,.249,.15,.059}},&Accent,8);
            Tube(Carbon,{In.x+.008,S*.304,In.z},{In.x+.008,S*.788,In.z},.012);
            for (int32 I=0; I<3; ++I)
                Loft(Carbon,{{-.18,S*(.68+.056*I),.124,.009,.052},
                             {.356,S*(.62+.063*I),.178,.01,.102}});
        }
        else
        {
            Loft(Shell,{{-1.51,S*.318,.277,.104,.096},{-1.261,S*.406,.305,.155,.151},
                        {-.981,S*.501,.337,.235,.198},{-.591,S*.534,.369,.267,.219},
                        {-.161,S*.539,.396,.275,.209},{.178,S*.541,.414,.266,.164},
                        Opening},&Accent,7,true);
            Loft(Carbon,{{-.947,S*.632,.135,.028,.077},{-.056,S*.708,.124,.034,.047},
                         {.295,S*.747,.119,.022,.061}},&Accent,5);
        }
        Duct(bScarlet?Carbon:Accent,Carbon,Dark,Opening,.118);
        Tube(Accent,{-1.115,S*.782,.094},{.39,S*.805,.093},.012);
        Loft(Shell,{{-.776,S*.299,.619,.096,.128},{-.357,S*.324,.614,.065,.096},
                    {.12,S*.289,.586,.072,.088},{.323,S*.267,.53,.043,.06}},&Accent,3);
        // Cooling louvres follow the upper surface of each sidepod.
        const int32 Slats=bSilver ? 4 : (bScarlet ? 8 : 6);
        for (int32 J=0; J<Slats; ++J)
        {
            const double X=-.21-J*.065;
            const double Y=bSilver ? .43 : .53;
            const double Z=bSilver ? .568-J*.011 : (bScarlet ? .635-J*.004 : .607-J*.003);
            Tube(Carbon,{X,S*(Y-.055),Z-.008},{X-.057,S*(Y+(bSilver?.095:.163)),Z-.049},.013);
        }
        // Far enough forward to see the mirror backs at the cockpit FOV.
        Tube(Carbon,{.071,S*.29,.601},{.254,S*.552,.727},.016);
        Loft(Shell,{{.191,S*.569,.726,.104,.045},{.269,S*.569,.725,.101,.043},
                    {.317,S*.569,.724,.061,.023}},&Accent,5);
        Loft(Alloy,{{.184,S*.569,.727,.095,.034},{.192,S*.569,.727,.094,.035}});

        for (double X : {Rear,Front})
        {
            const bool bForward=X==Front;
            const double Hub=S*Drive.car.setup.track*.5;
            const double Pickup=bForward ? Style.frontPickup : Style.rearPickup;
            const double Arm=bSilver ? .403 : (bScarlet ? .542 : .484);
            Tube(Carbon,{X-Arm,S*.084,.347},{X,Hub,.251},.023);
            Tube(Carbon,{X+.184,S*.065,bForward?.324:.26},{X,Hub,.251},.023);
            Tube(Carbon,{X-Arm*.83,S*.075,bForward?.464:.427},{X,Hub,.431},.022);
            Tube(Carbon,{X+.18,S*.065,bForward?.389:.41},{X,Hub,.431},.022);
            Tube(Alloy,{X-.352,S*.079,Pickup},{X,Hub,Pickup>.4?.248:.462},.016);
            Tube(Dark,{X+.075,S*.089,.357},{X+.082,Hub,.351},.014);
            Tube(Carbon,{X,Hub*.807,.36},{X,Hub,.36},.093);
        }

        // Separate front profiles with curved, swept and near-planar flaps.
        for (int32 J=0; J<Wing.blades; ++J)
        {
            auto Edge=[&](int32 K, bool bTrailing)
            {
                const double U=K/16.;
                const auto P=Wing.sample(U,J,bTrailing);
                return FVector(P.x,S*.966*U,P.z);
            };
            for (int32 K=0; K<16; ++K)
            {
                const FVector A=Edge(K,false), B=Edge(K,true), C=Edge(K+1,true), D=Edge(K+1,false);
                FSurface& Foil=J==Wing.blades-1 ? Shell : (J==0 && bSilver ? Accent : Carbon);
                Foil.Quad(A,B,C,D,{0,0,1});
                Dark.Quad(A,B,C,D,{0,0,-1});
                Tube(J==0 ? Accent : Carbon,A,D,.007);
            }
        }
        const auto End=Wing.sample(1.,Wing.blades-1,true);
        const auto Start=Wing.sample(1.,0,false);
        const double FenceTop=End.z+(bScarlet?.073:.034);
        Loft(Shell,{{End.x-.009,S*.957,(FenceTop+.071)*.5,.015,(FenceTop-.071)*.5},
                    {2.466,S*.957,(FenceTop+.054)*.5,.017,(FenceTop-.087)*.5},
                    {Start.x+.019,S*.957,Start.z+.019,.014,.079}},&Accent,bSilver ? 12 : 5);
        if (bScarlet)
            Tube(Accent,{End.x,S*.951,FenceTop-.024},{2.562,S*.952,.311},.013);
        Tube(Carbon,{2.297,S*.063,Nose.height+.089},{2.59,S*.107,.1},.023);

        // Endplate depth and the support layout follow each rear wing.
        const double Top=Tail.height;
        Loft(Shell,{{-2.609,S*Tail.halfSpan,Top-.146,.015,.171},
                    {-2.419,S*Tail.halfSpan,Top-.207,.016,.212},
                    {-2.152,S*Tail.halfSpan,Top-.236,.012,.083}},&Accent,bScarlet?4:9);
        if (!bSilver)
        {
            const double Mount=bScarlet ? .26 : .123;
            const double U=Mount/Tail.halfSpan;
            const double Contact=Top-Tail.bowl*(1-U*U)-.121*.193/(Tail.depth*.81);
            Tube(Carbon,{-1.843,S*.124,.318},{-2.39,S*Mount,Contact},.037);
        }

        FVector Prev(-.748,S*.298,.697);
        for (FVector Next : {FVector(-.599,S*.297,.963),FVector(-.479,S*.293,.992),
                             FVector(-.218,S*.281,.989),FVector(.017,S*.217,.975),
                             FVector(.121,S*.119,.94),FVector(.163,0,.922)})
        {
            Tube(Halo,Prev,Next,.028);
            Prev=Next;
        }
    }

    if (bSilver)
        Loft(Carbon,{{-2.415,0,.714,.037,.068},{-2.211,0,.54,.038,.084},
                     {-1.805,0,.344,.059,.089}});
    // A curved rear wing and slotted flap. Deeper Scarlet package has a
    // third plane, and Silver uses just two shallow planes.
    for (int32 J=0; J<(bScarlet ? 3 : 2); ++J)
    {
        auto RearEdge=[&](int32 K, bool bLeading)
        {
            const double U=K/16.;
            const double Z=Tail.height-Tail.bowl*(1-U*U);
            const double X=-2.583+J*Tail.depth*.61+(bLeading?Tail.depth*.81:0);
            return FVector(X,U*Tail.halfSpan,Z-J*.097-(bLeading?.121:0.));
        };
        for (int32 K=-16; K<16; ++K)
        {
            const FVector A=RearEdge(K,false), B=RearEdge(K,true);
            const FVector C=RearEdge(K+1,true), D=RearEdge(K+1,false);
            (J==0?Shell:Carbon).Quad(A,B,C,D,{0,0,1});
            Carbon.Quad(A,B,C,D,{0,0,-1});
            Tube(J==0 ? Accent : Carbon,A,D,.009);
        }
    }
    Loft(Carbon,{{-2.248,0,.355,.505,.028},{-2.07,0,.222,.491,.039}});
    const int32 Fins=bSilver?2:(bScarlet?4:3);
    for (int32 J=-Fins; J<=Fins; ++J)
        Loft(Carbon,{{-2.242,J*.453/Fins,.133,.009,.103},{-1.976,J*.453/Fins,.086,.01,.042}});
    Accent.Box({-2.251,0,.314},{.035,.065,.036});
    for (double S : {-1.,1.})
    {
        const FRing Pipe{-2.293,S*.069,.442,.051,.051,.99};
        Loft(Alloy,{Pipe,{-2.062,S*.069,.429,.053,.053,.99}});
        Loft(Dark,{{-2.296,S*.069,.442,.044,.044,.99},{-2.29,S*.069,.442,.044,.044,.99}});
    }

    Tube(Halo,{.163,0,.922},{.204,0,.587},.025);
    Loft(Helmet,{{-.695,0,.721,.149,.101},{-.52,0,.704,.216,.127},{-.311,0,.632,.151,.095}});
    Loft(Helmet,{{-.662,0,.866,.071,.086},{-.572,0,.879,.133,.149},
                 {-.491,0,.882,.157,.163},{-.397,0,.868,.145,.151},
                 {-.317,0,.83,.126,.104},{-.274,0,.788,.085,.046}});
    Loft(Visor,{{-.508,0,.89,.161,.053},{-.393,0,.89,.153,.063},
                {-.296,0,.882,.109,.051},{-.271,0,.877,.069,.031}});

    const FLinearColor Bodies[] = {{.009f,.029f,.143f},{.463f,.546f,.61f},{.601f,.006f,.014f}};
    const FLinearColor Stripes[] = {{1.f,.124f,.004f},{.007f,.67f,.51f},{1.f,.7f,.071f}};
    Shell.Upload(Body,0,CoachPaint,Bodies[Drive.paint]);
    Carbon.Upload(Body,1,Paint,{.018f,.022f,.028f},2.f,.36f,.13f);
    Accent.Upload(Body,2,CoachPaint,Stripes[Drive.paint]);
    Alloy.Upload(Body,3,Paint,{.245f,.278f,.31f},0.f,.23f,.72f);
    Dark.Upload(Body,4,Paint,{.003f,.004f,.008f});
    Helmet.Upload(Body,5,Paint,Variant==0 ? FLinearColor(1.f,.63f,.008f) : FLinearColor(.86f,.89f,.92f));
    Visor.Upload(Body,6,Paint,{.014f,.058f,.115f});
    Halo.Upload(Body,7,Paint,{.012f,.018f,.026f});

    // One wide rear feed, split with slight overlap. The right vector of the rear
    // camera points left, so reverse the texture horizontally on the mirror glass.
    TArray<FVector> GlassPoints, GlassNormals;
    TArray<FVector2D> GlassUV;
    TArray<int32> GlassTriangles;
    for (double Side : {-1.,1.})
    {
        const int32 First=GlassPoints.Num();
        for (int32 I=0; I<24; ++I)
        {
            const double T=I*UE_DOUBLE_PI/12.;
            const double Y=FMath::Sin(T), Z=FMath::Cos(T);
            GlassPoints.Emplace(18.22,Side*56.9+9.15*Y,72.7+3.22*Z);
            GlassNormals.Emplace(-1,0,0);
            GlassUV.Emplace(.5-Side*.205-Y*.273,.50-Z*.39);
        }
        for(int32 K=1; K<23; ++K)
            GlassTriangles.Append({First,First+K+1,First+K});
    }
    Body->CreateMeshSection_LinearColor(8,GlassPoints,GlassTriangles,GlassNormals,GlassUV,
        TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false);
    auto* Reflector=UMaterialInstanceDynamic::Create(MirrorPaint,Body);
    Reflector->SetTextureParameterValue(TEXT("ViewFeed"),RearFeed);
    Body->SetMaterial(8,Reflector);

    // Section 3 remains the dynamically recoloured tyre mark.
    for (int32 Index=0; Index<Wheels.Num(); ++Index)
    {
        auto* Wheel=Wheels[Index].Get();
        const bool bFront=Index<2;
        const double Lateral=Drive.car.setup.track*(Index%2==0 ? -.5 : .5);
        Wheel->SetRelativeLocation(FVector(bFront?Front:Rear,Lateral,.36)*100.);
        BuildWheel(Wheel,Paint,bFront,Style,Variant);
    }
    ShownCompound=INDEX_NONE;
}
