// Included in ShanghaiCoachwork. Shared parameter grids for longitudinal
// and vertical lofts. Build smooth normals before splitting the paint passes.
using FTyreSection=shsim::coachwork::TyreProfile;
using FDeck=shsim::coachwork::EngineDeck;
using FHelmet=shsim::coachwork::HelmetShell;

template<typename Sample,typename SurfaceFor>
void ClosedRings(int32 Rows,int32 Around,bool Vertical,Sample Position,SurfaceFor Surface)
{
    const auto Index=[Around](int32 K,int32 J){return K*Around+(J+Around)%Around;};
    std::vector<FVector> Vertices((Rows+1)*Around),Normals(Vertices.size());
    for(int32 K=0;K<=Rows;++K)
        for(int32 J=0;J<Around;++J)
        {
            const auto P=Position(K,J);
            Vertices[Index(K,J)]={P.x,P.y,P.z};
        }
    for(int32 K=0;K<=Rows;++K)
    {
        for(int32 J=0;J<Around;++J)
        {
            const FVector Along=Vertices[Index(K<Rows?K+1:K,J)]-Vertices[Index(K>0?K-1:K,J)];
            const FVector Across=Vertices[Index(K,J+1)]-Vertices[Index(K,J-1)];
            const FVector N=FVector::CrossProduct(Along,Across).GetSafeNormal(1.e-20);
            Normals[Index(K,J)]=Vertical?-N:N;
        }
    }
    struct FFlatGrid
    {
        const FVector* Data;
        int32 Stride;
        const FVector* operator[](int32 K) const {return Data+K*Stride;}
    };
    const ShanghaiPanel::FChart Chart(!Vertical && Surface(0,0).Layout.Enabled,Rows+1,Around,
                                       FFlatGrid{Vertices.data(),Around});
    for(int32 K=0;K<Rows;++K)
        for(int32 J=0;J<Around;++J)
        {
            const int32 A=Index(K,J),B=Vertical?Index(K+1,J):Index(K,J+1);
            const int32 C=Index(K+1,J+1),D=Vertical?Index(K,J+1):Index(K+1,J);
            auto& Mat=Surface(K,J);
            Mat.Quad(Vertices[A],Vertices[B],Vertices[C],Vertices[D],
                FVector::CrossProduct(Vertices[D]-Vertices[A],Vertices[B]-Vertices[A]));
            Chart.Record(Mat,K,J,(J+1)%Around);
            const int32 I=Mat.Normals.Num()-4;
            Mat.Normals[I]=Normals[A]; Mat.Normals[I+1]=Normals[B];
            Mat.Normals[I+2]=Normals[C]; Mat.Normals[I+3]=Normals[D];
        }
    for(int32 K:{0,Rows})
    {
        const FVector Center=(Vertices[Index(K,0)]+Vertices[Index(K,Around/2)])*.5;
        const FVector Out=(Vertical?FVector(0,0,1):FVector(1,0,0))*(K==0?-1.:1.);
        for(int32 J=0;J<Around;J+=2)
            Surface(K?Rows-1:0,J).Quad(Center,Vertices[Index(K,J)],Vertices[Index(K,J+1)],Vertices[Index(K,J+2)],Out);
    }
}

void EngineCover(const BodyProfile& Style,FSurface& Skin,FSurface& Carbon,
                 FSurface& Stripe,FSurface& Trim,FSurface& Metal,FSurface& DuctShade,bool LowDetail)
{
    const bool Blue=Style.number==1,Silver=Style.number==44;
    const FDeck Deck(Style);
    const int32 Step=LowDetail?2:1;
    ClosedRings((FDeck::count-1)/Step,FDeck::around/Step,false,
        [&](int32 K,int32 J){return Deck.sample(K*Step,J*Step);},
        [&](int32 K,int32 J)->FSurface&{
            const int32 Band=FMath::Min(J,FDeck::around/Step-J-1)*Step;
            const int32 Mark=Blue?13:Silver?18:11;
            if(Band>=Mark && Band<Mark+2)return Stripe;
            if(!Silver && Band==Mark+2)return Trim;
            if(K*Step<7 && Band>24)return Carbon;
            return Skin;
        });
    if(LowDetail)return;
    // Reuse actual faceted vertices and interpolate within each station for
    // the service seam, carbon pad and the lifted blade above each dark slot.
    for(double S:{-1.,1.})
    {
        auto Point=[&](int32 K,int32 Arc,double Lift){
            const auto P=Deck.sample(K,Arc);
            const auto Q=Deck.sample(K,Arc+1),R=Deck.sample(K,Arc-1);
            const auto A=Deck.sample(K-1,Arc),B=Deck.sample(K+1,Arc);
            const FVector N=FVector::CrossProduct(FVector(B.x-A.x,S*(B.y-A.y),B.z-A.z),
                FVector(Q.x-R.x,S*(Q.y-R.y),Q.z-R.z)).GetSafeNormal(1.e-20)*S;
            return FVector(P.x,S*P.y,P.z)+N*Lift;
        };
        const int32 Start=Blue?12:Silver?13:10,Count=Blue?5:Silver?7:8;
        for(int32 I=0;I<Count;++I)
        {
            const int32 K=Start+I;
            const int32 First=Blue?3:Silver?6:5;
            const int32 End=First+(Blue?4:Silver?6:5);
            auto BladePoint=[&](int32 Arc,double Delta,double Lift){
                const double T=.09+.24*(Arc-First)/double(End-First)+Delta;
                return Point(K,Arc,Lift)*(1.-T)+Point(K+1,Arc,Lift)*T;
            };
            for(int32 J=First;J<End;++J)
            {
                const FVector Facing(0,S,.65);
                auto& Edge=Blue?Trim:Carbon;
                const auto A=BladePoint(J,0.,.0024),B=BladePoint(J+1,0.,.0024);
                const auto C=BladePoint(J+1,.56,.0024),D=BladePoint(J,.56,.0024);
                DuctShade.Quad(A,B,C,D,Facing);
                const auto T=BladePoint(J,.24,.013),U=BladePoint(J+1,.24,.013);
                Edge.Quad(T,U,C,D,Facing);
                Carbon.Quad(T,U,B,A,{-1.,.1*S,0});
                if(J==First)Carbon.Quad(A,T,D,BladePoint(J,.28,.0014),{0,-S,1});
                if(J+1==End)Carbon.Quad(B,U,C,BladePoint(J+1,.28,.0014),{0,S,-1});
            }
        }
        for(int32 J=1;J<18;++J)
        {
            const int32 K=Start+Count+1;
            const FVector A=Point(K,J,.0015),B=Point(K,J+1,.0015);
            const FVector E(.0021,0,0);
            Carbon.Quad(A,B,B+E,A+E,{0,S,.56});
            if(J==7 || J==12 || J==15)
                RingBolt(Metal,Carbon,Point(K-1,J,.0019),FVector(0,S,0),.0048);
        }
    }
}

void DriverHelmet(int32 Variant,FSurface& Base,FSurface& Glass,FSurface& Secondary,
                  FSurface& Rubber,bool LowDetail)
{
    const int32 Step=LowDetail?2:1;
    ClosedRings(FHelmet::rows/Step,FHelmet::around/Step,true,
        [&](int32 K,int32 J){return FHelmet::sample(K*Step,J*Step);},
        [&](int32 K,int32 J)->FSurface&{
            const int32 Band=FMath::Min(J,FHelmet::around/Step-J-1)*Step;
            const int32 Level=K*Step;
            if(Level<2 || (Band<16 && (Level==8 || Level==14)))return Rubber;
            if(Band<15 && Level>=FHelmet::eyeLower && Level<FHelmet::eyeUpper)return Glass;
            if(Level==15 || Level==6 || (Band>15 && Level==12))return Secondary;
            if(Level==16 || (Band>=15 && Band<=17 && Level>=8 && Level<14))return Rubber;
            if(Level>=17 && (Variant==0 ? Band<5 : Variant==1 ? Band>6 && Band<12 : Band>13 && Band<20))return Secondary;
            if(Band<6 && Level==4)return Rubber;
            return Base;
        });
    if(LowDetail)return;
    for(double Side:{-1.,1.})
    {
        const auto Pivot=FHelmet::sample(11,16);
        const FVector Center(Pivot.x,Side*Pivot.y,Pivot.z);
        const FVector Axis(0,Side,0);
        Tube(Rubber,Center-Axis*.004,Center+Axis*.004,.018);
        RingBolt(Secondary,Rubber,Center+Axis*.004,Axis,.012);
        // Top intake scoops, visor tear-off fasteners and chin vents.
        Loft(Secondary,{{-.536,Side*.047,.994,.011,.013},
            {-.48,Side*.052,1.006,.014,.014},{-.443,Side*.052,1.001,.014,.012}});
        Loft(Rubber,{{-.444,Side*.052,1.005,.01,.004},{-.442,Side*.052,1.005,.011,.004}});
        const auto Button=FHelmet::sample(11,12);
        const FVector Seat(Button.x,Side*Button.y,Button.z);
        RingBolt(Secondary,Rubber,Seat,Axis,.005);
        for(int32 K=0;K<3;++K)
        {
            const auto A=FHelmet::sample(2.7,6+K*2),B=FHelmet::sample(5.5,7+K*2);
            const FVector N(.68,Side*.73,0.);
            Tube(Rubber,FVector(A.x,Side*A.y,A.z)+N*.002,
                        FVector(B.x,Side*B.y,B.z)+N*.002,.0029);
        }
    }
}
