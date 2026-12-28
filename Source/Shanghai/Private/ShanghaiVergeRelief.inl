// In the graded corridor every width and height on the driving side is
// sampled from the original verge. Only the ground behind the wall is graded.
namespace ShanghaiVergeRelief
{
    constexpr double Start=282.,End=5181.;
    bool Active(double S){return shsim::sward::active(S);}
    bool Active(double S,int Side){return shsim::sward::active(S,Side);}
    double Gain(double S)
    {
        return FMath::SmoothStep(Start,Start+22.,S)*(1.-FMath::SmoothStep(End-27.,End,S));
    }
    // Offsets are local metres. Use separate scales for machine-cut turf,
    // eroded soil and the dry strip at the foot of the retaining wall.
    struct FEdge
    {
        double Bare,Width,Dry,Scar;
    };
    FEdge Edge(double S,int32 Side)
    {
        const double A=S+Side*61.3;
        const double M=.5+.24*FMath::Sin(A*.229)+.17*FMath::Sin(A*.743)
                       +.088*FMath::Cos(A*1.842);
        const double N=.5+.27*FMath::Cos(A*.069)+.15*FMath::Sin(A*.401)
                       +.077*FMath::Cos(A*1.261);
        const double F=Gain(S);
        return {F*(.34+.61*M),shsim::sward::toeWidth(S,Side),F*(.18+.55*N),F*(.036+.173*N)};
    }

    // Patch.Sample keeps the corner positions of each existing road chord.
    // The old ten-metre line is retained: crossfall stops at that line.
    // No decal, extra collision layer or projected shadow above the road.
    void Sward(const shsim::Circuit& Circuit,FSurface& Grass,FTrackLayers& Layers,const PavingDetail::FPatch& Patch,
               int32 S,int32 Step,int32 Side,bool Inner,bool AfterKerb)
    {
        const auto L=Edge(S,Side),R=Edge(S+Step,Side);
        auto Cross=[&](const FEdge& E,double T,int32 I)
        {
            const FVector A=T==0.?Patch.A:Patch.D,B=T==0.?Patch.B:Patch.C;
            const double W=(B-A).Size();
            const double Toe=E.Width/W;
            FVector Q=Patch.Sample(T,shsim::sward::fraction(Toe,I,Inner,AfterKerb));
            if(!Inner && I>0)
            {
                // At the inside hairpin the wall chord is a poor estimate
                // of the station under the wheel. Preserve its XY seam but
                // obtain the turf elevation from the same projection as tyres.
                shsim::sward::reproject(Circuit,Q);
            }
            return Q;
        };
        auto Soil=[&](const FEdge& E,int32 I)
        {
            const double Narrow[]={E.Bare,.64*E.Bare,E.Scar};
            const double Run[]={E.Bare,.47*E.Bare,.21*E.Scar,.45*E.Dry,E.Dry};
            const double Wide[]={E.Scar,.21*E.Scar,.45*E.Dry,E.Dry};
            return float(Inner?Narrow[I]:AfterKerb?Run[I]:Wide[I]);
        };
        const int32 N=Inner?2:AfterKerb?4:3;
        for(int32 I=0;I<N;++I)
        {
            const FVector A=Cross(L,0.,I),B=Cross(L,0.,I+1);
            const FVector C=Cross(R,1.,I+1),D=Cross(R,1.,I);
            const int32 First=Grass.Positions.Num();
            Grass.Quad(A,B,C,D,FVector::UpVector);
            // FSurface may reverse B/D to keep the face clockwise in UE.
            const bool Flip=(Grass.Positions[First+1]-D*100.).Size()<.001;
            Layers.Soil.push_back({First,{Soil(L,I),Flip?Soil(R,I):Soil(L,I+1),
                                         Soil(R,I+1),Flip?Soil(L,I+1):Soil(R,I)}});
        }
    }

    // Use shallow drainage depressions and lower ridges within the existing
    // runout. Do not lift the original retaining-wall contact or valley floor.
    double Apron(double S,double D,double Side)
    {
        if(!Active(S) || D<=19.24 || D>50.)return 0.;
        const double U=S+Side*47.9;
        const double Fold=.35*FMath::Sin(U*.098+D*.26)+.132*FMath::Sin(U*.211-D*.313)
                         +.072*FMath::Cos(U*.321+D*.5);
        return Gain(S)*(D<26.?-.12+.21*Fold:D<33.?.15+.73*Fold:.29+Fold);
    }
    // The back slope of a hairpin faces a second road. Compress its last
    // metres into a shallow toe behind that wall, instead of chopping the
    // mesh along a cell boundary and exposing the underside of the bank.
    FVector Setback(const shsim::Circuit& Circuit,FVector V,double Station)
    {
        const auto Other=Circuit.project(V.X,V.Y);
        const double D=std::abs(Other.offset);
        if(D>=26. || std::abs(Station-Other.s)<12. || !Active(Other.s))return V;
        // The infield broad phase already rejects cells inside 17.5 m.
        // A monotonic quadratic keeps shared corners coincident and leaves
        // room for the three-metre chord to bow inward between vertices.
        const double Gap=std::max(0.,24.-D);
        const double Out=D+Gap*Gap/18.;
        const double Offset=Other.offset<0.?-Out:Out;
        const auto P=At(Circuit.at(Other.s),Offset,0.);
        const double Rise=Out-19.1;
        const double Ceiling=P.Z-.28+.075*Rise*Rise;
        const double Lower=std::max(0.,V.Z-Ceiling)*(1.-FMath::SmoothStep(24.,26.,D));
        return {Gap>0.?P.X:V.X,Gap>0.?P.Y:V.Y,V.Z-Lower};
    }
    // Place the crest via two slowly varying cross-sections instead of a
    // uniform ramp. Ends close at the same wall and terrain heights as before.
    void Berm(const shsim::Circuit& Circuit,FSurface& Grass,FSurface& Turf,
              int32 S,int32 StartS,int32 StopS,int32 Side)
    {
        constexpr double Depth[]={19.,23.,28.,34.,39.,46.,53.,59.,63.,67.};
        constexpr double Height[]={-.24,-.11,.25,1.31,2.61,4.36,5.21,5.6,2.22,0.};
        const auto A=Circuit.at(S),B=Circuit.at(S+6.);
        auto Point=[&](const shsim::TrackPoint& P,int32 I)
        {
            const double D=Depth[I],U=P.station;
            FVector V=At(P,D*Side,0.);
            const double Fold=.384*FMath::Sin(U*.064+D*.251)+.211*FMath::Cos(U*.121-D*.16)
                             +.095*FMath::Cos(U*.292+D*.52);
            const double Wiggle=I==0?0.:I<3?.19*Fold:Fold;
            const double Envelope=FMath::Sin(UE_DOUBLE_PI*(U-StartS)/(StopS-StartS));
            const double Scale=StartS==294?1.:.79+.11*FMath::Sin(StartS*.019+U*.013);
            V.Z=I==9?-7.1:V.Z+Envelope*(Height[I]*Scale+Wiggle);
            return V;
        };
        FVector L=Point(A,0),R=Point(B,0);
        for(int32 I=1;I<=9;++I)
        {
            // Five spans on the distant banks. The denser first sector
            // retains four additional contours across the cutting.
            if(StartS!=294 && (I==1 || I==3 || I==4 || I==6))continue;
            const FVector NextL=Point(A,I),NextR=Point(B,I);
            auto& Skin=I==1 || (I>=4 && I<=7)?Grass:Turf;
            Skin.Quad(L,NextL,NextR,R,FVector::UpVector);
            L=NextL;R=NextR;
        }
    }
}
