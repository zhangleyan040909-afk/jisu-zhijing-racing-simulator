// Included after ShanghaiMesh::FSurface in ShanghaiGeometry.cpp.
#include "Sim/BodyProfiles.h"
#include <initializer_list>
#include <vector>

namespace ShanghaiCoachwork
{
    using ShanghaiMesh::FSurface;
    using shsim::coachwork::BodyProfile;
    #include "ShanghaiLettering.inl"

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

    // Piecewise-parametric transverse sampling keeps paint on the body
    // surface, including the reverse curvature just behind each intake.
    FVector Curve(const FRing& R, double Arc, double S, double Offset = 0.)
    {
        const double A = UE_DOUBLE_PI*Arc/20.;
        auto Power = [&](double V) { return std::copysign(std::pow(std::abs(V),R.Round),V); };
        const double V=Power(FMath::Cos(A));
        return {R.X, R.Y+S*Power(FMath::Sin(A))*(R.Width*(1+R.Taper*V)+Offset), R.Z+(R.Height+Offset)*V};
    }

    // Place a drawn race number on arbitrary body panels in surface coordinates.
    // Direction is defined from outside the car, including the far side.
    template<typename Project>
    void Numerals(FSurface& White, int32 Number, Project Surface, FVector Facing)
    {
        const int32 Count=Number>9 ? 2:1;
        for(int32 I=0; I<Count; ++I)
        {
            const int32 Glyph=(I==0 && Count>1)? Number/10 : Number%10;
            auto Point=[&](double U,double V)
            {
                return Surface((I+.07+U*.73+.13*(1.-V))/Count,V);
            };
            auto Patch=[&](double X0,double Y0,double X1,double Y1)
            {
                White.Quad(Point(X0,Y0),Point(X1,Y0),Point(X1,Y1),Point(X0,Y1),Facing);
            };
            if(Glyph==1)
            {
                Patch(.42,0,.71,1);
                White.Quad(Point(.12,.155),Point(.42,0),Point(.42,.25),Point(.12,.385),Facing);
                Patch(.2,.83,.42,1);
                Patch(.71,.83,.91,1);
            }
            else if(Glyph==4)
            {
                Patch(.59,0,.82,1);
                Patch(.01,.558,.59,.759);
                Patch(.82,.558,.98,.759);
                White.Quad(Point(.01,.558),Point(.381,0),Point(.59,0),Point(.281,.558),Facing);
            }
            else
            {
                Patch(.083,.09,.32,.91);
                Patch(.32,0,.938,.182);
                Patch(.32,.401,.738,.589);
                Patch(.32,.814,.738,1);
                Patch(.738,.401,.96,.912);
                White.Quad(Point(.083,.09),Point(.32,0),Point(.32,.09),Point(.083,.145),Facing);
                White.Quad(Point(.083,.91),Point(.32,.91),Point(.32,1),Point(.105,.922),Facing);
                White.Quad(Point(.738,.912),Point(.96,.912),Point(.835,1),Point(.738,1),Facing);
            }
        }
    }

    // Simple 5x7 construction lettering. Horizontal runs share a face.
    // Labels follow the sides of the two rear endplates. No texture atlas.
    void ModelCode(FSurface& Lettering,int32 Variant,double S,double Offset,double Top)
    {
        static constexpr int32 Atlas[][4][7]={
            {{30,17,17,30,20,18,17},{30,17,17,30,17,17,30},{14,17,1,2,4,8,31},{14,17,19,21,25,17,14}},
            {{17,17,17,21,21,21,10},{4,12,4,4,4,4,14},{31,16,16,30,1,17,14},{0,0,0,0,0,0,0}},
            {{15,16,16,14,1,1,30},{31,16,16,30,16,16,16},{14,17,1,2,4,8,31},{2,6,10,18,31,2,2}}
        };
        const int32 Count=Variant==1?3:4;
        auto P=[&](double X,double Y)
        {
            return FVector(-2.441+(X-3.*Count)*.011*S+.014*(1.-Y*.1428), S*(Offset+.016),
                           Top-.138-.01175*Y);
        };
        for (int32 Letter=0; Letter<Count; ++Letter)
            for (int32 Row=0;Row<7;++Row)
            {
                const int32 Bits=Atlas[Variant][Letter][Row];
                int32 X=0;
                while(X<5)
                {
                    if(!(Bits & (16>>X))) {++X;continue;}
                    const double Start=6.*Letter+X;
                    while(X<5 && (Bits & (16>>X))) ++X;
                    const double End=6.*Letter+X;
                    Lettering.Quad(P(Start,Row),P(End,Row),P(End,Row+1),P(Start,Row+1),{0,S,0});
                }
            }
    }

    // Sweep a thin, cambered element between arbitrary leading and
    // trailing edges. Each face and its edge trim share the same section samples.
    template<typename Edges>
    void Blade(FSurface& Face, FSurface& Underside, FSurface& Trim,
               int32 Steps, Edges Edge, double Thickness, bool bTrim)
    {
        constexpr int32 ChordSteps=6;
        for(double S:{-1.,1.})
        {
            for(int32 K=0; K<Steps; ++K)
            {
                const FVector A=Edge(K,false), B=Edge(K,true);
                const FVector D=Edge(K+1,false), C=Edge(K+1,true);
                auto Skin=[&](FVector Front,FVector Back,int32 J)
                {
                    const double T=J/double(ChordSteps);
                    const double Bulge=std::sin(UE_DOUBLE_PI*T);
                    return Front+(Back-Front)*T+FVector(0,0,Thickness*(S*(.15+.85*Bulge)-1.1*Bulge));
                };
                for(int32 J=0; J<ChordSteps; ++J)
                {
                    auto& PaintLayer=S<0?Underside:((J==0 && bTrim)?Trim:Face);
                    PaintLayer.Quad(Skin(A,B,J),Skin(A,B,J+1),Skin(D,C,J+1),Skin(D,C,J),{0,0,S});
                }
                const FVector First=Edge(K,S>0), Last=Edge(K+1,S>0);
                const FVector Cap(0,0,Thickness*.15);
                (S>0?Underside:Face).Quad(First+Cap,Last+Cap,Last-Cap,First-Cap,{-S,0,0});
            }
        }
    }

    // Woven carbon fairing over a wishbone, with a rounded leading edge.
    void Fairing(FSurface& Layer,FVector A,FVector B,double Chord,double Depth)
    {
        const FVector U=(B-A).GetSafeNormal();
        const FVector Up=FVector::CrossProduct({1,0,0},U).GetSafeNormal();
        const FVector Fore=FVector::CrossProduct(U,Up);
        auto Point=[&](int32 K)
        {
            const double T=K*UE_DOUBLE_PI/6.;
            return Fore*(Chord*FMath::Cos(T))+Up*(Depth*FMath::Sin(T)*(1+.32*FMath::Cos(T)));
        };
        for (int32 K=0; K<12; ++K)
        {
            const FVector P=Point(K), Q=Point(K+1);
            Layer.Quad(A+P,B+P,B+Q,A+Q,P+Q);
        }
    }

    void BuildWheel(UProceduralMeshComponent* Wheel, UMaterialInterface* Paint, bool bFront,
                    const BodyProfile& Shape, int32 Variant)
    {
        const double W=bFront ? .153 : .192;
        FSurface Tyre, Rim, Hub, Marking;
        auto Radial=[](double Angle) { return FVector(FMath::Cos(Angle),0,FMath::Sin(Angle)); };
        constexpr int32 Segments=96;
        for (int32 J=0; J<Segments; ++J)
        {
            const FVector A=Radial(J*2.*UE_DOUBLE_PI/Segments);
            const FVector B=Radial((J+1)*2.*UE_DOUBLE_PI/Segments);
            const FVector Edge(0,W-.039,0);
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
                auto Ring=[&](FSurface& Layer,double R0,double Z0,double R1,double Z1,FVector Out)
                {
                    Layer.Quad(A*R0+Axis*Z0,B*R0+Axis*Z0,B*R1+Axis*Z1,A*R1+Axis*Z1,Out);
                };
                // A rounded shoulder with radial normals blending into the
                // sidewall. Keep the rolling radius used by the simulation.
                for(int32 K=0;K<5;++K)
                {
                    const double U=UE_DOUBLE_PI*K/10., V=UE_DOUBLE_PI*(K+1)/10.;
                    Ring(Tyre,.321+.039*FMath::Cos(U),W-.039+.039*FMath::Sin(U),
                         .321+.039*FMath::Cos(V),W-.039+.039*FMath::Sin(V),A+B+Axis);
                    for(int32 I=Tyre.Positions.Num()-4;I<Tyre.Positions.Num();++I)
                    {
                        const FVector P=Tyre.Positions[I];
                        const FVector R=FVector(P.X,0,P.Z).GetSafeNormal();
                        Tyre.Normals[I]=(P-R*32.1-Axis*((W-.039)*100.)).GetSafeNormal();
                    }
                }
                Ring(Tyre,.321,W,.257,W,Axis);
                Ring(Tyre,.257,W,.231,W-.011,Axis);
                Ring(Marking,.314,W+.001,.310,W+.001,Axis);
                Ring(Marking,.262,W+.001,.259,W+.001,Axis);
                // Compound dashes and paired timing witness marks.
                const int32 Stamp=J%48;
                if(Stamp<12 || Stamp==13 || Stamp==15)
                    Ring(Marking,.301,W+.001,.275,W+.001,Axis);
                if(Stamp==0 || Stamp==6) Ring(Hub,.293,W+.002,.28,W+.002,Axis);
                Ring(Rim,.242,W-.001,.229,W-.001,Axis);
                Ring(Hub,.229,W-.001,.214,W-.012,-A-B);
                Ring(Rim,.214,W-.012,.201,W-.010,Axis);
                Ring(Hub,.201,W-.010,.084,W-.022,Axis);
                Ring(Rim,.084,W-.022,.061,W-.009,Axis);
                Ring(Hub,.061,W-.009,.031,W-.017,Axis);
                Ring(Rim,.031,W-.017,.012,W+.002,Axis);
                Ring(Hub,.012,W+.002,.002,W+.002,Axis);
                if(J%3==0)Ring(Hub,.212,W-.008,.203,W-.008,Axis);
                if(J%8==1)Ring(Hub,.080,W-.007,.072,W-.007,Axis);
            }
        }
        // Recessed aero covers and turbine-like vents, rather than an exposed
        // open-spoke road car rim. The centre nut sits proud of the disc.
        for(double S:{-1.,1.})
        {
            const FVector Axis(0,S,0);
            for(int32 I=0;I<Shape.vents;++I)
            {
                const double Angle=2.*UE_DOUBLE_PI*I/Shape.vents;
                const double R=Variant==1?.144:.162;
                const double Sweep=Variant==1?.23:(Variant==2?.06:.135);
                Rim.Quad(Radial(Angle)*R+Axis*(W-.012),
                         Radial(Angle+.045)*R+Axis*(W-.012),
                         Radial(Angle+Sweep+.106)*.198+Axis*(W-.009),
                         Radial(Angle+Sweep)*.198+Axis*(W-.009),Axis);
            }
        }
        Hub.Box({0,0,0},{.005,W+.002,.005});
        const FLinearColor Metal[]={{.125f,.138f,.165f},{.198f,.235f,.258f},{.165f,.157f,.149f}};
        Tyre.Upload(Wheel,0,Paint,{.014f,.015f,.017f},3.f,.69f);
        Rim.Upload(Wheel,1,Paint,Metal[Variant],0.f,.31f,.65f);
        Hub.Upload(Wheel,2,Paint,{.006f,.008f,.011f},0.f,.37f,.21f);
        Marking.Upload(Wheel,3,Paint,{.957f,.488f,.013f});
    }
}

void AShanghaiCar::BuildCar(bool bRival)
{
    using namespace ShanghaiCoachwork;
    FSurface Shell, Carbon, Accent, Alloy, Dark, Helmet, Visor, Halo, Fairings, White, Stop;
    const double Front=Drive.car.setup.frontArm;
    const double Rear=-Drive.car.setup.rearArm;
    const int32 Variant=Drive.paint;
    const BodyProfile& Style=shsim::coachwork::profiles[Variant];
    const bool bSilver=Variant==1, bScarlet=Variant==2, bBlue=Variant==0;
    const auto& Nose=Style.nose;
    const auto& Wing=Style.front;
    const auto& Tail=Style.tail;
    const auto Pod=shsim::coachwork::pod(Style);

    // Two-level floor, rear diffuser throat, longitudinal skid plank and
    // chassis with a continuous upper nose taper into the centre of the wing.
    Loft(Carbon,{{-2.19,0,.141,.515,.095,.29},{-1.535,0,.099,.543,.048,.34},
                 {-1.239,0,.078,.589,.034,.25},{-1.086,0,.075,.776,.031,.24},
                 {-.862,0,.074,.829,.03,.25},{-.475,0,.068,.835,.024,.25},
                 {.203,0,.068,.824,.024,.26},{.447,0,.071,.786,.027,.26},
                 {.618,0,.087,.651,.038,.32},{.763,0,.118,.36,.061,.41}});
    Dark.Box({-.295,0,.042},{1.015,.135,.003});
    Loft(Carbon,{{.542,0,.142,.254,.088,.43},{.734,0,.182,.214,.093,.53},
                  {.818,0,.222,.167,.078,.58},{.906,0,.268,.119,.041,.67}});
    Loft(Carbon,{{.629,0,.072,.221,.017,.34},{.801,0,.085,.168,.021,.52},
                  {.914,0,.096,.125,.009,.47}});
    Tube(Carbon,{.884,0,.093},{.801,0,.251},.012);
    const double BaseZ=bBlue?.398:(bSilver?.421:.386);
    auto& NoseColour=bBlue ? Accent : Shell;
    auto& Cowl=bSilver ? Carbon : Shell;
    auto& SideColour=bSilver ? Dark : Shell;
    const FRing Hood{1.056,0,BaseZ+.024,Nose.waist+.061,.147,.39};
    const FRing Bulkhead{1.702,0,BaseZ-.007,Nose.waist+.022,.112,.40};
    const FRing TipJoint{2.164,0,Nose.height+.131,Nose.halfWidth+.055,.081,.52};
    Loft(Shell,{{-2.107,0,.348,.146,.141},{-1.527,0,.358,.255,.186},
                {-1.219,0,.343,.296,.213},{-.743,0,.371,.367,.268,.5},
                {-.401,0,.358,.346,.242,.57},{-.107,0,.353,.319,.243,.54},
                {.261,0,.398,.337,.254,.46},{.532,0,.424,.298,.204,.41},
                {.833,0,.436,Nose.waist+.091,.166,.44},Hood,Bulkhead,
                {1.945,0,BaseZ-.038,Nose.waist,.101,.46},TipJoint},
                &Accent,bSilver?9:(bScarlet?12:14),true);
    Loft(NoseColour,{TipJoint,{2.316,0,Nose.height+.082,Nose.halfWidth+.028,.076,.52},
                     {Nose.tip-.133,0,Nose.height+.034,Nose.halfWidth+.014,.064,.51},
                     {Nose.tip-.051,0,Nose.height+.012,Nose.halfWidth+.007,.057,.53},
                     {Nose.tip,0,Nose.height,Nose.halfWidth,Nose.halfDepth,bScarlet?.49:.75},
                     {Nose.tip+.018,0,Nose.height-.003,Nose.halfWidth*.77,Nose.halfDepth*.73,.69},
                     {Nose.tip+.028,0,Nose.height-.004,Nose.halfWidth*.48,Nose.halfDepth*.48,.72}});
    // The two sets of numbers share one independently hideable mesh section.
    // The nose number sits on the flat bridge between two real loft stations.
    Numerals(White,Style.number,[&](double U,double V)
    {
        const double T=.181+.566*V;
        return FVector(Hood.X+(Bulkhead.X-Hood.X)*T,
            (.5-U)*(bBlue?.176:.26),
            Hood.Z+Hood.Height+T*(Bulkhead.Z+Bulkhead.Height-Hood.Z-Hood.Height)+.005);
    },{0,0,1});
    for (double X : {.495,.705,.827})
    {
        const double H=.651-(X-.476)*.114;
        Tube(Carbon,{X,0,H},{X-.009,0,H+(X>.8?.061:.101)},.004);
    }
    Loft(Dark,{{-.762,0,.618,.267,.093},{-.439,0,.589,.265,.051},
               {-.117,0,.578,.257,.042},{.154,0,.591,.227,.046}});
    Loft(Carbon,{{.133,0,.646,.238,.024},{.228,0,.652,.243,.022},{.292,0,.647,.197,.015}});

    // The spine is cut short on the RB20 shape. SF-24 keeps the triangular
    // inlet and long fin. The W15 version carries a central intake divider.
    const double H=Style.shoulder;
    const FRing Intake{-.686,0,1.043,bBlue?.137:(bSilver?.165:.120),
                      bScarlet?.105:.095,bBlue?.86:(bSilver?.62:.72),bScarlet?-.46:-.09};
    Loft(Cowl,{{-2.089,0,.417,.121,.108,.59},{-1.905,0,.436,.154,.144,.69},
               {-1.668,0,.478,.201,.164,.65},{-1.424,0,.523,.234,.207,.65},
               {-1.191,0,.594,.248,H-.496,.71},{-1.031,0,.631,.239,.36,.81},
               {-.928,0,.677,.219,.409,.78},{-.789,0,.693,.187,.374,.69},
               {-.738,0,.68,.165,.263,.62}},&Accent,bSilver?12:9);
    Loft(Cowl,{{-2.018,0,.591,.009,.081,.41},{-1.786,0,.728,.012,.167,.38},
               {-1.326,0,.858,.014,.185,.46},{-1.034,0,.917,.017,.179,.48},
               {-.847,0,.968,.019,.153,.55}},&Accent,bBlue?9:1);
    Loft(bBlue?Accent:(bSilver?Fairings:Shell),{{-1.239,0,.891,.101,.118},
         {-1.043,0,1.003,.129,.104},{-.866,0,1.036,Intake.Width+.016,Intake.Height+.005},
         {-.727,0,1.041,Intake.Width+.01,Intake.Height+.004},Intake},nullptr,0,true);
    Duct(Carbon,Carbon,Dark,Intake,.054);
    if(!bBlue) Tube(Carbon,{-.681,0,.938},{-.681,0,1.137},.009);
    Loft(Accent,{{-.984,0,1.127,.025,.022},{-.824,0,1.160,.028,.036},
                 {-.717,0,1.160,.026,.028}});
    Tube(Carbon,{-.799,-.154,1.182},{-.799,.154,1.182},.022);
    for (double S:{-1.,1.})
    {
        Tube(bBlue?Accent:Fairings,{-.799,S*.136,1.182},{-.799,S*.158,1.182},.0225);
        // Broad race number repeated on the vertical fin.
        Numerals(White,Style.number,[&](double U,double V)
        {
            return FVector(-1.657+(U-.5)*S*(bBlue?.136:.229)-.031*V,.017*S,.891+.063*S*(U-.5)-.154*V);
        },{0,S,0});

        // Upper wishbone nacelle to cockpit padding transition.
        Loft(Carbon,{{-.757,S*.228,.752,.033,.024,.44},
                     {-.683,S*.237,.716,.037,.049,.54},
                     {-.488,S*.242,.657,.031,.022,.46},
                     {-.121,S*.238,.642,.027,.012,.40},
                     {.156,S*.221,.661,.044,.011,.57}});
        Tube(Accent,{-.701,S*.223,.714},{-.522,S*.241,.661},.006);
        Tube(Dark,{-.554,S*.234,.663},{-.096,S*.235,.646},.007);
        // Small service hatch terminals and paired rivets on the nose seam.
        for(double U:{.17,.51,.84})
        {
            const auto P=Curve(Hood,2.,S,.0015)*(1.-U)+Curve(Bulkhead,2.,S,.0015)*U;
            Tube(Alloy,P-FVector(0,0,.0015),P+FVector(0,0,.002),.005);
            Alloy.Box(P+FVector(0,0,.001),{.004,.004,.002});
        }
        const auto SideStation=[&](int32 I)
        {
            const auto& P=Pod[I];
            return FRing{P.x,S*P.y,P.z,P.width,P.height,P.roundness,P.taper};
        };
        const FRing Mouth=SideStation(8);
        Loft(SideColour,{SideStation(0),SideStation(1),SideStation(2),SideStation(3),
             SideStation(4),SideStation(5),SideStation(6),SideStation(7),Mouth},nullptr,0,true);
        Duct(bBlue?Shell:Carbon,Carbon,Dark,Mouth,.092);
        // Lay paint into the same ring tessellation. Clipping the longitudinal
        // bands at each facet keeps marks flush at very low viewing angles.
        auto Ribbon=[&](FSurface& Skin, double Arc0,double Arc1, int32 First,int32 Last)
        {
            for (int32 I=First; I<Last; ++I)
            {
                const auto P=SideStation(I), Q=SideStation(I+1);
                Skin.Quad(Curve(P,Arc0,S,.003),Curve(Q,Arc0,S,.003),
                          Curve(Q,Arc1,S,.003),Curve(P,Arc1,S,.003),{0,S,.2});
            }
        };
        if (bBlue)
        {
            // L-shaped inlet: a low upper slot plus a separate vertical
            // throat against the chassis, below the extended overhang.
            const FRing Slot{.443,S*.391,.363,.048,.147,.49,.02};
            Loft(Shell,{{-.117,S*.352,.317,.095,.195,.5},{.285,S*.368,.36,.067,.141,.49},Slot},
                 nullptr,0,true);
            Duct(Carbon,Carbon,Dark,Slot,.062);
            Loft(Shell,{{.277,S*.548,.537,.242,.033,.46},{.428,S*.556,.537,.242,.016,.51},
                        {.513,S*.562,.536,.218,.009,.47}});
            Ribbon(Fairings,8,9,2,8);
            Ribbon(Fairings,9,10,2,8);
            Ribbon(Accent,10,10.55,2,8);
            // The pod shoulder encloses the twin high cooling exits.
            const FRing Cooling{-1.484,S*.197,.648,.123,.059,.66};
            Loft(Shell,{Cooling,{-1.258,S*.253,.716,.111,.081,.65},
                 {-1.064,S*.266,.762,.106,.091,.75},{-.873,S*.251,.79,.099,.111},
                 {-.681,S*.239,.779,.082,.101},{-.53,S*.236,.705,.061,.061}},&Fairings,5);
            const FRing Exit{-1.487,S*.197,.648,.107,.048,.7};
            Loft(Dark,{Exit,{-1.477,S*.197,.648,.103,.05,.7}});
        }
        else
        {
            // Forward-projecting lower lips. The W15 carries silver above
            // a black underbody, the Ferrari a second slim yellow pinline.
            const double Z=Mouth.Z-Mouth.Height;
            Loft(bSilver?Accent:Shell,{{Mouth.X-.135,S*.524,Z-.016,Mouth.Width+.039,.037,.45},
                 {Mouth.X-.016,S*.559,Z,Mouth.Width+.012,.011,.42},
                 {Mouth.X+(bSilver?.065:.091),S*.557,Z+.006,Mouth.Width-.017,.006,.45}});
            if (bSilver)
            {
                for(int32 N=2;N<7;++N) Ribbon(Shell,N,N+1,2,8);
                Ribbon(Accent,7,8,1,8);
                Ribbon(Accent,12,12.45,2,8);
            }
            else
            {
                Ribbon(Accent,7,8,1,8);
                Ribbon(Fairings,8,9,1,8);
                Ribbon(Carbon,13,14,2,8);
            }
        }
        // Diagonal graphic following the tumblehome. The lower section has
        // enough reverse curvature that each strip needs its own ring sample.
        if (!bScarlet)
        {
            for(int32 I=3;I<=6;++I)
            {
                const auto P=SideStation(I), Q=SideStation(I+1);
                auto OnPod=[&](double T, double Arc)
                {
                    return Curve(P,Arc,S,.004)*(1.-T)+Curve(Q,Arc,S,.004)*T;
                };
                if (bBlue)
                {
                    const double Start=I==3 ? .26 : .12;
                    const double W=I==3 ? .29 : .43;
                    Fairings.Quad(OnPod(Start,10.9),OnPod(Start+W,10.9),
                        OnPod(Start+W-.14,12.),OnPod(Start-.11,12.),{0,S,-.1});
                }
                else
                {
                    for(int32 K=0;K<3;++K)
                    {
                        const double T=.07+.304*K;
                        Alloy.Quad(OnPod(T,9),OnPod(T+.095,9),
                            OnPod(T+.195,9.71),OnPod(T+.061,9.71),{0,S,0});
                        Accent.Quad(OnPod(T+.077,9.93),OnPod(T+.195,9.93),
                            OnPod(T+.239,10.33),OnPod(T+.134,10.33),{0,S,0});
                    }
                }
            }
        }
        // Upper louvres run tangentially along the pod at the same sampled
        // stations as the body instead of hovering as individual cylinders.
        for(int32 K=3;K<=5;++K)
        {
            const auto P=SideStation(K), Q=SideStation(K+1);
            const int32 Vanes=bBlue?3:(bSilver?4:2);
            auto Point=[&](double T,double Arc)
            {
                return Curve(P,Arc,S,.004)*(1.-T)+Curve(Q,Arc,S,.004)*T;
            };
            for(int32 J=0;J<Vanes;++J)
            {
                for(int32 N=0;N<3;++N)
                {
                    const double T=(J+.481-.062*N)/Vanes;
                    const double Arc=N+.68;
                    Carbon.Quad(Point(T,Arc),Point(T+.27/Vanes,Arc),
                        Point(T+.208/Vanes,Arc+1),Point(T-.062/Vanes,Arc+1),{0,S*.51,1});
                }
            }
        }
        // Widened cockpit lip, floor front fences, brake ducts and a rolled
        // edge returning beneath the coke-bottle section.
        Loft(Shell,{{-.816,S*.287,.609,.109,.123},{-.714,S*.301,.641,.092,.115},
                    {-.341,S*.302,.613,.078,.085},{.127,S*.288,.593,.061,.081},
                    {.385,S*.247,.557,.056,.076}},&Accent,4);
        Loft(Carbon,{{-1.102,S*.694,.086,.032,.013},{-.873,S*.784,.119,.054,.014},
                     {-.601,S*.811,.136,.052,.017},{-.138,S*.834,.112,.031,.015},
                     {.241,S*.851,.099,.018,.019}});
        for (int32 K=0; K<4; ++K)
        {
            const double Y=.483+K*.097;
            Loft(Carbon,{{-.122,S*(Y+.047),.146,.005,.078,.41},{.215,S*(Y+.026),.169,.007,.107,.39},
                         {.437,S*(Y+.016),.149,.006,.078,.43},{.627-K*.047,S*Y,.111,.004,.039,.52}});
        }
        for(int32 K=0;K<5;++K)
            Fairing(Carbon,{.234-K*.076,S*.768,.086},{.182-K*.078,S*.853,.129},.014,.005);
        Tube(bBlue?Fairings:Accent,{-.912,S*.813,.083},{.31,S*.811,.084},.005);
        // Mirror stalks and covers. The reflector retains its original UVs.
        Fairing(Carbon,{.071,S*.29,.601},{.254,S*.552,.727},.024,.012);
        Tube(Carbon,{.319,S*.56,.536},{.257,S*.597,.697},.008);
        Loft(Shell,{{.191,S*.569,.726,.104,.045},{.241,S*.569,.725,.107,.044,.64},
                    {.298,S*.569,.725,.093,.033,.55},{.32,S*.569,.724,.067,.016}},&Accent,5);
        Loft(Alloy,{{.184,S*.569,.727,.095,.034},{.192,S*.569,.727,.094,.035}});

        for (double X : {Rear,Front})
        {
            const bool bForward=X==Front;
            const double Hub=S*Drive.car.setup.track*.5;
            const double Pickup=bForward ? Style.frontPickup : Style.rearPickup;
            const double Arm=bSilver ? .46 : (bScarlet ? .542 : .484);
            const double Edge=Hub-S*(bForward?.143:.179);
            Fairing(Carbon,{X-Arm,S*.084,.327},{X,Edge,.231},.046,.012);
            Fairing(Carbon,{X+.184,S*.065,bForward?.294:.268},{X,Edge,.231},.039,.013);
            Fairing(Carbon,{X-Arm*.86,S*.075,bForward?.473:.421},{X,Edge,.451},.051,.013);
            Fairing(Carbon,{X+.193,S*.065,bForward?.393:.413},{X,Edge,.451},.035,.011);
            Fairing(Carbon,{X-.352,S*.079,Pickup},{X,Edge,Pickup>.4?.242:.468},.024,.014);
            Fairing(Dark,{X+.075,S*.089,.357},{X+.082,Edge,.351},.025,.009);
            Tube(Carbon,{X,Edge-S*.049,.36},{X,Hub,.36},.141);
            Tube(Carbon,{X,Edge-S*.014,.231},{X,Edge-S*.014,.455},.029);
            if (!bForward) Tube(Carbon,{X,S*.183,.36},{X,Edge,.36},.037);
            const FRing Brake{X+.144,Edge-S*.021,.383,.029,.074,.57,.017};
            Loft(Carbon,{{X-.007,Edge-S*.024,.374,.037,.082},Brake},nullptr,0,true);
            Duct(Carbon,Carbon,Dark,Brake,.048);
            // The deflector turns with the upright, never with the spinning rim.
            // Simplified opponents retain the part in the static carbon mesh.
            if(bForward)
            {
                FSurface Moving;
                FSurface& Shield=bRival?Carbon:Moving;
                for (int32 K=0; K<14; ++K)
                {
                    auto Arc=[&](int32 J,double Y)
                    {
                        const double T=-.91+J*.107;
                        return FVector(X+.379*FMath::Sin(T),Edge+S*Y,.36+.379*FMath::Cos(T));
                    };
                    Shield.Quad(Arc(K,-.027),Arc(K,.043),Arc(K+1,.043),Arc(K+1,-.027),{0,0,1});
                    Shield.Quad(Arc(K,-.027),Arc(K+1,-.027),Arc(K+1,.043),Arc(K,.043),{0,0,-1});
                    Shield.Quad(Arc(K,-.027),Arc(K+1,-.027),Arc(K+1,-.027)-FVector(0,0,.039),
                                Arc(K,-.027)-FVector(0,0,.039),{0,-S,0});
                }
                Tube(Shield,{X-.123,Edge-S*.019,.71},{X-.073,Edge-S*.019,.441},.014);
                if(!bRival)
                {
                    const FVector Pivot=FVector(X,Hub,.36)*100.;
                    for(FVector& Point:Moving.Positions) Point-=Pivot;
                    auto* Guard=Deflectors[S<0.?0:1].Get();
                    Moving.Upload(Guard,0,Paint,{.012f,.016f,.021f},2.f,.34f,.18f);
                    Guard->SetRelativeLocationAndRotation(Pivot,FRotator::ZeroRotator);
                }
            }
        }

        for (int32 J=0; J<Wing.blades; ++J)
        {
            auto Edge=[&](int32 K, bool bTrailing)
            {
                const double U=K/28.;
                const auto P=Wing.sample(U,J,bTrailing);
                return FVector(P.x,S*.972*U,P.z);
            };
            FSurface& Foil=J==Wing.blades-1 ? Shell : Carbon;
            Blade(Foil,Dark,bBlue?Fairings:Accent,28,Edge,J==0?.008:.005,J==0 || J==3);
            for (int32 K:{7,16,24})
            {
                if (J==0) continue;
                const auto P=Wing.sample(K/28.,J-1,true);
                Tube(Carbon,{P.x,S*.972*K/28.,P.z},Edge(K,false),.004);
            }
        }
        const auto End=Wing.sample(1.,Wing.blades-1,true);
        const auto Start=Wing.sample(1.,0,false);
        const double FenceTop=End.z+.036;
        Loft(Shell,{{End.x-.012,S*.969,FenceTop-.066,.009,.064,.44},
                {End.x+.035,S*.969,FenceTop-.114,.011,.114,.49},
                {2.418,S*.972,FenceTop-.136,.011,.128,.47},
                {2.548,S*.967,Start.z+.049,.012,.105,.52},
                {Start.x,S*.954,Start.z+.015,.009,.067,.68}},&Accent,4);
        Loft(Carbon,{{End.x-.034,S*.96,.083,.031,.011,.38},{2.471,S*.964,.075,.03,.008,.39},
                     {Start.x,S*.951,.094,.034,.009,.36}});
        Tube(Carbon,{End.x+.061,S*.941,.243},{End.x+.179,S*.978,.23},.009);
        // Nose attachment points on the second and third flap.
        const auto FrontPost=Wing.sample(.052,1,false);
        Tube(Carbon,{2.418,S*.044,Nose.height+.024},{FrontPost.x,S*.052,FrontPost.z},.018);
        Tube(Carbon,{2.303,S*.071,Nose.height+.109},{2.405,S*.115,.235},.016);

        // Swept rear wing endplates. Two pillars on SF-24, a central spine
        // below the other two wings. Secondary beam wing below the diffuser.
        const double Top=Tail.height;
        ModelCode(bSilver?Dark:(bBlue?Accent:Fairings),Variant,S,Tail.halfSpan,Top+.025);
        Loft(Shell,{{-2.601,S*Tail.halfSpan,Top-.097,.011,.087,.44},
                    {-2.547,S*Tail.halfSpan,Top-.164,.012,.161,.39},
                    {-2.401,S*Tail.halfSpan,Top-.209,.014,.197,.43},
                    {-2.246,S*Tail.halfSpan,Top-.261,.011,.137,.43},
                    {-2.131,S*Tail.halfSpan,Top-.322,.009,.062,.41}},&Accent,4);
        Loft(Carbon,{{-2.448,S*Tail.halfSpan,.492,.011,.159,.55},
                     {-2.279,S*Tail.halfSpan,.476,.014,.185,.47},
                     {-2.194,S*.487,.402,.009,.102,.55}});
        for (int32 K=0; K<6; ++K)
            Stop.Box({-2.606,S*Tail.halfSpan,Top-.149+K*.022},{.004,.009,.007});
        for(double X:{-2.476,-2.435,-2.394})
            Tube(Carbon,{X,S*(Tail.halfSpan+.014),Top-.295},
                        {X+.038,S*(Tail.halfSpan+.014),Top-.255},.005);
        if (bScarlet)
            Loft(Carbon,{{-2.401,S*.152,.736,.016,.067,.42},
                {-2.304,S*.149,.539,.021,.205,.49},{-1.976,S*.116,.397,.014,.092,.41}});

        FVector Prev(-.748,S*.298,.697);
        for (FVector Next : {FVector(-.679,S*.303,.829),FVector(-.599,S*.297,.96),
                             FVector(-.567,S*.297,.981),FVector(-.519,S*.296,.991),
                             FVector(-.427,S*.293,.993),FVector(-.218,S*.281,.989),
                             FVector(-.084,S*.249,.984),FVector(.017,S*.213,.969),
                             FVector(.092,S*.156,.951),FVector(.141,S*.084,.933),
                             FVector(.163,0,.922)})
        {
            Tube(Halo,Prev,Next,.029);
            Prev=Next;
        }
    }

    if(!bScarlet)
        Loft(Carbon,{{-2.473,0,.658,.026,.097,.52},{-2.351,0,.564,.032,.211,.44},
                     {-2.184,0,.447,.034,.171,.49},{-1.856,0,.354,.052,.104}});
    for (int32 J=0; J<2; ++J)
    {
        auto RearEdge=[&](int32 K,bool bTrailing)
        {
            const double U=K/20.-1.;
            const double Z=Tail.height-Tail.bowl*(1-U*U);
            const double Chord=Tail.depth*(1.-.22*U*U);
            const double X=-2.583+.026*U*U+J*Chord*.56;
            return FVector(X+(bTrailing?0.:Chord*.716),U*Tail.halfSpan,Z-J*.112-(bTrailing?0.:.139));
        };
        Blade(J==0?Shell:Carbon,Carbon,Accent,40,RearEdge,.008,J==0);
        auto BeamEdge=[&](int32 K,bool bTrailing)
        {
            const double U=K/12.-1.;
            return FVector(-2.446+.156*J+(bTrailing?0.:.176),U*.537,
                .473-.087*J+.033*U*U-(bTrailing?0.:.095));
        };
        Blade(Carbon,Dark,Accent,24,BeamEdge,.005,false);
    }
    // The rear element leading edge is reinforced where each endplate meets
    // the foil, and the spar carries a short, high-contrast race stripe.
    for(double S:{-1.,1.})
    {
        const double Y=S*Tail.halfSpan;
        Loft(Carbon,{{-2.472,Y-S*.025,Tail.height-.186,.017,.069,.51},
                     {-2.329,Y-S*.023,Tail.height-.229,.021,.078,.57},
                     {-2.242,Y-S*.026,Tail.height-.294,.028,.048,.59}});
        Tube(Accent,{-2.581,Y+S*.012,Tail.height-.049},{-2.382,Y+S*.012,Tail.height-.042},.006);
    }
    // DRS linkage shroud, pivot and actuator. Flap is static in this mesh.
    Loft(Carbon,{{-2.574,0,Tail.height-Tail.bowl-.035,.027,.021},
         {-2.448,0,Tail.height-Tail.bowl-.093,.034,.048},
         {-2.286,0,Tail.height-Tail.bowl-.197,.028,.054},
         {-2.201,0,Tail.height-Tail.bowl-.282,.019,.021}});
    Tube(Alloy,{-2.554,0,Tail.height-Tail.bowl-.019},{-2.404,0,Tail.height-Tail.bowl-.12},.009);
    Tube(Alloy,{-2.526,-.041,Tail.height-Tail.bowl-.046},{-2.526,.041,Tail.height-Tail.bowl-.046},.011);

    Loft(Carbon,{{-2.269,0,.363,.511,.029,.37},{-2.163,0,.289,.514,.017,.35},
                 {-2.032,0,.206,.504,.039,.37}});
    for (int32 J=-4; J<=4; ++J)
        Loft(Carbon,{{-2.266,J*.121,.209,.006,.135,.36},{-2.148,J*.118,.151,.008,.094,.37},
                     {-1.967,J*.114,.086,.008,.039,.44}});
    Dark.Box({-2.278,0,.261},{.045,.061,.086});
    for(int32 I=-2; I<=2; ++I)
        for(int32 J=-1; J<=1; ++J)
            Stop.Box({-2.326,.032*J,.26+.028*I},{.004,.013,.011});
    const FRing Pipe{-2.321,0,.439,.072,.063,.99};
    Loft(Alloy,{Pipe,{-2.227,0,.436,.067,.061,.99},{-2.015,0,.434,.061,.059,.99}});
    Loft(Dark,{{-2.322,0,.439,.063,.055,.99},{-2.293,0,.439,.064,.055,.99}});

    Tube(Halo,{.163,0,.922},{.204,0,.587},.025);
    Loft(Helmet,{{-.695,0,.721,.149,.101},{-.52,0,.704,.216,.127},{-.311,0,.632,.151,.095}});
    Loft(Helmet,{{-.662,0,.866,.071,.086},{-.572,0,.879,.133,.149},
                 {-.491,0,.882,.157,.163},{-.397,0,.868,.145,.151},
                 {-.317,0,.83,.126,.104},{-.274,0,.788,.085,.046}});
    Loft(Visor,{{-.508,0,.89,.161,.053},{-.393,0,.89,.153,.063},
                {-.296,0,.882,.109,.051},{-.271,0,.877,.069,.031}});

    const FLinearColor Bodies[]={{.008f,.019f,.063f},{.436f,.535f,.588f},{.655f,.007f,.011f}};
    const FLinearColor Stripes[]={{1.f,.536f,.002f},{.002f,.633f,.482f},{1.f,.625f,.028f}};
    const FLinearColor Highlights[]={{.871f,.012f,.024f},{.535f,.008f,.018f},{.937f,.95f,.935f}};
    Shell.Upload(Body,0,CoachPaint,Bodies[Variant],0.f,bBlue?.41f:.24f,bSilver?.62f:.15f);
    Carbon.Upload(Body,1,Paint,{.012f,.016f,.021f},2.f,.34f,.18f);
    Accent.Upload(Body,2,CoachPaint,Stripes[Variant],0.f,.28f,.12f);
    Alloy.Upload(Body,3,Paint,{.253f,.28f,.309f},0.f,.24f,.83f);
    Dark.Upload(Body,4,Paint,{.004f,.005f,.008f},0.f,.54f,.06f);
    Helmet.Upload(Body,5,Paint,Variant==0 ? FLinearColor(1.f,.62f,.012f) : FLinearColor(.86f,.89f,.92f));
    Visor.Upload(Body,6,Paint,{.014f,.058f,.115f},0.f,.12f,.68f);
    Halo.Upload(Body,7,Paint,{.013f,.018f,.024f},2.f,.4f,.19f);
    Fairings.Upload(Body,9,CoachPaint,Highlights[Variant],0.f,.31f,.08f);
    White.Upload(Body,10,Paint,bSilver?FLinearColor(.882f,.011f,.052f):FLinearColor(.951f,.964f,.988f),0.f,.39f,.11f);
    Stop.Upload(Body,11,Paint,{2.85f,.003f,.002f},0.f,.18f,.23f);
    FSurface TeamInk;
    RearLettering(TeamInk,Tail,Variant);
    TeamInk.Upload(Body,12,Paint,bSilver?FLinearColor(.015f,.74f,.52f):FLinearColor(.97f,.97f,.96f),0.f,.37f,.06f);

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
