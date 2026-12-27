// A continuous upper rail from the engine shoulder to the scuttle. The
// inner wall uses the original seat aperture. Ten extra columns resolve
// the rolled coaming, without a second capsule crossing the body side.
struct FCellGrid
{
    static constexpr int32 Count=50, Keys=17;
    using FLoop=std::array<FVector,Count>;
    std::array<int32,Keys> Row{};
    std::vector<FLoop> Skin,Normals;

    // Return fractional columns only on the outer shoulder. On the last
    // station they land precisely on the 40 existing nose chords.
    static double Arc(int32 J)
    {
        return J<=5?J:J<=15?5.+.5*(J-5):J-5.;
    }

    FCellGrid(const BodyProfile& Style,const FRing& Hood,const FRing& Bulkhead)
    {
        const double Waist=Style.nose.waist;
        const bool Silver=Style.number==44,Red=Style.number==16;
        const FRing Guide[Keys]={
            {-2.107,0,.348,.146,.141},{-1.527,0,.358,.255,.186},
            {-1.219,0,.343,.296,.213},{-.993,0,.352,.329,.238,.60},
            {-.852,0,.366,.354,.258,.54},{-.743,0,.371,.367,.268,.5},
            {-.711,0,.370,.365,.267,.51,0.,true},{-.541,0,.365,.356,.253,.54,0.,true},
            {-.401,0,.358,.346,.242,.57,0.,true},{-.107,0,.353,.319,.243,.54,0.,true},
            {.132,0,.386,.331,.25,.48,0.,true},{.154,0,.387,.333,.251,.48},
            {.261,0,.398,.337,.254,.46},{.532,0,.424,.298,.204,.41},
            {.833,0,.436,Waist+.091,.166,.44},Hood,Bulkhead};
        // Local fitting stations in metres, not factory measurements.
        struct FRail {double Inside,Base,Outside,Top;};
        constexpr FRail Rail[]={
            {.209,.592,.352,.685},{.218,.621,.378,.742},{.226,.642,.387,.759},
            {.231,.648,.390,.756},{.231,.648,.387,.731},{.231,.648,.379,.713},
            {.231,.648,.362,.689},{.231,.648,.352,.681},{.222,.644,.351,.678},
            {.211,.641,.347,.666},{.194,.612,.308,.636}};
        constexpr double Width[]={0.,.047,.131,.254,.418,.594,.765,.893,.977,1.};
        constexpr double Lift[]={0.,.34,.695,.918,1.,.966,.816,.534,.082,-.18};
        std::array<FLoop,Keys> Knots;
        for(int32 K=0;K<Keys;++K)
        {
            const auto& G=Guide[K];
            for(int32 J=0;J<=Count/2;++J)
            {
                const double T=Arc(J);
                const int32 I=static_cast<int32>(T);
                FVector P=G.Point(I)*(1.-(T-I))+G.Point(I+1)*(T-I);
                if(K>=3 && K<=13 && J<15)
                {
                    auto A=Rail[K-3];
                    // The silver shoulder pulls in behind the halo. The red
                    // one has a broader low bridge ahead of the seat. Both
                    // still fit the unmodified seat and the front scuttle.
                    const double Rear=std::clamp((.04-G.X)/.74,0.,1.);
                    const double Forward=1.-Rear;
                    if(Silver)
                    {
                        A.Outside-=.006+.007*Rear;
                        A.Top+=.004*Forward-.007*Rear;
                    }
                    if(Red)
                    {
                        A.Outside+=.008*Forward-.003*Rear;
                        A.Top+=.006*Rear-.004*Forward;
                    }
                    if(J<5 && !G.bOpenCockpit)
                    {
                        const double W=P.Y/G.Point(5).Y;
                        P.Y=A.Inside*W;
                        P.Z=G.Z+G.Height+(A.Base-G.Z-G.Height)*W*W;
                    }
                    else if(J>=5)
                    {
                        P.Y=A.Inside+(A.Outside-A.Inside)*Width[J-5];
                        P.Z=A.Base+(A.Top-A.Base)*Lift[J-5];
                        if(J==14)P.Z=.58*G.Z+.42*A.Base;
                    }
                }
                Knots[K][J]=P;
                if(J>0 && J<Count/2)Knots[K][Count-J]=FVector(P.X,-P.Y,P.Z);
            }
        }
        // Repeat the exact signed angular samples of NoseSkin. Fractional
        // powers magnify even a tiny signed cosine residual at the equator.
        for(int32 J=Count/2+1;J<Count;++J)
        {
            const double T=40.-Arc(Count-J);
            const int32 I=static_cast<int32>(T);
            Knots.back()[J]=Bulkhead.Point(I)*(1.-(T-I))+Bulkhead.Point(I+1)*(T-I);
        }
        // Harmonic end slopes preserve a monotone shoulder even where the
        // sample spacing changes sharply at the front and rear seat lips.
        auto Tangent=[](double A,double B){return A*B>0.?2.*A*B/(A+B):0.;};
        Skin.reserve(50);
        for(int32 K=0;K<Keys-1;++K)
        {
            Row[K]=static_cast<int32>(Skin.size());
            const double D=Guide[K+1].X-Guide[K].X;
            const int32 Steps=K==Keys-2 || D<.04?1:K<=1?2:3;
            for(int32 L=0;L<Steps;++L)
            {
                const double T=double(L)/Steps;
                auto& Out=Skin.emplace_back();
                for(int32 J=0;J<Count;++J)
                {
                    const auto A=Knots[K][J],B=Knots[K+1][J];
                    const auto F=(B-A)*(1./D);
                    const auto Prev=K?(A-Knots[K-1][J])*(1./(A.X-Guide[K-1].X)):F;
                    const auto Next=K+2<Keys?(Knots[K+2][J]-B)*(1./(Guide[K+2].X-B.X)):F;
                    const FVector Left(1.,Tangent(Prev.Y,F.Y),Tangent(Prev.Z,F.Z));
                    const FVector Right(1.,Tangent(F.Y,Next.Y),Tangent(F.Z,Next.Z));
                    Out[J]=A+(B-A)*(T*T*(3.-2.*T))+(Left*(1.-T)-Right*T)*(D*T*(1.-T));
                }
            }
        }
        Row.back()=static_cast<int32>(Skin.size());
        Skin.push_back(Knots.back());
        Normals.resize(Skin.size());
        const shsim::coachwork::NoseLoft Nose(Style);
        const auto& N=Nose.rings[1];
        const FRing NextNose{N.x,0.,N.z,N.width,N.height,N.round};
        for(int32 K=0;K<=Row.back();++K)for(int32 J=0;J<Count;++J)
        {
            const auto& Ring=Skin[K];
            const auto Along=Skin[K<Row.back()?K+1:K][J]-Skin[K>0?K-1:K][J];
            const auto Around=Ring[(J+1)%Count]-Ring[(J+Count-1)%Count];
            Normals[K][J]=FVector::CrossProduct(Along,Around).GetSafeNormal(1.e-20);
            if(K==Row.back())
            {
                const double T=J<=25?Arc(J):40.-Arc(Count-J);
                const int32 I=static_cast<int32>(T);
                auto Tip=[&](int32 C)
                {
                    const auto U=NextNose.Point(C)-Bulkhead.Point(C);
                    const auto V=Bulkhead.Point((C+1)%40)-Bulkhead.Point((C+39)%40);
                    return FVector::CrossProduct(U,V).GetSafeNormal(1.e-18);
                };
                Normals[K][J]=(Tip(I)*(1.-(T-I))+Tip((I+1)%40)*(T-I)).GetSafeNormal(1.e-18);
            }
        }
    }
    FVector Fixing(int32 Key,double Side) const
    {
        const int32 J=Side>0.?9:Count-9;
        return Skin[Row[Key]][J]+Normals[Row[Key]][J]*.0009;
    }
    void Emit(FSurface& Body,FSurface& Stripe,FSurface& Interior,FSurface& Seal,int32 Band,
              FSurface* Trim=nullptr) const
    {
        const ShanghaiPanel::FChart Chart(Body.Layout.Enabled,Row.back()+1,Count,Skin);
        for(int32 K=0;K<Row.back();++K)for(int32 J=0;J<Count;++J)
        {
            const auto Column=Arc(J<Count/2?J:Count-1-J);
            const int32 L=(J+1)%Count;
            const bool Well=Column<5. && K>=Row[5] && K<Row[11];
            auto& Face=Well?Interior:Column>=Band && Column<Band+2?Stripe:Body;
            const auto A=Skin[K][J],B=Skin[K][L],C=Skin[K+1][L],D=Skin[K+1][J];
            Face.Quad(A,B,C,D,FVector::CrossProduct(D-A,B-A));
            Chart.Record(Face,K,J,L);
            const int32 I=Face.Normals.Num()-4;
            Face.Normals[I]=Normals[K][J];Face.Normals[I+1]=Normals[K][L];
            Face.Normals[I+2]=Normals[K+1][L];Face.Normals[I+3]=Normals[K+1][J];
        }
        // Narrow rubber joint between the headrest insert and painted rail.
        for(int32 S:{-1,1})for(int32 K=Row[4];K<Row[12];++K)
        {
            const int32 J=S==1?7:Count-7;
            auto Edge=[&](int32 I,double T){
                return Skin[I][J]*(1.-T)+Skin[I][J+S]*T+Normals[I][J]*.00085;
            };
            Seal.Quad(Edge(K,0.),Edge(K,.172),Edge(K+1,.172),Edge(K+1,0.),Normals[K][J]);
            if(Trim)
            {
                const int32 P=J+S*(Band==12?4:5);
                auto Rim=[&](int32 I,double T){
                    return Skin[I][P]*(1.-T)+Skin[I][P+S]*T+Normals[I][P]*.00088;
                };
                Trim->Quad(Rim(K,0.),Rim(K,.19),Rim(K+1,.19),Rim(K+1,0.),Normals[K][P]);
            }
        }
        const auto Mid=(Skin[0][0]+Skin[0][Count/2])*.5;
        for(int32 J=0;J<Count;J+=2)
            Body.Quad(Mid,Skin[0][J],Skin[0][J+1],Skin[0][(J+2)%Count],{-1.,0.,0.});
    }
};
