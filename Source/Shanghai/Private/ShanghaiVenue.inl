// Included inside ShanghaiMesh. Extend the existing seating terraces and pits.
// All dimensions are authored in metres, in the local road frame.
void AddVenue(const shsim::Circuit& Circuit, UProceduralMeshComponent* Pavement,
              UMaterialInterface* Paint)
{
    FSurface Navy, Pearl, Cherry, Jade, Ochre, Signals[5];
    const FVector Up = FVector::UpVector;
    // Batch the crowd into the facade draw calls. A staggered row has empty
    // seats, contrasting shirts, faces and team caps visible from the track.
    auto Crowd = [&](FVector Seat, FVector Along, FVector Forward, int32 Count, int32 Seed)
    {
        for (int32 K=0; K<Count; ++K)
        {
            const int32 Style = (Seed*197+K*97+K*K*41+K*Seed*3)%613;
            if (Style%7==0) continue;
            const FVector Root = Seat+Along*((K-(Count-1)*.5)*.601+.015*(Style%7-3));
            const FVector Neck = Root+Up*(.41+.016*(Style%9))+Along*(.016*(Style%5-2));
            const FVector Head = Neck+Up*.188;
            FSurface& Shirt = Style%5==0 ? Navy : (Style%4==1 ? Jade : (Style%3 ? Cherry : Pearl));
            const FVector Half = Along*(.183+.009*(Style%6));
            Shirt.Quad(Root-Half*.77,Root+Half*.77,Neck+Half,Neck-Half,Forward);
            Ochre.Quad(Neck-Along*.099,Neck+Along*.099,Head+Along*.085,Head-Along*.085,Forward);
            (Style%2 ? Navy : Pearl).Quad(Head-Along*.115,Head+Along*.115,
                Head+Along*.079+Up*.065,Head-Along*.079+Up*.065,Forward);
            if (Style%6==2)
            {
                const FVector Hand=Head+Half*1.8+Up*.15;
                Shirt.Quad(Neck+Half-Up*.117,Neck+Half,Hand,Hand-Up*.109,Forward);
            }
        }
    };

    auto Flag = [&](FVector Base, FVector Along, FVector Forward, int32 Seed)
    {
        Pearl.Box(Base+Up*1.77,{.033,.033,1.77});
        FSurface& Fabric=Seed%3==0 ? Cherry : (Seed%3==1 ? Jade : Navy);
        auto Vertex = [&](int32 K,double H)
        {
            const double T=K*.125;
            return Base+Along*(2.17*T)+Forward*(.28*T*FMath::Sin(T*10.+Seed))+
                   Up*(3.48-H-.29*T+.11*T*FMath::Cos(T*9.+Seed));
        };
        for (int32 K=0; K<8; ++K)
            for (double Side : {-1.,1.})
                for (int32 Row=0; Row<3; ++Row)
                {
                    constexpr double Stripes[]={0.,.68,.812,1.09};
                    const double A=Stripes[Row], B=Stripes[Row+1];
                    (Row==1 ? Pearl : Fabric).Quad(Vertex(K,A),Vertex(K+1,A),
                        Vertex(K+1,B),Vertex(K,B),Forward*Side);
                }
    };

    for (int32 Bay=0; Bay<31; ++Bay)
    {
        const auto P = Circuit.at(-221.+Bay*13.);
        const FVector Along(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0);
        const FVector Facing(-Along.Y,Along.X,0);
        auto Point = [&](double X,double Y,double H){ return At(P,Y,H)+Along*X; };
        for (int32 Row=0; Row<12; ++Row)
        {
            const double Y=Row<7 ? -16.-Row*1.45 : -25.95-(Row-7)*1.48;
            const double H=Row<7 ? 2.+Row*1.32 : 12.12+(Row-7)*1.14;
            Crowd(Point(0,Y,H),Along,Facing,19,Bay*12+Row);
        }
        if (Bay%2==0) Flag(Point(-5.7,-23.26,8.63),Along,Facing,Bay);
        for (double Side : {-1.,1.})
        {
            if (Bay>=8 && Bay<=10) continue; // Open workshop beneath the control deck.
            // Full-height bay mullions, sliding panel joints and overhead light strips.
            const double X=Side*3.;
            Navy.Box(Point(X,19.675,4.31),{1.01,.10,.275},P.yaw);
            for (int32 K=0; K<6; ++K)
                Navy.Box(Point(X,19.827,.39+K*.62),{2.6,.03,.014},P.yaw);
            for (double Edge : {-1.,1.})
            {
                Pearl.Box(Point(X+Edge*2.54,19.78,2.07),{.053,.07,1.88},P.yaw);
                Jade.Box(Point(X+Edge*2.36,19.76,2.07),{.039,.072,1.88},P.yaw);
            }
            Pearl.Box(Point(X,19.03,5.48),{1.49,.026,.042},P.yaw);
            // Two-digit garage number, read left-to-right from the pit apron.
            constexpr int32 Segments[]={63,6,91,79,102,109,125,7,127,111};
            const int32 Number=Bay*2+(Side>0. ? 2 : 1);
            for (int32 Digit=0; Digit<2; ++Digit)
            {
                const int32 Bits=Segments[Digit==0 ? Number/10 : Number%10];
                const double C=X+(Digit==0 ? .154 : -.154);
                for (int32 K=0; K<7; ++K)
                {
                    if (!(Bits & (1<<K))) continue;
                    const bool bFlat=K==0 || K==3 || K==6;
                    constexpr double DX[]={0,-1,-1,0,1,1,0};
                    constexpr double DZ[]={2,1,-1,-2,-1,1,0};
                    Pearl.Box(Point(C+DX[K]*.099,19.56,4.31+.096*DZ[K]),
                              bFlat ? FVector(.113,.009,.017) : FVector(.017,.009,.088),P.yaw);
                }
            }
        }
        for (int32 K=-4; K<=4; ++K)
        {
            Pearl.Box(Point(K*1.44,18.041,7.3),{.024,.046,.71},P.yaw);
            Navy.Box(Point(K*1.44,19.97,10.29),{.023,.19,1.86},P.yaw);
        }
        Pearl.Box(Point(0.,18.018,7.14),{6.44,.047,.032},P.yaw);
        Navy.Box(Point(0.,17.854,12.22),{6.44,.17,.089},P.yaw);
        // A contrasting band runs under the roof line.
        (Bay%3==1 ? Jade : Cherry).Box(Point(0.,17.813,12.41),{6.44,.173,.101},P.yaw);
    }

    // Paired concave leaf shells follow the exact spectator-block anchors
    // in AddBanks. The central stem rises through a flared crown to the mast.
    for (double S : {477.,501.,525.,1404.,1428.,1452.,1476.,1500.,1524.,
                     3021.,3045.,3069.,4500.,4524.,4548.,4572.,4596.,4620.,
                     4644.,4668.,4692.,4716.,4740.,4764.})
    {
        const auto P=Circuit.at(S);
        const double Side=S>3000. && S<3100. ? 1. : -1.;
        const FVector Along(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0);
        const FVector Away(-Along.Y*Side,Along.X*Side,0);
        const FVector Anchor=At(P,Side*29.,0.);
        const FVector Axis=Anchor+Away*8.6;
        const int32 Seed=static_cast<int32>(S);
        for (int32 Row=0; Row<8; ++Row)
            for (double Sign : {-1.,1.})
                Crowd(Anchor+Along*(Sign*5.9)+Away*(Row*1.75)+Up*(3.06+Row*1.37),
                      Along,-Away,18,Seed+Row*79+(Sign>0. ? 0 : 17));
        Flag(Anchor-Along*10.7+Away*6.1+Up*6.56,Along,-Away,Seed/24);
        auto Leaf = [&](int32 K,double Radius)
        {
            const double T=K*UE_DOUBLE_PI/36.;
            const double Edge=Radius*Radius;
            const double Z=18.15-1.49*Radius+1.2*Radius*FMath::Sin(T)+
                           Edge*(1.23+.24*FMath::Cos(9.*T));
            return Axis+Along*(11.92*Radius*FMath::Cos(T))+Away*(12.8*Radius*FMath::Sin(T))+Up*Z;
        };
        for (int32 K=0; K<72; ++K)
        {
            for (int32 Rib=0; Rib<3; ++Rib)
            {
                constexpr double Radius[]={.05,.48,.83,1.};
                const double A=Radius[Rib], B=Radius[Rib+1];
                Pearl.Quad(Leaf(K,A),Leaf(K+1,A),Leaf(K+1,B),Leaf(K,B),Up);
                const FVector Lip=Up*.112;
                Pearl.Quad(Leaf(K,A)-Lip,Leaf(K+1,A)-Lip,Leaf(K+1,B)-Lip,Leaf(K,B)-Lip,-Up);
            }
            const FVector A=Leaf(K,1.), B=Leaf(K+1,1.);
            const FVector Out=(A+B)*.5-Axis-Up*17.;
            Pearl.Quad(A,B,B-Up*.44,A-Up*.44,Out);
            Navy.Quad(A-Up*.44,B-Up*.44,B-Up*.56,A-Up*.56,Out);
            if (K%4==0)
            {
                const FVector Top=Axis+Up*20.31;
                const FVector Width=FVector::CrossProduct(Up,Out).GetSafeNormal()*.048;
                Pearl.Quad(A-Width,A+Width,Top+Width,Top-Width,Up);
                Navy.Quad(A-Width-Up*.54,A+Width-Up*.54,Axis+Width+Up*14.,Axis-Width+Up*14.,-Up);
            }
        }
        Pearl.Box(Axis+Up*19.42,{.53,.53,.98},P.yaw);
        Cherry.Box(Axis+Up*20.57,{.23,.23,.22},P.yaw);
    }

    // Individual lens materials allow the race controller to sequence each pair.
    const auto Line=Circuit.at(0.);
    const FVector Front(-FMath::Cos(Line.yaw),-FMath::Sin(Line.yaw),0);
    const FVector Across(Front.Y,-Front.X,0);
    for (int32 K=0; K<5; ++K)
    {
        for (double H : {5.73,6.37})
        {
            const FVector Center=At(Line,(K-2)*.95,H)+Front*.401;
            Navy.Box(Center,{.011,.387,.305},Line.yaw);
            auto Arc=[&](int32 Index)
            {
                const double Angle=Index*UE_DOUBLE_PI/10.;
                return Center+Front*.021+(Across*FMath::Sin(Angle)+Up*FMath::Cos(Angle))*.243;
            };
            for (int32 J=0; J<20; J+=2)
                Signals[K].Quad(Center+Front*.055,Arc(J),Arc(J+1),Arc(J+2),Front);
            Navy.Box(Center+Up*.27+Front*.143,{.161,.31,.022},Line.yaw);
        }
        Signals[K].Upload(Pavement,23+K,Paint,{.042f,.003f,.003f});
    }
    Navy.Upload(Pavement,18,Paint,{.013f,.022f,.046f});
    Pearl.Upload(Pavement,19,Paint,{.808f,.824f,.842f});
    Cherry.Upload(Pavement,20,Paint,{.67f,.021f,.019f});
    Jade.Upload(Pavement,21,Paint,{.013f,.46f,.37f});
    Ochre.Upload(Pavement,22,Paint,{.45f,.252f,.147f});
}
