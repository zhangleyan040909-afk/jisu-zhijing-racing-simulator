// Inside ShanghaiCoachwork. Contours share their vertices and normals even at
// a change in colour. World translation and actuator rotation remain external.
void NoseSkin(const BodyProfile& Style,FSurface& Shell,FSurface& Carbon,
              FSurface& Accent,FSurface& Secondary,FSurface& Metal)
{
    using FBridge=shsim::coachwork::NoseLoft;
    const FBridge Bridge(Style);
    const bool Blue=Style.number==1, Silver=Style.number==44;
    constexpr int32 Last=FBridge::count-1;
    auto Section=[&](int32 K){
        const auto& R=Bridge.rings[K];
        return FRing{R.x,0.,R.z,R.width,R.height,R.round};
    };
    using FRail=std::array<FVector,40>;
    std::array<FRail,Last+1> Surface,Normals;
    for(int32 K=0;K<=Last;++K)
        for(int32 J=0;J<40;++J)
            Surface[K][J]=Section(K).Point(J);
    for(int32 K=0;K<=Last;++K)
        for(int32 J=0;J<40;++J)
        {
            const FVector Across=Surface[K][(J+1)%40]-Surface[K][(J+39)%40];
            const FVector Longitudinal=Surface[K==Last?K:K+1][J]-Surface[K?K-1:0][J];
            Normals[K][J]=FVector::CrossProduct(Longitudinal,Across).GetSafeNormal(1.e-18);
        }
    const ShanghaiPanel::FChart Chart(Shell.Layout.Enabled,Last+1,40,Surface);
    for(int32 K=0;K<Last;++K)
        for(int32 J=0;J<40;++J)
        {
            const int32 Next=(J+1)%40;
            const int32 Band=J<20?J:39-J;
            // Broad yellow tip on RB20, silver keel and teal return on W15,
            // twin shoulder pinstripes and carbon along the lower Ferrari nose.
            FSurface* Sheet=&Shell;
            if(Blue) {
                if(K>=10)Sheet=&Accent;
                if(K==9 || (K<9 && Band==6))Sheet=&Secondary;
                if(K<9 && Band==7)Sheet=&Accent;
            } else if(Silver) {
                if(Band>10 && K<25)Sheet=&Carbon;
                if((Band==9 || Band==10) && K<25)Sheet=&Accent;
                if(K==9 && Band<=8)Sheet=&Carbon;
            } else {
                if(Band>12 && K<21)Sheet=&Carbon;
                if(K<18 && Band==3)Sheet=&Accent;
                if(K<18 && Band==4)Sheet=&Secondary;
            }
            const auto A=Surface[K][J],B=Surface[K][Next],C=Surface[K+1][Next],D=Surface[K+1][J];
            Sheet->Quad(A,B,C,D,FVector::CrossProduct(D-A,B-A));
            Chart.Record(*Sheet,K,J,Next);
            const int32 N=Sheet->Normals.Num()-4;
            Sheet->Normals[N]=Normals[K][J];Sheet->Normals[N+1]=Normals[K][Next];
            Sheet->Normals[N+2]=Normals[K+1][Next];Sheet->Normals[N+3]=Normals[K+1][J];
        }
    const auto End=Section(Last);
    for(int32 J=0;J<40;J+=2)
        (Blue?Accent:Shell).Quad({End.X,0,End.Z},Surface[Last][J],Surface[Last][J+1],
                                 Surface[Last][(J+2)%40],{1,0,0});
    for(double Side:{-1.,1.})
    {
        // Paired pitot fairings and a line of countersunk attachment heads.
        const auto Joint=Section(6);
        const FVector Anchor=Curve(Joint,8.,Side,.001);
        Loft(Carbon,{{Anchor.X-.081,Anchor.Y,Anchor.Z,.004,.006},
            {Anchor.X,Anchor.Y+Side*.011,Anchor.Z,.014,.012},
            {Anchor.X+.064,Anchor.Y+Side*.027,Anchor.Z,.018,.015},
            {Anchor.X+.109,Anchor.Y+Side*.029,Anchor.Z,.012,.012}});
        Tube(Metal,Anchor+FVector(.109,Side*.029,0),Anchor+FVector(.117,Side*.029,0),.008);
        for(int32 K:{5,11,16})
            RingBolt(Metal,Carbon,Curve(Section(K),9.,Side,.0014),{0,Side,0},.0051);
    }
}

void HaloRail(FSurface& Halo,double Side,int32 Count)
{
    // A smooth bent tube. The section frames meet on the centre plane at the
    // leading post, so the two halves have neither end cuts nor visible joints.
    auto AxisPoint=[&](double T){
        const auto P=shsim::coachwork::HaloPoint::at(T);
        return FVector(P.x,P.y*Side,P.z);
    };
    constexpr int32 Radial=16;
    using FLoop=std::array<FVector,Radial>;
    FLoop Previous,Before;
    for(int32 K=0;K<=Count;++K)
    {
        const double T=double(K)/Count;
        const FVector Center=AxisPoint(T);
        const FVector Axis=(K==Count ? FVector(0,-Side,0) :
            AxisPoint(T+.0001)-AxisPoint(T-.0001)).GetSafeNormal(1.e-18);
        const FVector U=FVector::CrossProduct(Axis,FVector(-.86,0,.5)).GetSafeNormal();
        const FVector V=FVector::CrossProduct(Axis,U);
        FLoop Current,Normals;
        const double Radius=.0285+.011*std::pow(1.-T,16)+.003*std::pow(T,10);
        for(int32 J=0;J<Radial;++J)
        {
            const double Phi=2.*UE_DOUBLE_PI*J/Radial;
            Normals[J]=U*FMath::Cos(Phi)+V*FMath::Sin(Phi);
            Current[J]=Center+Normals[J]*Radius;
        }
        if(K>0)for(int32 J=0;J<Radial;++J)
        {
            const int32 L=(J+1)%Radial;
            Halo.Quad(Previous[J],Current[J],Current[L],Previous[L],Before[J]+Normals[J]);
            const int32 N=Halo.Normals.Num()-4;
            Halo.Normals[N]=Before[J]; Halo.Normals[N+1]=Normals[J];
            Halo.Normals[N+2]=Normals[L]; Halo.Normals[N+3]=Before[L];
        }
        Previous=Current; Before=Normals;
    }
}

// Lettering is drawn as arcs on a tyre blank. Both the strokes and stripe
// occupy the same compound-dependent section. No baked images or wheel logos.
void Sidewall(FSurface& Mark,FSurface& Shoulder,double Width,double Side)
{
    const FVector Normal(0,Side,0);
    for(double Angle:{UE_DOUBLE_PI*.5,-UE_DOUBLE_PI*.5})
    {
        auto Arc=[&](double X,double Y){
            // A subtle forward rake follows the direction of the stamp. The
            // shoulder radius is 321 mm and both bands clear the letter tops.
            const double T=Angle+Side*(18.-X-.22*(3.5-Y))*.032;
            return FVector(FMath::Cos(T)*(.306-.0056*Y),Side*(Width+.00135),
                           FMath::Sin(T)*(.306-.0056*Y));
        };
        auto Stroke=[&](double A,double B,double C,double D){
            const int32 N=FMath::Max(1,FMath::CeilToInt((C-A)/2.));
            for(int32 K=0;K<N;++K)
            {
                const double L=A+(C-A)*K/N, R=A+(C-A)*(K+1)/N;
                Mark.Quad(Arc(L,B),Arc(R,B),Arc(R,D),Arc(L,D),Normal);
            }
        };
        // Custom SH / 18 stamp. The sloped corners and counters are
        // constructed on the curved land, with a separate witness scale.
        auto Corner=[&](double X,double Y,double U,double V){
            const auto A=Arc(X+.50*U,Y);
            const auto B=Arc(X+.50*U,Y+V);
            Mark.Quad(Arc(X,Y+V),Arc(X,Y+.62*V),A,B,Normal);
            Mark.Quad(A,Arc(X+U,Y),Arc(X+U,Y+V),B,Normal);
        };
        for(int32 J=0;J<3;++J)
        {
            const double X=.1+3.1*J;
            Mark.Quad(Arc(X,6.85),Arc(X+.75+J*.36,6.85),Arc(X+2.36+J*.36,.15),Arc(X+1.61,.15),Normal);
        }
        Stroke(13.,0.,18.,1.38);Corner(11.8,0.,1.2,1.38);
        Stroke(11.8,1.38,13.,2.79);Stroke(13.,2.79,16.8,4.18);
        Corner(11.8,4.18,1.2,-1.39);Corner(18.,2.79,-1.2,1.39);
        Stroke(16.8,4.18,18.,5.62);Stroke(11.8,5.62,16.8,7.);
        Corner(18.,7.,-1.2,-1.38);
        Stroke(19.2,0.,20.48,7.);Stroke(20.48,2.79,24.1,4.18);Stroke(24.1,0.,25.38,7.);
        Stroke(26.9,.3,27.24,6.7);
        Stroke(29.45,0.,30.71,7.);
        Mark.Quad(Arc(28.25,1.),Arc(29.45,0.),Arc(29.45,1.55),Arc(28.25,2.52),Normal);
        Stroke(33.05,0.,36.55,1.25);Stroke(33.05,5.75,36.55,7.);
        Stroke(31.92,1.25,33.05,5.75);Stroke(36.55,1.25,37.68,5.75);
        Stroke(33.05,2.86,36.55,4.11);
        for(double Y:{0.,7.})
        {
            Corner(31.92,Y,1.13,Y>0.?-1.25:1.25);
            Corner(37.68,Y,-1.13,Y>0.?-1.25:1.25);
        }
        for(int32 K=0;K<11;++K)
        {
            const double X=41.+K*.88;
            Stroke(X,1.55,X+(K%3==0?.31:.16),K%5==0?5.4:3.61);
        }
        for(int32 K=0;K<25;++K)
        {
            const double X=21.+K*.71;
            Shoulder.Quad(Arc(X,9.1),Arc(X+.31,9.1),Arc(X+.34,9.5),Arc(X,9.5),Normal);
        }
    }
}
