// Inside ShanghaiCoachwork. All detail is batched into existing car sections.
using FAeroLip=shsim::coachwork::AeroLip;
using FCover=shsim::coachwork::WheelCover;

// Curved upper blade on the RB20 and projecting W15 / SF-24 lower lip.
// Outer and return skins share the exact rolled edge.
void Brow(FSurface& Shell,FSurface& Carbon,const BodyProfile& Style,double S)
{
    auto At=[&](int32 K,int32 J){
        const auto P=FAeroLip::sample(Style,K*2./FAeroLip::span-1.,J);
        return FVector(P.x,S*P.y,P.z);
    };
    auto Normal=[&](int32 K,int32 J){
        const auto Span=At(K+1,J)-At(K-1,J);
        const auto Chord=At(K,FMath::Min(J+1,FAeroLip::sections))-At(K,FMath::Max(0,J-1));
        return FVector::CrossProduct(Chord,Span).GetSafeNormal(1.e-19)*S;
    };
    for(int32 K=0;K<FAeroLip::span;++K)for(int32 J=0;J<FAeroLip::sections;++J)
    {
        auto& Skin=J<5?Shell:Carbon;
        const int32 Next=S>0?K+1:K, Prev=S>0?K:K+1;
        const FVector A=At(Prev,J),B=At(Next,J),C=At(Next,J+1),D=At(Prev,J+1);
        Skin.Quad(A,B,C,D,FVector::CrossProduct(D-A,B-A));
        const int32 I=Skin.Positions.Num()-4;
        Skin.Normals[I]=Normal(Prev,J); Skin.Normals[I+1]=Normal(Next,J);
        Skin.Normals[I+2]=Normal(Next,J+1); Skin.Normals[I+3]=Normal(Prev,J+1);
    }
    for(int32 K:{0,FAeroLip::span})
    {
        const auto Center=(At(K,1)+At(K,7))*.5;
        const FVector Out(0,K==0?-S:S,0);
        for(int32 J=0;J<8;J+=2)
            Shell.Quad(Center,At(K,J),At(K,J+1),At(K,J+2),Out);
        Shell.Quad(Center,At(K,8),(At(K,8)+At(K,0))*.5,At(K,0),Out);
    }
}

// A shallow matrix behind the duct throat, and tapered side faces at
// each return vane. Keep the outward-facing openings unobstructed.
void HeatExchanger(FSurface& Edge,FSurface& Dark,const FRing& Inlet,int32 Count)
{
    for(int32 J=0;J<Count;++J)
    {
        const double U=(double(J)/(Count-1)-.5)*1.43;
        const double H=Inlet.Height*(.63-.25*U*U);
        const FVector Base(Inlet.X-.055,Inlet.Y+U*Inlet.Width,Inlet.Z);
        const FVector A=Base+FVector(0,-.0013,-H),B=Base+FVector(0,.0013,-H);
        const FVector V(0.,0.,2.*H),D(-.026,-U*.013,0.);
        Edge.Quad(A,B,B+V,A+V,{1,0,0});
        Dark.Quad(A,A+V,A+V+D,A+D,{0,-1,0});
        Dark.Quad(B,B+V,B+V+D,B+D,{0,1,0});
    }
    for(int32 Row=-2;Row<=2;++Row)
    {
        const FVector A(Inlet.X-.083,Inlet.Y-Inlet.Width*.724,Inlet.Z+Inlet.Height*.168*Row);
        const FVector B=A+FVector(0,Inlet.Width*1.448,0),H(0,0,.0019);
        Edge.Quad(A,B,B+H,A+H,{1,0,0});
    }
}

// Replace the painted flat centre and pinwheel by a recessed bore, turned
// collar, relieved splines and formed cover ribs following the sloping disc.
void WheelFace(FSurface& Alloy,FSurface& Carbon,FSurface& Marking,double Width,double S,
               const BodyProfile& Style)
{
    const FVector Axis(0,S,0);
    auto At=[&](double A,double R,double Depth){
        return FVector(R*FMath::Cos(A),S*(Width+Depth),R*FMath::Sin(A));
    };
    for(int32 J=0;J<FCover::steps;++J)
    {
        const double A=J*2.*UE_DOUBLE_PI/FCover::steps,B=(J+1)*2.*UE_DOUBLE_PI/FCover::steps;
        const double P=FCover::radius(J),Q=FCover::radius(J+1);
        const auto Direction=FVector(FMath::Cos(A),0,FMath::Sin(A));
        auto Strip=[&](FSurface& Skin,double R,double T,double H,double U,double V,double Z,FVector N){
            Skin.Quad(At(A,R,H),At(B,T,H),At(B,V,Z),At(A,U,Z),N);
        };
        Strip(Alloy,P,Q,-.014,P,Q,.0048,Direction);
        Strip(Alloy,P,Q,.0048,P-.002,Q-.002,FCover::height,Axis);
        Strip(Alloy,P-.002,Q-.002,FCover::height,.018,.018,FCover::height,Axis);
        Strip(Carbon,.018,.018,FCover::height,.014,.014,.004,Axis);
        Strip(Alloy,.014,.014,.004,.014,.014,-.009,-Direction);
        Strip(Carbon,.014,.014,-.009,.003,.003,-.009,Axis);
        Strip(Alloy,.061,.061,-.009,.056,.056,-.004,Axis);
        Strip(Carbon,.056,.056,-.004,.049,.049,-.004,Axis);
        Strip(Alloy,.049,.049,-.004,.043,.043,-.008,Axis);
        Strip(Carbon,.043,.043,-.008,.029,.029,-.014,Axis);
        if(J%8==0) RingBolt(Alloy,Carbon,At(A,.076,-.016),Axis,.0051);
        if(J%4==2) Strip(Alloy,.055,.055,-.0036,.051,.051,-.0036,Axis);
        if(J==2 || J==3)
            Strip(Marking,.026,.026,FCover::height+FCover::paint,.018,.018,FCover::height+FCover::paint,Axis);
    }
    for(int32 I=0;I<Style.vents;++I)
    {
        const double Origin=2.*UE_DOUBLE_PI*I/Style.vents;
        auto P=[&](double T,double V,double Height){
            const double Start=Style.number==44?.121:Style.number==1?.146:.154;
            const double Sweep=Style.number==44?.196:Style.number==1?.131:.069;
            const double R=Start+(.195-Start)*T,A=Origin+S*(Sweep*T+V*(.021+.028*T));
            return At(A,R,FCover::face(R)+Height);
        };
        for(int32 K=0;K<3;++K)
        {
            const double A=K/3.,B=(K+1)/3.;
            Alloy.Quad(P(A,-1,.0005),P(B,-1,.0005),P(B,-.45,.003),P(A,-.45,.003),Axis);
            Carbon.Quad(P(A,-.45,.003),P(B,-.45,.003),P(B,1,.0008),P(A,1,.0008),Axis);
        }
    }
}

// Follow the projected shoulder contour, close both cheeks of each raised
// blade and darken its actual throat. No floating rectangular cards.
void Extractors(FSurface& Shell,FSurface& Carbon,FSurface& Dark,const FPod& Pod,
                double Side,int32 Count)
{
    constexpr int32 Spans=6;
    for(int32 K=0;K<Count;++K)
    {
        const double T=K/double(Count-1);
        auto P=[&](int32 N,double Offset,double Lift){
            const double U=N/double(Spans);
            const double Pitch=8./Count;
            const double Station=3.20+2.40*T-(Count==8?.21:Count==10?.115:.254)*U+Pitch*Offset;
            const double Arc=.46+U*(3.29+.85*T);
            const double Edge=1.-.69*FMath::Square(2.*U-1.);
            return PodAt(Pod,Station,Arc,Side,.0024)+FVector(0,0,Lift*Edge);
        };
        const FVector Up(0.,Side*.21,1.);
        for(int32 N=0;N<Spans;++N)
        {
            const auto A=P(N,.052,.014),B=P(N+1,.052,.014);
            Dark.Quad(P(N,-.097,0),P(N+1,-.097,0),P(N+1,.142,0),P(N,.142,0),Up);
            Carbon.Quad(P(N,-.056,0),P(N+1,-.056,0),B,A,{-1.,0.,1.});
            Shell.Quad(A,B,P(N+1,.153,0),P(N,.153,0),{1.,0.,1.});
            Carbon.Quad(A,B,P(N+1,.056,.011),P(N,.056,.011),{-1.,0.,0.});
        }
        for(int32 N:{0,Spans})
            Carbon.Quad(P(N,-.056,0),P(N,.052,.014),P(N,.153,0),P(N,.049,0),{0,N==0?-Side:Side,0});
    }
}
