// Included after ShanghaiMesh::FSurface in ShanghaiGeometry.cpp.
#include "Sim/UpperBody.h"
#include "Sim/BrakeStudy.h"
#include "Sim/CockpitFit.h"
#include "Sim/AeroDetail.h"
#include "Sim/Linkage.h"
#include "Sim/CoachTrim.h"
#include "Sim/WingSkin.h"
#include "ShanghaiFinish.h"
#include "Sim/Livery.h"
#include <initializer_list>
#include <vector>

namespace ShanghaiCoachwork
{
    using ShanghaiMesh::FSurface;
    using shsim::coachwork::BodyProfile;

    #include "ShanghaiCarRing.inl"
    #include "ShanghaiSurvivalCell.inl"

    // Reuse the normals on both sides of a paint boundary. Hard edges are
    // retained at caps, duct lips and separate panels.
    void Loft(FSurface& Base, std::initializer_list<FRing> Sections,
              FSurface* Stripe=nullptr, int32 Band=0, bool bOpenFront=false, FSurface* Inner=nullptr)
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
            FSurface& Outer=Stripe && Arc>=Band && Arc<Band+2 ? *Stripe : Base;
            for (int32 K=0; K<Last; ++K)
            {
                const bool Interior=Inner && Arc<5 && (Rings[K].bOpenCockpit || Rings[K+1].bOpenCockpit);
                FSurface& Skin=Interior ? *Inner : Outer;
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
        Inner.Width*=.90; Inner.Height*=.83; Inner.X+=.002;
        FRing Back=Inner;
        Back.Width*=.86; Back.Height*=.78; Back.X-=Depth;
        const FVector Center(Back.X,Back.Y,Back.Z);
        // Half-ellipse rolled edge. The outside meets the pod at its exact
        // end section, while the inner rim bends back into the tunnel.
        std::array<FRing,6> Bead;
        for(int32 K=0;K<6;++K)
        {
            const double Theta=K*UE_DOUBLE_PI/5.;
            const double Blend=.5-.5*FMath::Cos(Theta);
            Bead[K]=Mouth;
            Bead[K].X+=.009*FMath::Sin(Theta)+.002*Blend;
            Bead[K].Width+=Blend*(Inner.Width-Mouth.Width);
            Bead[K].Height+=Blend*(Inner.Height-Mouth.Height);
        }
        for (int32 I=0; I<40; ++I)
        {
            for(int32 K=0;K<5;++K)
            {
                auto& Skin=K<4?Lip:Tunnel;
                const auto A=Bead[K].Point(I),B=Bead[K].Point(I+1),
                    C=Bead[K+1].Point(I+1),D=Bead[K+1].Point(I);
                Skin.Quad(A,B,C,D,FVector::CrossProduct(D-A,B-A));
                const int32 N=Skin.Normals.Num()-4;
                auto Normal=[&](int32 L,int32 J)
                {
                    const auto Along=Bead[L==5?5:L+1].Point(J)-Bead[L?L-1:0].Point(J);
                    const auto Around=Bead[L].Point(J+1)-Bead[L].Point(J-1);
                    return FVector::CrossProduct(Along,Around).GetSafeNormal(1.e-20);
                };
                Skin.Normals[N]=Normal(K,I);Skin.Normals[N+1]=Normal(K,I+1);
                Skin.Normals[N+2]=Normal(K+1,I+1);Skin.Normals[N+3]=Normal(K+1,I);
            }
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
            Skin.Quad(A+P,B+P,B+Q,A+Q,P+Q);
            const int32 N=Skin.Normals.Num()-4;
            Skin.Normals[N]=Skin.Normals[N+1]=P.GetSafeNormal(1.e-18);
            Skin.Normals[N+2]=Skin.Normals[N+3]=Q.GetSafeNormal(1.e-18);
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

    #include "ShanghaiPodShell.inl"
    #include "ShanghaiPodEdges.inl"
    #include "ShanghaiSupports.inl"
    #include "ShanghaiLettering.inl"

    // Place a drawn race number on arbitrary body panels in surface coordinates.
    // Direction is defined from outside the car, including the far side.
    template<typename TLayer,typename Project>
    void Numerals(TLayer& White, int32 Number, Project Surface, FVector Facing)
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
    template<typename Paint>
    void ModelCode(Paint& Lettering,int32 Variant,double S,double Top)
    {
        static constexpr int32 Atlas[][4][7]={
            {{30,17,17,30,20,18,17},{30,17,17,30,17,17,30},{14,17,1,2,4,8,31},{14,17,19,21,25,17,14}},
            {{17,17,17,21,21,21,10},{4,12,4,4,4,4,14},{31,16,16,30,1,17,14},{0,0,0,0,0,0,0}},
            {{15,16,16,14,1,1,30},{31,16,16,30,16,16,16},{14,17,1,2,4,8,31},{2,6,10,18,31,2,2}}
        };
        const int32 Count=Variant==1?3:4;
        auto P=[&](double X,double Y)
        {
            return shsim::coachwork::transfer::XY{-2.448+(X-3.*Count)*.0098*S+.012*(1.-Y*.1428),
                           Top-.157-.0115*Y};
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

    // Station frames are cached once, not recomputed per triangle. The
    // leading edge has a shared point and a shared outward normal, including
    // across a change from the pinstripe to the underside material.
    template<typename Edges>
    void Blade(FSurface& Face, FSurface& Underside, FSurface& Trim,
               int32 Steps, Edges Edge, double Thickness, bool bTrim, bool bRival,
               double RootCapSide=0.)
    {
        using FProfile=shsim::coachwork::RolledFoil;
        struct FSection {FVector Front,Chord,Across,Delta;};
        TArray<FSection,TInlineAllocator<41>> Frames;
        Frames.Reserve(Steps+1);
        for(int32 K=0;K<=Steps;++K)
        {
            const FVector Front=Edge(K,false);
            Frames.Add(FSection{Front,Edge(K,true)-Front,FVector::ZeroVector,FVector::ZeroVector});
        }
        for(int32 K=0;K<=Steps;++K)
        {
            const auto& L=Frames[K?K-1:K];
            const auto& R=Frames[K<Steps?K+1:K];
            Frames[K].Across=R.Front-L.Front;
            Frames[K].Delta=R.Chord-L.Chord;
        }
        const int32 Last=FProfile::steps-(bRival?2:0);
        auto Step=[&](int32 J){return FProfile::station(J,bRival);};
        using FRib=std::array<FVector,FProfile::steps+1>;
        FRib RootTop{},RootBottom{};
        for(double S:{-1.,1.})
        {
            std::array<FProfile::Point,FProfile::steps+1> Section{};
            for(int32 J=0;J<=Last;++J) Section[J]=FProfile::sample(Step(J),S,Thickness);
            FRib Prev{},Normals{};
            for(int32 K=0;K<=Steps;++K)
            {
                FRib Rib{},Local{};
                const auto& F=Frames[K];
                for(int32 J=0;J<=Last;++J)
                {
                    const auto& P=Section[J];
                    Rib[J]=F.Front+F.Chord*P.u+FVector(0,0,P.z);
                    const FVector Across=F.Across+F.Delta*P.u;
                    const FVector Tangent=F.Chord*P.du+FVector(0,0,P.dz);
                    const auto N=FVector::CrossProduct(Across,Tangent).GetSafeNormal(1.e-20);
                    Local[J]=(J?N.Z*S:N.X)<0. ? -N:N;
                }
                if(!K)
                {
                    if(RootCapSide!=0.) (S>0.?RootTop:RootBottom)=Rib;
                }
                else for(int32 J=0;J<Last;++J)
                {
                    auto& Skin=S<0.?Underside:(bTrim && Step(J)<4?Trim:Face);
                    const bool Flip=FVector::CrossProduct(Rib[J]-Prev[J],Prev[J+1]-Prev[J]).Z*S<0.;
                    Skin.Quad(Prev[J],Prev[J+1],Rib[J+1],Rib[J],{0,0,S});
                    const int32 N=Skin.Normals.Num()-4;
                    Skin.Normals[N]=Normals[J];
                    Skin.Normals[N+1]=Flip?Local[J]:Normals[J+1];
                    Skin.Normals[N+2]=Local[J+1];
                    Skin.Normals[N+3]=Flip?Normals[J+1]:Local[J];
                }
                if(K && S>0.)
                {
                    const FVector Cap(0,0,Thickness*.3);
                    Underside.Quad(Prev[Last],Rib[Last],Rib[Last]-Cap,Prev[Last]-Cap,{-1,0,0});
                }
                Prev=Rib;
                Normals=Local;
            }
        }
        if(RootCapSide!=0.)
        {
            const FVector Out(0.,RootCapSide,0.);
            Underside.Quad(RootTop[0],RootTop[1],(RootTop[1]+RootBottom[1])*.5,RootBottom[1],Out);
            for(int32 J=1;J<Last;++J)
                Underside.Quad(RootTop[J],RootTop[J+1],RootBottom[J+1],RootBottom[J],Out);
        }
    }

    // The former pair of solid elliptical caps read as a flat black decal
    // from the chase camera. Form a thin lip and a continuous recessed bore.
    void TailPipe(FSurface& Metal,FSurface& Dark,bool bRival)
    {
        using FPipe=shsim::coachwork::ExhaustLip;
        const int32 Around=bRival?20:48;
        auto P=[&](int32 K,int32 J)
        {
            const auto& R=FPipe::profile[K];
            const double A=2.*UE_DOUBLE_PI*J/Around;
            return FVector(R.x,R.yRadius*FMath::Sin(A),FPipe::axis(R.x)+R.zRadius*FMath::Cos(A));
        };
        using FLoop=std::array<FVector,48>;
        FLoop Prev{},Normal{};
        for(int32 K=0;K<FPipe::count;++K)
        {
            FLoop Points{},Local{};
            for(int32 J=0;J<Around;++J)
            {
                Points[J]=P(K,J);
                const auto Forward=P(K?K-1:K,J)-P(FMath::Min(K+1,FPipe::count-1),J);
                Local[J]=FVector::CrossProduct(Forward,P(K,J+1)-P(K,J-1)).GetSafeNormal(1.e-20);
            }
            if(K) for(int32 J=0;J<Around;++J)
            {
                const int32 L=(J+1)%Around;
                auto& Skin=K<8?Metal:Dark;
                const FVector N=FVector::CrossProduct(Prev[J]-Points[J],Points[L]-Points[J]);
                Skin.Quad(Points[J],Points[L],Prev[L],Prev[J],N);
                const int32 Start=Skin.Normals.Num()-4;
                Skin.Normals[Start]=Local[J]; Skin.Normals[Start+1]=Local[L];
                Skin.Normals[Start+2]=Normal[L]; Skin.Normals[Start+3]=Normal[J];
            }
            Prev=Points;
            Normal=Local;
        }
        const auto Centre=(Prev[0]+Prev[Around/2])*.5;
        for(int32 J=0;J<Around;J+=2)
            Dark.Quad(Centre,Prev[J],Prev[J+1],Prev[(J+2)%Around],{-1,0,0});
    }

    // Machine a seat round the active lens. Keep the original image plane,
    // a dark gasket, and a silver return visible from the cockpit.
    void MirrorSeat(FSurface& Alloy,FSurface& Dark,double Side)
    {
        constexpr int32 Steps=48;
        auto Edge=[&](int32 I,double X,double Width,double Height)
        {
            const double A=I*(2.*UE_DOUBLE_PI/Steps);
            return FVector(X,Side*.569+Width*FMath::Sin(A),.727+Height*FMath::Cos(A));
        };
        for(int32 J=0;J<Steps;++J)
        {
            auto Rim=[&](FSurface& Skin,double X,double W,double H,double X2,double W2,double H2)
            {
                const FVector A=Edge(J,X,W,H),B=Edge(J+1,X,W,H);
                const FVector C=Edge(J+1,X2,W2,H2),D=Edge(J,X2,W2,H2);
                Skin.Quad(A,B,C,D,FVector::CrossProduct(B-A,D-A));
            };
            Rim(Dark,.191,.103,.043,.184,.100,.040);
            Rim(Alloy,.184,.100,.040,.180,.097,.037);
            Rim(Alloy,.180,.097,.037,.1795,.096,.036);
            Rim(Dark,.1795,.096,.036,.1795,.0895,.0311);
            Rim(Dark,.1795,.0895,.0311,.1823,.0895,.0311);
            if(!(J%2))
                Alloy.Quad({.183,Side*.569,.727},Edge(J,.183,.093,.034),
                    Edge(J+1,.183,.093,.034),Edge(J+2,.183,.093,.034),{-1,0,0});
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
            Layer.Quad(A+P,A+Q,B+Q,B+P,P+Q);
            auto FairNormal=[&](int32 J){
                const auto Slope=Point(J+1)-Point(J-1);
                const auto N=FVector::CrossProduct(Slope,U).GetSafeNormal(1.e-18);
                return FVector::DotProduct(N,Point(J))<0.?-N:N;
            };
            const int32 N=Layer.Normals.Num()-4;
            Layer.Normals[N]=Layer.Normals[N+3]=FairNormal(K);
            Layer.Normals[N+1]=Layer.Normals[N+2]=FairNormal(K+1);
        }
    }

    #include "ShanghaiWheelStudy.inl"
    #include "ShanghaiHardware.inl"
    #include "ShanghaiSeat.inl"
    #include "ShanghaiDriverFit.inl"
    #include "ShanghaiBodywork.inl"
    #include "ShanghaiUpperBody.inl"
    #include "ShanghaiAeroDetail.inl"
    #include "ShanghaiPaintwork.inl"
    #include "ShanghaiCoachTrim.inl"
    #include "ShanghaiWingSkin.inl"

    void BuildWheel(UProceduralMeshComponent* Wheel, UMaterialInterface* Paint, bool bFront,
                    const BodyProfile& Shape, int32 Variant, double Side, bool bRival)
    {
        const auto Casing=FTyreSection::fitted(bFront);
        const double W=Casing.halfWidth;
        FSurface Tyre, Rim, Hub, Marking;
        auto Radial=[](double Angle) { return FVector(FMath::Cos(Angle),0,FMath::Sin(Angle)); };
        const int32 Segments=bRival?96:144;
        for (int32 J=0; J<Segments; ++J)
        {
            const FVector A=Radial(J*2.*UE_DOUBLE_PI/Segments);
            const FVector B=Radial((J+1)*2.*UE_DOUBLE_PI/Segments);
            // Rivals use a rigid crown per wheel. The player streams the crown
            // and both shoulders independently in FShanghaiCasing.
            if(bRival)
            {
                const FVector Edge(0,Casing.halfTread,0);
                Tyre.Quad(A*.36-Edge,A*.36+Edge,B*.36+Edge,B*.36-Edge,A+B);
                const int32 First=Tyre.Normals.Num()-4;
                for (int32 K=0; K<4; ++K)
                {
                    FVector Normal=Tyre.Positions[First+K];
                    Normal.Y=0;
                    Tyre.Normals[First+K]=Normal.GetSafeNormal();
                }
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
                const int32 Steps=bRival?4:0;
                for(int32 K=0;K<Steps;++K)
                {
                    const auto L=Casing.corner(double(K)/Steps),R=Casing.corner(double(K+1)/Steps);
                    Ring(Tyre,L.r,L.y,R.r,R.y,A+B+Axis);
                    const double Rise=FTyreSection::radius-FTyreSection::shoulder;
                    const double Width=W-Casing.halfTread;
                    for(int32 I=Tyre.Positions.Num()-4;I<Tyre.Positions.Num();++I)
                    {
                        const FVector P=Tyre.Positions[I]*.01;
                        const FVector Ray=FVector(P.X,0,P.Z);
                        const double Axial=(FMath::Abs(P.Y)-Casing.halfTread)/(Width*Width);
                        const double RadialSlope=(Ray.Size()-FTyreSection::shoulder)/(Rise*Rise);
                        Tyre.Normals[I]=(Ray.GetSafeNormal()*RadialSlope+Axis*Axial).GetSafeNormal();
                    }
                }
                if(!bRival && S==Side)
                    WheelStudy::Bead(Tyre,A,B,Axis,W,J,true);
                else
                {
                    const auto Edge=WheelStudy::Study::sidewall[WheelStudy::Study::flexibleBands];
                    if(bRival) Ring(Tyre,.321,W,.257,W,Axis);
                    else Ring(Tyre,Edge.radius,W-Edge.recess,.257,W,Axis);
                    Ring(Tyre,.257,W,.231,W-.011,Axis);
                }
                if(S!=Side && !bRival)
                {
                    // Open inboard barrel. The rotor stays on the car when the tyre is removed.
                    Ring(Rim,.241,W-.003,.214,W-.008,Axis);
                    Ring(Hub,.214,W-.008,.214,-W+.012,-A-B);
                    continue;
                }
                Ring(Marking,.314,W+.001,.310,W+.001,Axis);
                Ring(Marking,.262,W+.001,.259,W+.001,Axis);
                // Compound dashes and paired timing witness marks.
                const int32 Stamp=J%(Segments/2);
                if(bRival && (Stamp<12 || Stamp==13 || Stamp==15))
                    Ring(Marking,.301,W+.001,.275,W+.001,Axis);
                if(bRival && (Stamp==0 || Stamp==6)) Ring(Hub,.293,W+.002,.28,W+.002,Axis);
                if(!bRival)
                {
                    Ring(Rim,.203,W-.009,.199,W-.006,Axis);
                    Ring(Rim,.098,W-.017,.095,W-.016,Axis);
                    Ring(Hub,.188,W-.012,.186,W-.011,Axis);
                    if(J%12==2)Ring(Marking,.226,W-.001,.220,W-.002,Axis);
                }
                Ring(Rim,.242,W-.001,.229,W-.001,Axis);
                Ring(Hub,.229,W-.001,.214,W-.012,-A-B);
                Ring(Rim,.214,W-.012,.201,W-.010,Axis);
                Ring(Hub,.201,W-.010,.084,W-.022,Axis);
                Ring(Rim,.084,W-.022,.061,W-.009,Axis);
                if(bRival)
                {
                    Ring(Hub,.061,W-.009,.031,W-.017,Axis);
                    Ring(Rim,.031,W-.017,.012,W+.002,Axis);
                    Ring(Hub,.012,W+.002,.002,W+.002,Axis);
                }
                if(J%3==0)Ring(Hub,.212,W-.008,.203,W-.008,Axis);
                if(J%8==1)Ring(Hub,.080,W-.007,.072,W-.007,Axis);
            }
        }
        // Recessed aero covers and turbine-like vents, rather than an exposed
        // open-spoke road car rim. The centre nut sits proud of the disc.
        for(double S:{-1.,1.})
        {
            if(S!=Side && !bRival)continue;
            const FVector Axis(0,S,0);
            if(!bRival)
            {
                Sidewall(Marking,Hub,W,S);
                // A concentric cover rim with moulded witness tabs.
                for(int32 K=0;K<32;++K)
                {
                    const double A=K*UE_DOUBLE_PI/16.,B=A+.075;
                    const FVector P=Radial(A),Q=Radial(B);
                    Rim.Quad(P*.239+Axis*(W-.0006),Q*.239+Axis*(W-.0006),
                             Q*.233+Axis*(W+.0008),P*.233+Axis*(W+.0008),Axis);
                    Hub.Quad(P*.233+Axis*(W+.0008),Q*.233+Axis*(W+.0008),
                             Q*.231+Axis*(W-.001),P*.231+Axis*(W-.001),Axis);
                }
                const FVector Valve=Radial(.48)*.189+Axis*(W-.012);
                Tube(Rim,Valve,Valve+Axis*.016,.007);
                RingBolt(Rim,Hub,Valve+Axis*.016,Axis,.006);
                WheelFace(Rim,Hub,Marking,W,S,Shape);
                continue;
            }
            // Multi-tooth wheel lock, torque witness and captive balance weights.
            const FVector Nut=Axis*(W+.007);
            for(int32 J=0;J<24;++J)
            {
                const double A=J*UE_DOUBLE_PI/12., B=A+UE_DOUBLE_PI/12.;
                const double EndRadius=J%2==0?.033:.028;
                const double StartRadius=J%2==0?.028:.033;
                const FVector P=Radial(A)*StartRadius, Q=Radial(B)*EndRadius;
                Rim.Quad(Nut+P,Nut+Q,Nut+Radial(B)*.014,Nut+Radial(A)*.014,Axis);
                Rim.Quad(Nut+P,Nut+Q,Nut+Q-Axis*.022,Nut+P-Axis*.022,P+Q);
                if(J%4==0)
                    RingBolt(Rim,Hub,Axis*(W-.007)+Radial(A)*.076,Axis,.004);
            }
            const FVector Witness=Nut+Axis*.0008;
            Marking.Quad(Witness+Radial(.17)*.028,Witness+Radial(.29)*.028,
                         Witness+Radial(.29)*.014,Witness+Radial(.17)*.014,Axis);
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
        // Offset every surface of the rear wheel axially. The mounting
        // points and spin axis stay in the original vehicle frame.
        if(Casing.dish>0.)
            for(FSurface* Layer:{&Tyre,&Rim,&Hub,&Marking})
                for(FVector& P:Layer->Positions)P.Y-=100.*Side*Casing.dish;
        const FLinearColor Metal[]={{.125f,.138f,.165f},{.198f,.235f,.258f},{.165f,.157f,.149f}};
        Tyre.Upload(Wheel,0,Paint,{.012f,.013f,.016f},3.f,.78f,0.f,true);
        if(auto* Compound=Cast<UMaterialInstanceDynamic>(Wheel->GetMaterial(0)))
            Compound->SetScalarParameterValue(TEXT("Specular"),.155f);
        Rim.Upload(Wheel,1,Paint,Metal[Variant],0.f,.31f,.65f);
        Hub.Upload(Wheel,2,Paint,{.009f,.011f,.015f},2.f,.42f,.27f);
        Marking.Upload(Wheel,3,Paint,{.957f,.488f,.013f});
    }
}

#include "ShanghaiLinkage.inl"

void AShanghaiCar::BuildCar(bool bRival)
{
    using namespace ShanghaiCoachwork;
    FSurface Shell, Carbon, Accent, Alloy, Dark, Helmet, Visor, Halo, Fairings, White, Stop;
    FSurface HelmetInk,HelmetSeal,TeamInk,HaloLine,HaloInk;
    const double Front=Drive.car.setup.frontArm;
    const double Rear=-Drive.car.setup.rearArm;
    const int32 Variant=Drive.paint;
    const BodyProfile& Style=shsim::coachwork::profiles[Variant];
    const bool bSilver=Variant==1, bScarlet=Variant==2, bBlue=Variant==0;
    const auto& Nose=Style.nose;
    const auto& Wing=Style.front;
    const auto& Tail=Style.tail;
    const FPod Pod(Style);
    const bool bStudioCell=!bRival;
    if(bStudioCell)
        for(auto* Part:{&Shell,&Carbon,&Accent,&Fairings,&Halo})Part->Layout.Enabled=true;

    // Two-level floor, rear diffuser throat, longitudinal skid plank and
    // chassis with a continuous upper nose taper into the centre of the wing.
    using FFloor=shsim::coachwork::FloorGuide;
    Loft(Carbon,{{-2.19,0,.141,.515,.095,.29},{-1.535,0,.099,FFloor::rear,.048,.34},
                 {-1.239,0,.078,FFloor::transition,.034,.25},{FFloor::endX,0,.077,FFloor::exit,.033,.25},
                 {-1.139,0,.076,.667,.032,.25},{-1.086,0,.075,.776,.031,.24},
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
    auto& Cowl=bSilver ? Carbon : Shell;
    auto& SideColour=bSilver ? Carbon : Shell;
    const FRing Hood{1.056,0,BaseZ+.024,Nose.waist+.061,.147,.39};
    const FRing Bulkhead{1.702,0,BaseZ-.007,Nose.waist+.022,.112,.40};
    const int32 BridgeIndex=Shell.Indices.Num();
    if(bStudioCell)
    {
        const FCellGrid Tub(Style,Hood,Bulkhead);
        Tub.Emit(Shell,bSilver?Carbon:Accent,Carbon,Dark,bSilver?12:(bScarlet?14:15),bBlue?nullptr:&Accent);
        for(double Sign:{-1.,1.})for(int32 K:{6,9})
            RingBolt(Alloy,Dark,Tub.Fixing(K,Sign),{0,0,1},.0052);
    }
    else Loft(Shell,{{-2.107,0,.348,.146,.141},{-1.527,0,.358,.255,.186},
                {-1.219,0,.343,.296,.213},{-.743,0,.371,.367,.268,.5},
                {-.711,0,.370,.365,.267,.51,0.,!bRival},
                {-.401,0,.358,.346,.242,.57,0.,!bRival},{-.107,0,.353,.319,.243,.54,0.,!bRival},
                {.132,0,.386,.331,.25,.48,0.,!bRival},{.154,0,.387,.333,.251,.48},
                {.261,0,.398,.337,.254,.46},{.532,0,.424,.298,.204,.41},
                {.833,0,.436,Nose.waist+.091,.166,.44},Hood,Bulkhead},
                bSilver?&Carbon:&Accent,bSilver?12:(bScarlet?14:15),true,&Carbon);
    // Project the bridge number onto the exact compound curvature. Both
    // number zones continue to share the hideable section on the grid.
    {
        const FCarPanel Bridge(Shell,BridgeIndex,1.,true);
        if(!bRival)
        {
            Scuttle(Bridge,Carbon,bBlue?Fairings:Accent,TeamInk,Alloy,Dark,Variant);
            for(double Sign:{-1.,1.})
            {
                const FCarPanel SideMark(Shell,BridgeIndex,Sign);
                ShanghaiBadge(SideMark,bSilver?Carbon:TeamInk,bBlue?Fairings:Accent,
                    [&](double U,double V){
                        return FPrintPoint{.764+Sign*.279*(U-.5),.539-.134*V};
                    });
            }
        }
        FPanelInk Digits{Bridge,White,.95};
        Numerals(Digits,Style.number,[&](double U,double V)
        {
            return FPrintPoint{Hood.X+(Bulkhead.X-Hood.X)*(.181+.566*V),(U-.5)*(bBlue?.176:.26)};
        },{0,0,1});
        if(bBlue || bSilver)
        {
            for(double Sign:{-1.,1.})
            {
                const FPanelInk Keyline{Bridge,Accent,.80};
                const FPanelInk Return{Bridge,bBlue?Fairings:Carbon,.82};
                Keyline.Quad({1.155,Sign*.152},{1.641,Sign*.109},{1.638,Sign*.115},{1.161,Sign*.156});
                Return.Quad({1.161,Sign*.156},{1.638,Sign*.115},{1.652,Sign*.120},{1.184,Sign*.171});
            }
        }
    }
    const int32 NoseIndex=Shell.Indices.Num();
    NoseSkin(Style,Shell,Carbon,Accent,Fairings,Alloy);
    if(!bRival)
    {
        const FCarPanel TopNose(Shell,NoseIndex,1.,true);
        ShanghaiBadge(TopNose,bSilver?Carbon:TeamInk,bBlue?Fairings:Accent,
            [](double U,double V){return FPrintPoint{1.760+V*.135,(U-.5)*.218};});
        const FPanelInk Seam{TopNose,Carbon,.60};
        Seam.Quad({1.732,-.145},{1.736,-.145},{1.736,.145},{1.732,.145});
    }
    for (double X : {.495,.705,.827})
    {
        const double H=.651-(X-.476)*.114;
        const auto Tip=FVector(X-.009,0,H+(X>.8?.061:.101));
        Tube(Carbon,{X,0,H-.035},Tip,.0037);
        if(!bRival)
        {
            Tube(Alloy,{X,0,H-.034},{X,0,H+.008},.009);
            Tube(Carbon,{X,0,H+.008},{X,0,H+.017},.006);
            if(X>.8)
            {
                Tube(Alloy,Tip-FVector(.027,0,0),Tip+FVector(.042,0,0),.0048);
                Tube(Alloy,Tip+FVector(.042,0,0),Tip+FVector(.056,0,0),.0028);
                Tube(Dark,Tip+FVector(.056,0,0),Tip+FVector(.057,0,0),.0019);
            }
        }
    }
    if(bRival)
        Loft(Dark,{{-.762,0,.618,.267,.093},{-.439,0,.589,.265,.051},
                   {-.117,0,.578,.257,.042},{.154,0,.591,.227,.046}});
    else
        RacingSeat(Body,Paint,Carbon,Alloy,Dark,Variant);
    Loft(Carbon,{{.133,0,.646,.238,.024},{.228,0,.652,.243,.022},{.292,0,.647,.197,.015}});

    // The spine is cut short on the RB20 shape. SF-24 keeps the triangular
    // inlet and long fin. The W15 version carries a central intake divider.
    const FRing Intake{-.686,0,1.043,bBlue?.137:(bSilver?.165:.120),
                      bScarlet?.105:.095,bBlue?.86:(bSilver?.62:.72),bScarlet?-.46:-.09};
    const int32 DeckIndex=Cowl.Indices.Num();
    EngineCover(Style,Cowl,Carbon,bBlue?Accent:Cowl,bBlue?Fairings:Cowl,Alloy,Dark,bRival);
    if(!bBlue)
    {
        // The silver cover shares its carbon section with louvre blades.
        // Stop at the last ring so the pattern only reaches the base skin.
        const int32 Step=bRival?2:1;
        const int32 DeckEnd=bSilver?DeckIndex+6*((FDeck::count-1)/Step)*(FDeck::around/Step):-1;
        for(double Sign:{-1.,1.})
            DeckMarkings(FCarPanel(Cowl,DeckIndex,Sign,false,DeckEnd),Shell,Accent,Fairings,Alloy,bSilver,bRival);
    }
    const int32 FinIndex=Cowl.Indices.Num();
    Loft(Cowl,{{-2.018,0,.591,.009,.081,.41},{-1.786,0,.728,.012,.167,.38},
               {-1.326,0,.858,.014,.185,.46},{-1.034,0,.917,.017,.179,.48},
               {-.847,0,.968,.019,.153,.55}},bBlue?nullptr:&Accent,1);
    {
        for(double Sign:{-1.,1.})
        {
            const FCarPanel Fin(Cowl,FinIndex,Sign);
            FPanelInk Digits{Fin,White,1.00};
            Numerals(Digits,Style.number,[&](double U,double V){
                const double X=-1.607+(U-.5)*Sign*(bBlue?.158:.224)-.042*V;
                return FPrintPoint{X,.910+.184*(X+1.607)-.136*V};
            },{0.,Sign,0.});
        }
    }
    Loft(bBlue?Accent:(bSilver?Fairings:Shell),{{-1.239,0,.891,.101,.118},
         {-1.043,0,1.003,.129,.104},{-.866,0,1.036,Intake.Width+.016,Intake.Height+.005},
         {-.727,0,1.041,Intake.Width+.01,Intake.Height+.004},Intake},nullptr,0,true);
    Duct(Carbon,Carbon,Dark,Intake,.054);
    if(!bRival)RollDuct(Carbon,bBlue?Accent:(bSilver?Fairings:Shell),bBlue?Fairings:Accent,Alloy,Intake,Style.number);
    else if(!bBlue) Tube(Carbon,{-.681,0,.938},{-.681,0,1.137},.009);
    Loft(Accent,{{-.984,0,1.127,.025,.022},{-.824,0,1.160,.028,.036},
                 {-.717,0,1.160,.026,.028}});
    Loft(Carbon,{{-.854,0.,1.177,.141,.012,.51},{-.832,0.,1.181,.153,.021,.48},
                 {-.794,0.,1.182,.153,.027,.49},{-.759,0.,1.182,.144,.021,.59}});
    for(double LensSide:{-1.,1.})
    {
        const auto Y=LensSide*.104;
        Loft(Dark,{{-.766,Y,1.182,.025,.018},{-.756,Y,1.182,.024,.017}});
        Loft(Alloy,{{-.7564,Y,1.182,.016,.013},{-.754,Y,1.182,.014,.011}});
        Loft(Dark,{{-.7544,Y,1.182,.011,.009},{-.753,Y,1.182,.009,.008}});
    }
    for (double S:{-1.,1.})
    {
        Tube(bBlue?Accent:Fairings,{-.799,S*.136,1.182},{-.799,S*.158,1.182},.0225);

        // Upper wishbone nacelle to cockpit padding transition.
        Loft(Carbon,{{-.757,S*.228,.752,.033,.024,.44},
                     {-.683,S*.237,.716,.037,.049,.54},
                     {-.488,S*.242,.657,.031,.022,.46},
                     {-.121,S*.238,.642,.027,.012,.40},
                     {.156,S*.221,.661,.044,.011,.57}});
        Tube(Accent,{-.701,S*.223,.714},{-.522,S*.241,.661},.006);
        Tube(Dark,{-.554,S*.234,.663},{-.096,S*.235,.646},.007);
        // A dark split line on the front access panel and flush quarter-turn fasteners.
        for(double U:{.13,.87})
        {
            auto Panel=[&](double T,double Arc){
                return Curve(Hood,Arc,S,.0012)*(1.-T)+Curve(Bulkhead,Arc,S,.0012)*T;
            };
            for(int32 K=0;K<5;++K)
                Dark.Quad(Panel(U,K),Panel(U,K+1),Panel(U+.004,K+1),Panel(U+.004,K),{0,0,1});
            RingBolt(Alloy,Carbon,Panel(U>.5?U-.032:U+.032,2.),{0,0,1},.006);
            RingBolt(Alloy,Carbon,Panel(U>.5?U-.032:U+.032,4.),{0,0,1},.005);
        }
        const auto& D=Pod.rings.back();
        const FRing Mouth{D.x,S*D.y,D.z,D.width,D.height,D.roundness,D.taper};
        const int32 PodIndex=SideColour.Indices.Num();
        SculptPod(SideColour,Pod,S,bRival,bSilver?&Shell:&Carbon);
        {
            const FCarPanel Panel(SideColour,PodIndex,S);
            if(bBlue) BlueFlank(Panel,Accent,Fairings,TeamInk,bRival);
            else if(bSilver) W15Flank(Panel,Shell,Accent,Alloy,TeamInk,bRival);
            else SF24Flank(Panel,Accent,Fairings,Carbon,TeamInk,bRival);
        }
        auto& IntakeLip=bBlue?Shell:(bSilver?Accent:Carbon);
        if(!bRival)
        {
            SculptInlet(IntakeLip,Carbon,Dark,Pod,S);
            HeatExchanger(Carbon,Dark,Mouth,bBlue?21:bSilver?18:23);
        }
        else
        {
            Duct(IntakeLip,Carbon,Dark,Mouth,.092);
            for(int32 J=-5;J<=5;++J)
            {
                const double U=J*.135;
                const FVector Foot(Mouth.X-.051,Mouth.Y+S*U*Mouth.Width,Mouth.Z);
                const double Height=Mouth.Height*(.64-.26*U*U);
                Carbon.Quad(Foot+FVector(0,-.002,-Height),Foot+FVector(0,.002,-Height),
                    Foot+FVector(0,.002,Height),Foot+FVector(0,-.002,Height),{1,0,0});
            }
        }
        if (bBlue)
        {
            // L-shaped inlet: a low upper slot plus a separate vertical
            // throat against the chassis, below the extended overhang.
            // The lower throat sweeps into the chassis with a tight
            // inner foot. The narrow upper neck sits behind the visor.
            const FRing Slot{.441,S*.390,.354,.051,.141,.47,.093};
            Loft(Shell,{{-.134,S*.347,.334,.076,.161,.71,.13},
                        {.041,S*.358,.350,.078,.164,.64,.12},
                        {.174,S*.369,.354,.072,.154,.56,.11},
                        {.293,S*.379,.355,.062,.145,.50,.10},
                        {.391,S*.386,.354,.053,.142,.48,.093},Slot},
                 nullptr,0,true);
            Duct(Carbon,Carbon,Dark,Slot,.069);
            if(!bRival)
            {
                Brow(Shell,Carbon,Style,S);
                for(int32 Row=-4;Row<=4;++Row)
                {
                    const FVector A(Slot.X-.043,S*.364,Slot.Z+Row*.022);
                    const FVector B=A+FVector(0,S*.054,0),H(-.011,0,.003);
                    Carbon.Quad(A,B,B+H,A+H,{1,0,1});
                }
            }
            else Loft(Shell,{{.277,S*.548,.537,.242,.033,.46},{.428,S*.556,.537,.242,.016,.51},
                             {.513,S*.562,.536,.218,.009,.47}});
            SplitCooler(Shell,Carbon,Dark,Fairings,Accent,Alloy,S,bRival);
        }
        else
        {
            // Forward-projecting lower lips. The W15 carries silver above
            // a black underbody, the Ferrari a second slim yellow pinline.
            const double Z=Mouth.Z-Mouth.Height;
            if(!bRival)
                Brow(bSilver?Accent:Shell,Carbon,Style,S);
            else Loft(bSilver?Accent:Shell,{{Mouth.X-.135,S*.524,Z-.016,Mouth.Width+.039,.037,.45},
                 {Mouth.X-.016,S*.559,Z,Mouth.Width+.012,.011,.42},
                 {Mouth.X+(bSilver?.065:.091),S*.557,Z+.006,Mouth.Width-.017,.006,.45}});
        }
        // Upper louvres run tangentially along the pod at the same sampled
        // stations as the body instead of hovering as individual cylinders.
        if(!bRival)
            Extractors(SideColour,Carbon,Dark,Pod,S,bBlue?8:bSilver?10:6);
        else for(int32 K=3;K<=5;++K)
        {
            const int32 Vanes=bBlue?3:(bSilver?4:2);
            auto Point=[&](double T,double Arc)
            {
                return PodAt(Pod,K+T,Arc,S,.004);
            };
            for(int32 J=0;J<Vanes;++J)
            {
                for(int32 N=0;N<3;++N)
                {
                    const double T=(J+.481-.062*N)/Vanes;
                    const double Arc=N+.68;
                    Carbon.Quad(Point(T,Arc),Point(T+.27/Vanes,Arc),
                        Point(T+.208/Vanes,Arc+1),Point(T-.062/Vanes,Arc+1),{0,S*.51,1});
                    const auto Lip=Point(T,Arc)+FVector(0,0,.009);
                    const auto EndLip=Point(T-.062/Vanes,Arc+1)+FVector(0,0,.009);
                    SideColour.Quad(Point(T-.16/Vanes,Arc),Lip,EndLip,Point(T-.222/Vanes,Arc+1),
                                    {0,S*.4,1});
                    Dark.Quad(Point(T,Arc),Lip,EndLip,Point(T-.062/Vanes,Arc+1),{1,0,0});
                }
            }
        }
        // Widened cockpit lip, floor front fences, brake ducts and a rolled
        // edge returning beneath the coke-bottle section.
        if(!bStudioCell)Loft(Shell,{{-.999,S*.235,.615,.048,.065},{-.896,S*.265,.632,.084,.094},
                    {-.807,S*.283,.644,.099,.108},{-.738,S*.296,.647,.096,.110},
                    {-.646,S*.304,.644,.090,.104},{-.519,S*.306,.631,.085,.092},
                    {-.341,S*.302,.613,.078,.085},{-.107,S*.296,.599,.069,.082},
                    {.127,S*.288,.593,.061,.081},{.247,S*.271,.577,.061,.077},
                    {.385,S*.247,.557,.056,.076}},bBlue?nullptr:&Accent,4);
        Loft(Carbon,{{-1.102,S*.694,.086,.032,.013},{-.873,S*.784,.119,.054,.014},
                     {-.601,S*.811,.136,.052,.017},{-.138,S*.834,.112,.031,.015},
                     {.241,S*.851,.099,.018,.019}});
        if(!bRival)FloorFences(Carbon,Pod,S);
        else for (int32 K=0; K<4; ++K)
        {
            const double Y=.483+K*.097;
            Loft(Carbon,{{-.122,S*(Y+.047),.146,.005,.078,.41},{.215,S*(Y+.026),.169,.007,.107,.39},
                         {.437,S*(Y+.016),.149,.006,.078,.43},{.627-K*.047,S*Y,.111,.004,.039,.52}});
        }
        for(int32 K=0;K<5;++K)
            Fairing(Carbon,{.234-K*.076,S*.768,.086},{.182-K*.078,S*.853,.129},.014,.005);
        Tube(bBlue?Fairings:Accent,{-.912,S*.813,.083},{.31,S*.811,.084},.005);
        // Mirror stalks and covers. The reflector retains its original UVs.
        if(bRival)
        {
            Fairing(Carbon,{.071,S*.29,.601},{.254,S*.552,.727},.024,.012);
            Tube(Carbon,{.319,S*.56,.536},{.257,S*.597,.697},.008);
            Loft(Shell,{{.191,S*.569,.726,.104,.045},{.241,S*.569,.725,.107,.044,.64},
                        {.298,S*.569,.725,.093,.033,.55},{.32,S*.569,.724,.067,.016}},&Accent,5);
            Loft(Alloy,{{.184,S*.569,.727,.095,.034},{.192,S*.569,.727,.094,.035}});
        }
        else
        {
            SculptMirror(Shell,Accent,Carbon,Dark,Pod,S);
            MirrorSeat(Alloy,Dark,S);
            MirrorBridge(Shell,Carbon,Accent,Alloy,Dark,Pod,S);
        }
        for (double X : {Rear,Front})
        {
            const bool bForward=X==Front;
            const double Hub=S*Drive.car.setup.track*.5;
            const double Edge=Hub-S*(FTyreSection::fitted(bForward).inner()-.008);
            if(bRival)
            {
                const auto Rig=shsim::coachwork::linkage::corners(Style,bForward,X,S);
                for(int32 I=0;I<Rig.count;++I)
                {
                    const auto& Bar=Rig.arms[I];
                    const FVector Start(Bar.root.x,Bar.root.y,Bar.root.z);
                    const FVector End(X+Bar.joint.x,Hub+Bar.joint.y,.36+Bar.joint.z);
                    if(I==6)Tube(Carbon,Start,End,Bar.width);
                    else Fairing(Carbon,Start,End,Bar.width,Bar.height);
                }
                Tube(Carbon,{X,Edge-S*.049,.36},{X,Hub,.36},.141);
                Tube(Carbon,{X,Edge-S*.014,.231},{X,Edge-S*.014,.455},.029);
                const FRing Brake{X+.144,Edge-S*.021,.383,.029,.074,.57,.017};
                Loft(Carbon,{{X-.007,Edge-S*.024,.374,.037,.082},Brake},nullptr,0,true);
                Duct(Carbon,Carbon,Dark,Brake,.048);
            }
            // The deflector turns with the upright, never with the spinning rim.
            // Simplified opponents retain the part in the static carbon mesh.
            if(bForward && bRival)
            {
                FSurface& Shield=Carbon;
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
            }
            else if(bForward)
            {
                FSurface Moving,Highlight;
                SculptDeflector(Moving,Highlight,Style.number,S);
                auto* Guard=Deflectors[S<0.?0:1].Get();
                Moving.Upload(Guard,0,nullptr,FLinearColor::Black);
                Highlight.Upload(Guard,1,nullptr,FLinearColor::Black);
                Guard->SetRelativeLocationAndRotation(FVector(X,Hub,.36)*100.,FRotator::ZeroRotator);
            }
        }

        for (int32 J=0; J<Wing.blades; ++J)
        {
            auto Edge=[&](int32 K, bool bTrailing)
            {
                const double U=K/28.;
                const auto P=shsim::coachwork::frontFlap(Style,U,J,bTrailing);
                const double Offset=K==28?Wing.flange(P.x)-.001:.972*U;
                return FVector(P.x,S*Offset,P.z);
            };
            if(bRival)
            {
                FSurface& Foil=J==Wing.blades-1 ? Shell : Carbon;
                Blade(Foil,Dark,bBlue?Fairings:Accent,28,Edge,J==0?.008:.005,J==0 || J==3,true);
            }
            else WingSkin::Emit(Carbon,Shell,Accent,Fairings,Variant,J,S);
            if(J>0)for (int32 K:{7,16,24})
            {
                if(bRival)
                {
                    const auto P=Wing.sample(K/28.,J-1,true);
                    Tube(Carbon,{P.x,S*.972*K/28.,P.z},Edge(K,false),.004);
                }
                else
                {
                    const auto Seat=WingSkin::Seat(Variant,J-1,K/28.,WingSkin::Grid::back,S);
                    const auto Toe=WingSkin::Seat(Variant,J,K/28.,0,S);
                    Fairing(Carbon,Seat,Toe,.006,.0028);
                }
            }
        }
        const auto End=Wing.sample(1.,Wing.blades-1,true);
        const auto Start=Wing.sample(1.,0,false);
        const double FenceTop=End.z+.036;
        const int32 FenceIndex=Shell.Indices.Num();
        auto FenceRing=[&](double X,double Z,double Width,double Height,double Round){
            return FRing{X,S*Wing.flange(X),Z,Width,Height,Round,0.,false,true};
        };
        if(!bRival) WingSkin::Plate(Carbon,Shell,Accent,Fairings,Variant,S);
        else Loft(Shell,{FenceRing(End.x-.012,FenceTop-.066,.010,.064,.44),
                FenceRing(End.x+.035,FenceTop-.114,.010,.114,.49),
                FenceRing(2.418,FenceTop-.136,.010,.128,.47),
                FenceRing(2.548,Start.z+.049,.010,.105,.52),
                FenceRing(Start.x+.003,Start.z+.015,.010,.067,.68)},&Accent,4);
        Loft(Carbon,{{End.x-.034,S*.96,.083,.031,.011,.38},{2.471,S*.964,.075,.03,.008,.39},
                     {Start.x,S*.951,.094,.034,.009,.36}});
        Tube(Carbon,{End.x+.061,S*.941,.243},{End.x+.179,S*(Wing.flange(End.x+.179)-.002),.23},.006);
        // Lower endplate return and tapered outwash vane.
        Loft(Carbon,{{End.x+.045,S*.969,.114,.005,.004},
                     {2.429,S*.981,.128,.017,.007},
                     {2.531,S*.984,.152,.014,.007},
                     {2.576,S*.972,.161,.007,.004}});
        if(!bRival)
        {
            EndTurn(Carbon,bBlue?Fairings:Accent,Style,S);
            const FCarPanel Fence(Shell,FenceIndex,S);
            // Screen lettering is clipped to the rounded panel, with
            // mirrored reading order across the car.
            FPanelInk Mark{Fence,bSilver?Carbon:TeamInk,.75};
            TeamWord(Mark,Variant,[&](double T,double V){
                const double X=2.444+S*(.237*(T-.5)+.001*(5.-V));
                return FPrintPoint{X,(bSilver?.250:.269)-(X-2.444)*.25-(bSilver?.00385:.00445)*V};
            },{0.,S,0.});
            const FPanelInk Slash{Fence,bBlue?Fairings:Accent,.70};
            const FPanelInk Line{Fence,bBlue?Accent:Fairings,.76};
            const double TrimDrop=bSilver?.014:0.;
            Slash.Quad({2.360,.199-TrimDrop},{2.372,.214-TrimDrop},{2.551,.166-TrimDrop},{2.523,.162-TrimDrop});
            Line.Quad({2.394,.212-TrimDrop},{2.454,.193-TrimDrop},{2.555,.168-TrimDrop},{2.538,.177-TrimDrop});
        }
        for(int32 K=0;K<Wing.blades;++K)
        {
            const auto P=Wing.sample(1.,K,true);
            RingBolt(Alloy,Carbon,{P.x+.024,S*(Wing.flange(P.x+.024)+.010),P.z-.004},{0,S,0},.006);
        }
        // Distinct transition at each outer flap, with a narrow upper adjuster.
        const double U=bSilver?.414:(bBlue?.535:.462);
        const auto Root=Wing.sample(U,2,false);
        const auto Tip=shsim::coachwork::frontFlap(Style,U,3,true);
        const auto A=bRival?FVector(Root.x,S*.972*U,Root.z):WingSkin::Seat(Variant,2,U,0,S);
        const auto B=bRival?FVector(Tip.x,S*.972*U,Tip.z):WingSkin::Seat(Variant,3,U,WingSkin::Grid::back,S);
        Tube(Carbon,A,B+FVector(0,0,.016),.0065);
        Tube(Alloy,B+FVector(0,-.012,.016),B+FVector(0,.012,.016),.005);
        if(!bRival)
        {
            // Paired cheeks wrap the cross-pin and seat it on the upper flap.
            for(double Offset:{-1.,1.})
            {
                const auto Lip=B+FVector(0.,Offset*.008,0.);
                Carbon.Quad(Lip+FVector(-.004,0,.020),Lip+FVector(.007,0,.020),
                            Lip+FVector(.031,0,-.014),Lip+FVector(-.002,0,-.004),{0,Offset,0});
                RingBolt(Alloy,Carbon,B+FVector(0,Offset*.012,.016),{0,Offset,0},.004);
            }
        }
        // Nose attachment points on the second and third flap.
        const auto FrontPost=Wing.sample(.052,1,false);
        Tube(Carbon,{2.418,S*.044,Nose.height+.024},{FrontPost.x,S*.052,FrontPost.z},.018);
        Tube(Carbon,{2.303,S*.071,Nose.height+.109},{2.405,S*.115,.235},.016);

        // Swept rear wing endplates. Two pillars on SF-24, a central spine
        // below the other two wings. Secondary beam wing below the diffuser.
        const double Top=Tail.height;
        const std::initializer_list<FRing> BladeTip={{-2.601,S*Tail.halfSpan,Top-.097,.011,.087,.44},
                    {-2.547,S*Tail.halfSpan,Top-.164,.012,.161,.39},
                    {-2.401,S*Tail.halfSpan,Top-.209,.014,.197,.43},
                    {-2.246,S*Tail.halfSpan,Top-.261,.011,.137,.43},
                    {-2.131,S*Tail.halfSpan,Top-.322,.009,.062,.41}};
        FSurface& Plate=bSilver?Fairings:Shell;
        const int32 PlateIndex=Plate.Indices.Num();
        Loft(Plate,BladeTip,&Accent,4);
        const FCarPanel TipPanel(Plate,PlateIndex,S);
        FPanelInk Code{TipPanel,bSilver?Shell:(bBlue?Accent:Fairings),1.35};
        ModelCode(Code,Variant,S,Top+.025);
        if(!bRival)
        {
            // Separate the exposed carbon return from the painted band,
            // following each original loft vertex round the swept corner.
            for(int32 K=0;K<4;++K)
            {
                const FVector Out(0,S,0);
                const auto Edge=[&](int32 I,int32 J) {
                    return BladeTip.begin()[I].Point(S>0 ? J : 40-J)+Out*.0008;
                };
                Carbon.Quad(Edge(K,3),Edge(K,4),Edge(K+1,4),Edge(K+1,3),Out);
                const FVector StartTrim=Edge(K,6),EndTrim=Edge(K+1,6);
                const double Width=bSilver?.19:bBlue?.29:.46;
                (bScarlet?Fairings:Accent).Quad(StartTrim,EndTrim,FMath::Lerp(EndTrim,Edge(K+1,7),Width),
                    FMath::Lerp(StartTrim,Edge(K,7),Width),Out);
            }
        }
        Loft(Carbon,{{-2.448,S*Tail.halfSpan,.492,.011,.159,.55},
                     {-2.279,S*Tail.halfSpan,.476,.014,.185,.47},
                     {-2.194,S*.487,.402,.009,.102,.55}});
        for (int32 K=0; K<6; ++K)
            Stop.Box({-2.606,S*Tail.halfSpan,Top-.149+K*.022},{.004,.009,.007});
        for(double X:{-2.476,-2.435,-2.394})
            Tube(Carbon,{X,S*(Tail.halfSpan+.014),Top-.295},
                        {X+.038,S*(Tail.halfSpan+.014),Top-.255},.005);
        for(double Height:{.093,.124,.155})
            RingBolt(Alloy,Carbon,{-2.565,S*(Tail.halfSpan+.014),Top-Height},{0,S,0},.005);
        if (bScarlet)
            Loft(Carbon,{{-2.401,S*.152,.736,.016,.067,.42},
                {-2.304,S*.149,.539,.021,.205,.49},{-1.976,S*.116,.397,.014,.092,.41}});

        HaloRail(Halo,S,bRival?16:56);
        if(!bRival)RailFinish(Halo,HaloLine,HaloInk,Variant,S);
        // Reinforced mounting boss and the two recessed fasteners.
        if(bStudioCell)RailSocket(Halo,Dark,S);
        else
        {
            Loft(Halo,{{-.804,S*.297,.684,.022,.028},{-.752,S*.296,.708,.044,.048},
                       {-.711,S*.297,.704,.039,.035},{-.651,S*.294,.685,.019,.015}});
            if(!bRival)
                for(double X:{-.778,-.725})
                    RingBolt(Halo,Halo,{X,S*.336,.706},{0,S,0},.006);
        }
    }

    if(!bScarlet)
        Loft(Carbon,{{-2.473,0,.658,.026,.097,.52},{-2.351,0,.655,.032,.120,.44},
                     {-2.184,0,.598,.034,.066,.49},{-1.856,0,.354,.052,.104}});
    FSurface FlapFace, FlapCarbon, FlapTrim, FlapInk;
    for (int32 J=0; J<2; ++J)
    {
        auto RearEdge=[&](int32 K,bool bTrailing)
        {
            const double U=K/20.-1.;
            const auto Point=Tail.edge(U,J==0,bTrailing);
            return FVector(Point.x,U*Tail.halfSpan,Point.z);
        };
        if(J==0 && !bRival)
            Blade(FlapFace,FlapCarbon,FlapTrim,40,RearEdge,FTail::skin,true,false);
        else
            Blade(J==0?Shell:Carbon,Carbon,Accent,40,RearEdge,FTail::skin,J==0,bRival);
        // Leave a real passage for the exhaust rather than cutting straight
        // across the bore. Both exposed inboard ribs have closed ends.
        for(double S:{-1.,1.})
        {
            auto BeamEdge=[&](int32 K,bool bTrailing)
            {
                const double Y=FMath::Lerp(shsim::coachwork::ExhaustLip::cut,.537,K/10.);
                const double U=Y/.537;
                return FVector(-2.446+.156*J+(bTrailing?0.:.176),S*Y,
                    .473-.087*J+.033*U*U-(bTrailing?0.:.095));
            };
            Blade(Carbon,Dark,Accent,10,BeamEdge,.005,false,bRival,-S);
        }
    }
    // The rear element leading edge is reinforced where each endplate meets
    // the foil, and the spar carries a short, high-contrast race stripe.
    for(double S:{-1.,1.})
    {
        const double Y=S*Tail.halfSpan;
        Loft(Carbon,{{-2.472,Y-S*.025,Tail.height-.186,.017,.069,.51},
                     {-2.329,Y-S*.023,Tail.height-.229,.021,.078,.57},
                     {-2.242,Y-S*.026,Tail.height-.294,.028,.048,.59}});
    }
    // Fixed actuator housing and hinge pins, with the clevis on the moving leaf.
    const auto Base=RamRoot(Tail), Eye=RamEye(Tail,0.);
    Loft(Carbon,{{Base.X-.053,0,Base.Z-.035,.019,.055},
                 {Base.X,0,Base.Z-.051,.026,.068},
                 {Base.X+.058,0,Base.Z-.084,.019,.042}});
    for(double S:{-1.,1.})
    {
        Tube(Alloy,{FTail::pivotX,S*(Tail.halfSpan-.015),Tail.height},
                   {FTail::pivotX,S*(Tail.halfSpan+.018),Tail.height},.009);
        if(!bRival)
            RingBolt(Alloy,Carbon,{FTail::pivotX,S*(Tail.halfSpan+.018),Tail.height},{0,S,0},.007);
        Carbon.Box({FTail::pivotX,S*Tail.halfSpan,Tail.height-.014},{.018,.012,.021});
        (bRival?Carbon:FlapCarbon).Box(Eye+FVector(0,S*.012,-.012),{.011,.004,.019});
    }
    Tube(bRival?Accent:FlapTrim,Eye-FVector(0,.018,0),Eye+FVector(0,.018,0),.0065);
    if(bRival) Tube(Alloy,Base,Eye,.006);

    Loft(Carbon,{{-2.269,0,.363,.511,.029,.37},{-2.163,0,.289,.514,.017,.35},
                 {-2.032,0,.206,.504,.039,.37}});
    for (int32 J=-4; J<=4; ++J)
        Loft(Carbon,{{-2.266,J*.121,.209,.006,.135,.36},{-2.148,J*.118,.151,.008,.094,.37},
                     {-1.967,J*.114,.086,.008,.039,.44}});
    Dark.Box({-2.278,0,.261},{.045,.061,.086});
    for(int32 I=-2; I<=2; ++I)
        for(int32 J=-1; J<=1; ++J)
            Stop.Box({-2.326,.032*J,.26+.028*I},{.004,.013,.011});
    TailPipe(Alloy,Dark,bRival);

    if(bStudioCell)HaloPillar(Halo,Dark);
    else Tube(Halo,{.163,0,.922},{.204,0,.587},.025);
    DriverFit(Dark,HelmetSeal,HelmetInk,Helmet,bRival);
    if(!bRival)for(double Side:{-1.,1.})
    {
        HeadBolster(Dark,Carbon,Accent,Alloy,Style,Side);
        FloorScroll(Carbon,bBlue?Fairings:Accent,Alloy,Style,Side);
    }
    DriverHelmet(Variant,Helmet,Visor,HelmetInk,HelmetSeal,bRival);

    // The editable Principled slots on each Blender mould are the source
    // for both the parked and animated body panels.
    const auto& Swatch=shsim::coachwork::studio::Palette[Variant];
    const auto& Enamel=Swatch[0];
    const auto& Keyline=Swatch[1];
    const auto& Flash=Swatch[2];
    auto Tint=[](const shsim::coachwork::studio::Finish& F){
        return FLinearColor(F.r,F.g,F.b);
    };
    Shell.Upload(Body,0,CoachPaint,Tint(Enamel),0.f,Enamel.rough,Enamel.metal);
    Carbon.Upload(Body,1,CoachPaint,{.018f,.021f,.025f},1.f,.383f,0.f);
    if(!bRival)
    {
        for(const auto& Guard:Deflectors)Guard->SetMaterial(0,Body->GetMaterial(1));
        Linkage=MakeShared<FShanghaiLinkage>();
        Linkage->Build(Wishbones,Style,Front,Rear,Drive.car.setup.track);
        Wishbones->SetMaterial(0,Body->GetMaterial(1));
    }
    Accent.Upload(Body,2,CoachPaint,Tint(Keyline),0.f,Keyline.rough,Keyline.metal);
    if(!bRival)for(const auto& Guard:Deflectors)Guard->SetMaterial(1,Body->GetMaterial(2));
    Alloy.Upload(Body,3,CoachPaint,{.447f,.469f,.502f},2.f,.267f,.93f);
    Dark.Upload(Body,4,Paint,{.004f,.005f,.008f},0.f,.54f,.06f);
    Helmet.Upload(Body,5,Paint,Variant==0 ? FLinearColor(1.f,.62f,.012f) : FLinearColor(.86f,.89f,.92f));
    const FLinearColor LensTint[]={{.018f,.055f,.118f},{.018f,.094f,.076f},{.144f,.058f,.008f}};
    Visor.Upload(Body,6,Paint,LensTint[Variant],0.f,.12f,.72f);
    HelmetInk.Upload(Body,13,Paint,Tint(bBlue?Flash:(bSilver?Keyline:Enamel)),0.f,.24f,.17f);
    HelmetSeal.Upload(Body,14,Paint,{.008f,.009f,.013f},0.f,.66f,.03f);
    const FLinearColor RailTone[]={{.009f,.016f,.042f},{.014f,.018f,.021f},{.061f,.008f,.011f}};
    Halo.Upload(Body,7,CoachPaint,RailTone[Variant],1.f,.399f,0.f);
    Fairings.Upload(Body,9,CoachPaint,Tint(Flash),0.f,Flash.rough,Flash.metal);
    White.Upload(Body,10,CoachPaint,bSilver?FLinearColor(.882f,.011f,.052f):FLinearColor(.951f,.964f,.988f),0.f,.39f,.11f);
    Stop.Upload(Body,11,Paint,{2.85f,.003f,.002f},0.f,.18f,.23f);
    RearLettering(bRival?TeamInk:FlapInk,Tail,Variant);
    const auto InkColour=bSilver?FLinearColor(.72f,.92f,.91f):FLinearColor(.97f,.97f,.96f);
    TeamInk.Upload(Body,12,CoachPaint,InkColour,0.f,.34f,0.f);
    if(bRival) ShanghaiFinish::Apply(Body,Variant,static_cast<float>(Drive.wetness));
    if(!bRival)
    {
        HaloLine.Upload(Body,18,CoachPaint,Tint(Keyline),0.f,Keyline.rough,Keyline.metal);
        HaloInk.Upload(Body,19,CoachPaint,InkColour,0.f,.34f,0.f);
        // Wing pivot in vehicle space. All paint passes, wear strip and lettering
        // move as one rigid component with no per-frame mesh generation.
        const FVector Pivot=FVector(FTail::pivotX,0.,Tail.height)*100.;
        for(FSurface* Layer:{&FlapFace,&FlapCarbon,&FlapTrim,&FlapInk})
            for(auto& Point:Layer->Positions) Point-=Pivot;
        FlapFace.Upload(RearFlap,0,CoachPaint,Tint(Enamel),0.f,Enamel.rough,Enamel.metal);
        FlapCarbon.Upload(RearFlap,1,CoachPaint,{.018f,.021f,.025f},1.f,.383f,0.f);
        FlapTrim.Upload(RearFlap,2,CoachPaint,Tint(Keyline),0.f,Keyline.rough,Keyline.metal);
        FlapInk.Upload(RearFlap,3,CoachPaint,InkColour,0.f,.34f,0.f);
        RearFlap->SetRelativeLocationAndRotation(Pivot,FRotator::ZeroRotator);
        FSurface Ram;
        Tube(Ram,{0,0,0},{.2,0,0},.006);
        Tube(Ram,{0,0,0},{.09,0,0},.011);
        Ram.Upload(FlapRam,0,Paint,{.32f,.331f,.39f},0.f,.22f,.80f);
        FlapPosition=0.;
        FlapClock=Drive.run.clock;
    }

    // Separate viewpoints are offset by the distance between mirror housings.
    // Each lens looks slightly outboard. Flip the feed once on the glass.
    if(!bRival) for (double Side : {-1.,1.})
    {
        TArray<FVector> GlassPoints, GlassNormals;
        TArray<FVector2D> GlassUV;
        TArray<int32> GlassTriangles;
        for (int32 I=0; I<24; ++I)
        {
            const double T=I*UE_DOUBLE_PI/12.;
            const double Y=FMath::Sin(T), Z=FMath::Cos(T);
            GlassPoints.Emplace(18.22,Side*56.9+9.15*Y,72.7+3.22*Z);
            GlassNormals.Emplace(-1,0,0);
            GlassUV.Emplace(.5-Y*.49,.50-Z*.49);
        }
        for(int32 K=1; K<23; ++K)
            GlassTriangles.Append({0,K+1,K});
        const int32 GlassSlot=Side<0.?8:32;
        Body->CreateMeshSection_LinearColor(GlassSlot,GlassPoints,GlassTriangles,GlassNormals,GlassUV,
            TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false);
        auto* Reflector=UMaterialInstanceDynamic::Create(MirrorPaint,Body);
        Reflector->SetTextureParameterValue(TEXT("ViewFeed"),Side<0.?RearFeed.Get():RightMirrorFeed.Get());
        Body->SetMaterial(GlassSlot,Reflector);
    }

    // Section 3 remains the dynamically recoloured tyre mark.
    for (int32 Index=0; Index<Wheels.Num(); ++Index)
    {
        auto* Wheel=Wheels[Index].Get();
        const bool bFront=Index<2;
        const double Lateral=Drive.car.setup.track*(Index%2==0 ? -.5 : .5);
        Wheel->SetRelativeLocation(FVector(bFront?Front:Rear,Lateral,.36)*100.);
        const double Side=Lateral>0.?1.:-1.;
        BuildWheel(Wheel,Paint,bFront,Style,Variant,Side,bRival);
        if(!bRival)
        {
            Casings[Index].Build(Wheel,Paint,Index);
            BuildBrakes(Calipers[Index],Rotors[Index],Paint,bFront,Side,Variant);
        }
    }
    ShownCompound=INDEX_NONE;
}

void AShanghaiCar::HardwareClay(bool bEnabled)
{
    if(bEnabled)HardwarePaint.Reset();
    int32 Next=0;
    auto Apply=[&](UProceduralMeshComponent* Part)
    {
        for(int32 J=0;J<Part->GetNumSections();++J)
        {
            if(bEnabled)
            {
                HardwarePaint.Add(Part->GetMaterial(J));
                Part->SetMaterial(J,ClayPaint);
            }
            else Part->SetMaterial(J,HardwarePaint[Next++]);
        }
    };
    Apply(RearFlap);
    Apply(FlapRam);
    for(int32 I=0;I<4;++I){Apply(Calipers[I]);Apply(Rotors[I]);}
    if(!bEnabled)HardwarePaint.Reset();
}

void AShanghaiCar::UpdateAeroHardware()
{
    using namespace ShanghaiCoachwork;
    const auto& Tail=shsim::coachwork::profiles[Drive.paint].tail;
    const auto& Car=Drive.car;
    const double Delta=Drive.run.clock-FlapClock;
    FlapClock=Drive.run.clock;
    FlapPosition=(bGarage || FlapClock<=0. || Drive.run.servicing()) ? 0. :
        shsim::coachwork::flapTravel(FlapPosition,Delta,Car.drsOpen);
    RearFlap->SetRelativeRotation(FRotator(Tail.angle*FlapPosition,0.,0.));
    const auto Root=RamRoot(Tail), Stroke=RamEye(Tail,FlapPosition)-Root;
    FlapRam->SetRelativeLocationAndRotation(Root*100.,Stroke.Rotation());
    FlapRam->SetRelativeScale3D({Stroke.Size()/.2,1.,1.});
    for(int32 I=0;I<4;++I)
    {
        if(!bClay)
        {
            const float Heat=static_cast<float>(FMath::SmoothStep(530.,1050.,Car.wheels[I].brakeTemp));
            if(auto* Disc=Cast<UMaterialInstanceDynamic>(Rotors[I]->GetMaterial(0)))
                Disc->SetVectorParameterValue(TEXT("Color"),FLinearColor(.072f+2.4f*Heat,
                    .069f+.242f*Heat*Heat,.066f-.046f*Heat,1.f));
        }
    }
}
