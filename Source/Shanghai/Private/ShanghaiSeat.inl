// Included inside ShanghaiCoachwork. All parts are static in the vehicle
// frame. Use the full insert on the player's car only.
void RacingSeat(UProceduralMeshComponent* Body, UMaterialInterface* Paint,
                FSurface& Carbon, FSurface& Alloy, FSurface& Dark, int32 Variant)
{
    namespace Fit=shsim::cockpit;
    FSurface Liner,Web,Release;
    constexpr int32 Last=static_cast<int32>(UE_ARRAY_COUNT(Fit::seat))-1;
    auto Surface=[](int32 Row,double Lateral)
    {
        const auto& R=Fit::seat[Row];
        return FVector(R.x,Lateral,Fit::surface(R,Lateral));
    };
    auto Cushion=[&](int32 Row,int32 Column)
    {
        return Surface(Row,Fit::seat[Row].width*Column/10.);
    };
    auto Normal=[&](int32 Row,int32 Column)
    {
        const FVector Along=Cushion(FMath::Min(Last,Row+1),Column)-Cushion(FMath::Max(0,Row-1),Column);
        return FVector::CrossProduct(Along,Cushion(Row,Column+1)-Cushion(Row,Column-1)).GetSafeNormal(1.e-18);
    };
    // Broad shoulders, lumbar recess, raised knee ramp. Smooth normals
    // follow the ribs across material boundaries at the two piping strips.
    for(int32 Row=0;Row<Last;++Row)for(int32 J=-10;J<10;++J)
    {
        auto& Layer=J==-10 || J==9 ? Dark : Liner;
        const FVector A=Cushion(Row,J),B=Cushion(Row,J+1);
        const FVector C=Cushion(Row+1,J+1),D=Cushion(Row+1,J);
        const int32 First=Layer.Positions.Num();
        Layer.Quad(A,B,C,D,FVector::CrossProduct(D-A,B-A));
        Layer.Normals[First]=Normal(Row,J);
        Layer.Normals[First+1]=Normal(Row,J+1);
        Layer.Normals[First+2]=Normal(Row+1,J+1);
        Layer.Normals[First+3]=Normal(Row+1,J);
    }
    Loft(Liner,{{-.741,0,.728,.128,.065},{-.693,0,.735,.161,.074},{-.675,0,.720,.145,.071}});
    for (double S : {-1.,1.})
    {
        // Connect the moulded seat back to the tub without an open edge.
        for(int32 K=0;K<Last;++K)
        {
            const auto A=Cushion(K,S>0?10:-10),B=Cushion(K+1,S>0?10:-10);
            const FVector Down(0,S*.006,-.126);
            Dark.Quad(A,B,B+Down,A+Down,{0,S,0});
        }
        Loft(Liner,{{-.730,S*.168,.737,.051,.065,.57},{-.672,S*.186,.693,.045,.074,.61},
            {-.592,S*.196,.613,.036,.067,.60},{-.466,S*.196,.505,.028,.104,.59},
            {-.378,S*.185,.429,.028,.082,.64},{-.263,S*.176,.407,.023,.059},
            {-.157,S*.174,.432,.021,.048},{-.072,S*.182,.468,.014,.023}});
        Loft(Carbon,{{-.717,S*.227,.698,.017,.055},{-.612,S*.225,.655,.014,.031},
            {-.437,S*.227,.643,.017,.016},{-.154,S*.227,.638,.013,.016},
            {.146,S*.214,.642,.013,.025}});
        for(double X:{-.394,-.102,.094})
            RingBolt(Alloy,Dark,{X,S*.222,.658},FVector::UpVector,.0055);

        auto Belt=[&](int32 Row,double Offset)
        {
            const auto& R=Fit::seat[Row];
            const FVector N=Normal(Row,S>0?5:-5);
            return Surface(Row,S*(R.web+Offset))+N*.005;
        };
        for(int32 K=0;K<Fit::buckle;++K)
        {
            auto Strip=[&](FSurface& Material,double A,double B)
            {
                Material.Quad(Belt(K,A),Belt(K,B),Belt(K+1,B),Belt(K+1,A),Normal(K,0));
            };
            Strip(Dark,-.022,-.020);
            Strip(Web,-.020,.020);
            Strip(Dark,.020,.022);
            for(double Edge : {-.017,.017})
            {
                const auto A=Belt(K,Edge),B=Belt(K+1,Edge);
                const FVector Lift=Normal(K,0)*.00065,Thread(0,.0009,0);
                for(int32 I=0;I<6;++I)
                {
                    const auto P=A+(B-A)*(I/6.)+Lift,Q=P+(B-A)*.085;
                    Liner.Quad(P,P+Thread,Q+Thread,Q,Normal(K,0));
                }
            }
        }
        // Two-bar adjusters span the web rather than hanging above it.
        for(int32 Row : {4,5})
            Tube(Alloy,Belt(Row,-.027),Belt(Row,.027),.0035);
        for(double D : {-.025,.025})
            Tube(Alloy,Belt(4,D),Belt(5,D),.0037);
        auto Lap=[&](double T,double Edge)
        {
            const double Y=S*T*.165;
            return FVector(-.278-.035*T+Edge,Y,.314+.036*T+.043*FMath::Pow(T,4.));
        };
        for(int32 K=0;K<12;++K)
        {
            const double A=K/12.,B=(K+1)/12.;
            Web.Quad(Lap(A,-.021),Lap(B,-.021),Lap(B,.021),Lap(A,.021),FVector::UpVector);
        }
        Alloy.Box({-.278,S*.042,.318},{.012,.024,.004});
        Dark.Box({-.278,S*.053,.323},{.006,.008,.0015});
    }
    // Chamfered rotary release and thumb bar.
    const FVector Pivot(-.278,0,.324);
    for(int32 K=0;K<24;++K)
    {
        auto Ray=[](int32 J){return FVector(FMath::Cos(J*UE_DOUBLE_PI/12.),FMath::Sin(J*UE_DOUBLE_PI/12.),0);};
        const auto A=Ray(K),B=Ray(K+1);
        const FVector Top=Pivot+FVector(0,0,.006),Bottom=Pivot-FVector(0,0,.019);
        Dark.Quad(Bottom+A*.035,Bottom+B*.035,Pivot+B*.035,Pivot+A*.035,A+B);
        Alloy.Quad(Pivot+A*.035,Pivot+B*.035,Top+B*.029,Top+A*.029,FVector::UpVector);
        if(K%2==0)Release.Quad(Top,Top+A*.029,Top+B*.029,Top+Ray(K+2)*.029,FVector::UpVector);
    }
    Release.Box(Pivot+FVector(0,0,.011),{.037,.007,.005},.4);
    RingBolt(Alloy,Dark,Pivot+FVector(0,0,.016),FVector::UpVector,.006);
    const FLinearColor BeltColours[]={{.38f,.012f,.013f},{.012f,.233f,.197f},{.51f,.013f,.007f}};
    Liner.Upload(Body,15,Paint,{.013f,.016f,.021f},3.f,.92f);
    Web.Upload(Body,16,Paint,BeltColours[Variant],3.f,.76f);
    Release.Upload(Body,17,Paint,{.82f,.028f,.011f},0.f,.29f,.17f);
}
