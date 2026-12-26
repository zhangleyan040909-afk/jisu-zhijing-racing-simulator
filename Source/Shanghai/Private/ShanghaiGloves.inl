// Include after ShanghaiCockpit.inl. All dimensions are local millimetres.
// Attached to the rotating wheel so the fingers stay registered on the grips.
void AShanghaiCar::BuildGloves()
{
    using ShanghaiCockpit::MM;
    using ShanghaiMesh::FSurface;
    constexpr int32 FirstGlove = 69;
    static_assert(ShanghaiCockpit::FirstDigit+40<=FirstGlove);
    FSurface Fabric, Leather, Piping;
    struct FRing
    {
        double X,Y,Z,Width,Height;
        FSurface* Skin;
    };

    for (double Side : {-1.,1.})
    {
        // Sweep an elliptical profile along the hand or a curled finger.
        // A horizontal tangent keeps the cross-section stable at the knuckles.
        auto Sweep = [&](std::initializer_list<FRing> Path, bool bPalm=false)
        {
            const FRing* Rings = Path.begin();
            const int32 Last = static_cast<int32>(Path.size())-1;
            auto Center = [&](int32 K)
            {
                const FRing& R=Rings[K];
                return MM(R.X,Side*R.Y,R.Z);
            };
            auto Vertex = [&](int32 K,int32 J)
            {
                const FVector T=Center(K==Last ? Last : K+1)-Center(K==0 ? 0 : K-1);
                const FVector Across=FVector(-T.Y,T.X,0).GetSafeNormal();
                const FVector Lift=FVector::CrossProduct(T,Across).GetSafeNormal();
                const double A=J*UE_DOUBLE_PI/8.;
                return Center(K)+(Across*(Rings[K].Width*FMath::Cos(A))
                               +Lift*(Rings[K].Height*FMath::Sin(A)))*.001;
            };
            for (int32 K=0; K<Last; ++K)
                for (int32 J=0; J<16; ++J)
                {
                    const FVector A=Vertex(K,J), B=Vertex(K,J+1);
                    const FVector C=Vertex(K+1,J+1), D=Vertex(K+1,J);
                    // Double welt on the visible, inward-facing side of the hand.
                    const int32 Arc=Side>0. ? J : (23-J)%16;
                    const bool bWelt=bPalm && K<=5 && (Arc==4 || Arc==6);
                    FSurface& Mesh = bWelt ? (K==5 ? Piping : Leather) : *Rings[K].Skin;
                    Mesh.Quad(A,B,C,D,(A+B+C+D)*.25-(Center(K)+Center(K+1))*.5);
                    // Match the adjoining rings' normals even across trim colours.
                    const int32 End=Mesh.Positions.Num();
                    for (int32 V=End-4; V<End; ++V)
                    {
                        const FVector Point=Mesh.Positions[V]*.01;
                        const bool bNext=(Point-C).SizeSquared()<1.e-16 || (Point-D).SizeSquared()<1.e-16;
                        Mesh.Normals[V]=(Point-Center(K+(bNext ? 1 : 0))).GetSafeNormal();
                    }
                }
            for (int32 K : {0,Last})
                for (int32 J=0; J<16; J+=2)
                    Rings[K].Skin->Quad(Center(K),Vertex(K,J),Vertex(K,J+1),Vertex(K,J+2),
                                        Center(K)-Center(K==0 ? 1 : Last-1));
        };

        // Only the hand is rigidly bound to the rotating rim.
        Sweep({{-72,166,-27,30,32,&Fabric},{-66,164,-25,34,38,&Fabric},
               {-57,161,-20,33,39,&Fabric},{-42,157,-10,32,41,&Fabric},
               {-31,155,-4,29,43,&Fabric},{-22,156,0,24,43,&Fabric},
               {-14,161,1,19,41,&Leather},{-6,166,1,12,38,&Leather},
               {1,166,1,7,31,&Leather}},true);

        // Four separately curved fingers wrap around the far side of the grip.
        for (int32 Finger=0; Finger<4; ++Finger)
        {
            const double H=32.-Finger*20.6;
            const double W=Finger==3 ? 9.6 : 11.1;
            const double End=Finger==3 ? 125. : 118.;
            Sweep({{-20,163,H,11,W,&Fabric},{-10,168,H+1.,12,W,&Fabric},
                   {0,169,H+1.,12,W,&Leather},{4,168,H+1.,12,W,&Fabric},
                   {12,164,H,11,W,&Fabric},{20,153,H-1.,10,W,&Leather},
                   {22,141,H-2.,9,W,&Fabric},{20,131,H-3.,9,W,&Leather},
                   {13,End+2.,H-4.,8,W*.9,&Leather},{6,End,H-4.,6,W*.75,&Leather},
                   {2,End,H-4.,2,3,&Leather}});
        }

        // Opposing thumb sits in the aperture between the rim and the buttons.
        Sweep({{-49,153,7,18,21,&Fabric},{-42,142,15,17,19,&Fabric},
               {-36,131,23,15,16,&Leather},{-31,121,26,14,15,&Leather},
               {-28,113,24,13,14,&Piping},{-26,110,23,13,14,&Leather},
               {-19,104,21,12,13,&Leather},{-10,102,19,10,11,&Fabric},
               {-5,102,18,6,8,&Fabric},{-3,102,18,2,3,&Fabric}});
    }
    Fabric.Upload(SteeringWheel,FirstGlove,Paint,{.018f,.026f,.046f});
    Leather.Upload(SteeringWheel,FirstGlove+1,Paint,{.69f,.74f,.79f});
    Piping.Upload(SteeringWheel,FirstGlove+2,Paint,{.014f,.674f,.565f});

    // Sleeve origin at the wrist. Its local X axis points to the elbow.
    // Share the same section layout on the left and right.
    FSurface Suit, Stripe, Band;
    constexpr double Lengths[]={-12.,4.,18.,22.,37.,44.,52.,62.,68.,84.,123.,172.,243.,292.,310.};
    constexpr double Radii[]={30.,37.,39.,40.,41.,42.,42.,44.,44.,46.,49.,51.,49.,46.,32.};
    constexpr int32 Segments=24;
    auto Ring=[](double X,double R,int32 J) {
        const double T=J*UE_DOUBLE_PI/12.;
        return MM(X,R*FMath::Cos(T),R*FMath::Sin(T));
    };
    for(int32 K=0;K<static_cast<int32>(UE_ARRAY_COUNT(Lengths))-1;++K)
        for(int32 J=0;J<Segments;++J)
        {
            FSurface& Cloth=(K==4 || K==7) ? Band :
                (K==2 || (K>=8 && (J%12==4 || J%12==5))) ? Stripe : Suit;
            const FVector A=Ring(Lengths[K],Radii[K],J);
            const FVector B=Ring(Lengths[K],Radii[K],J+1);
            Cloth.Quad(A,B,Ring(Lengths[K+1],Radii[K+1],J+1),Ring(Lengths[K+1],Radii[K+1],J),
                       FVector(0.,A.Y+B.Y,A.Z+B.Z));
            for(int32 V=Cloth.Positions.Num()-4;V<Cloth.Positions.Num();++V)
            {
                const auto& Point=Cloth.Positions[V];
                Cloth.Normals[V]=FVector(0.,Point.Y,Point.Z).GetSafeNormal();
            }
        }
    for(const auto& Sleeve:Forearms)
    {
        Suit.Upload(Sleeve,0,Paint,{.018f,.026f,.046f});
        Stripe.Upload(Sleeve,1,Paint,{.69f,.74f,.79f});
        Band.Upload(Sleeve,2,Paint,{.014f,.674f,.565f});
    }
}

void AShanghaiCar::PoseForearms()
{
    // Solve the elbow on the shoulder-wrist circle. All distances here are
    // actor-relative centimetres. The two arms bend down and outwards.
    constexpr double Upper=31., Lower=29.;
    for(int32 I=0;I<2;++I)
    {
        const double Side=I==0 ? -1. : 1.;
        const FVector Shoulder(-51.,Side*18.5,76.);
        const FVector Wrist=SteeringWheel->GetRelativeTransform().TransformPosition(FVector(-6.,Side*16.2,-2.2));
        const FVector Axis=(Wrist-Shoulder).GetSafeNormal();
        const double D=FMath::Clamp((Wrist-Shoulder).Size(),Upper-Lower+.01,Upper+Lower-.01);
        const double Reach=(D*D+Upper*Upper-Lower*Lower)/ (2.*D);
        const FVector Pole(0.,Side*.85,-1.);
        const FVector Out=(Pole-Axis*FVector::DotProduct(Axis,Pole)).GetSafeNormal();
        const FVector Elbow=Shoulder+Axis*Reach+Out*FMath::Sqrt(FMath::Max(0.,Upper*Upper-Reach*Reach));
        Forearms[I]->SetRelativeLocationAndRotation(Wrist,(Elbow-Wrist).Rotation());
    }
}
