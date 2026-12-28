// Include after ShanghaiCockpit.inl. All dimensions are local millimetres.
// Each glove is its own child of the rim. The local transform reaches identity at grip.
void AShanghaiCar::BuildGloves()
{
    using ShanghaiCockpit::MM;
    using ShanghaiMesh::FSurface;
    const int32 Livery=Drive.paint;
    const FLinearColor SuitTones[]={{.009f,.019f,.048f},{.009f,.013f,.019f},{.49f,.008f,.009f}};
    const FLinearColor Inlays[]={{.703f,.019f,.012f},{.54f,.615f,.631f},{.007f,.009f,.015f}};
    const FLinearColor Welts[]={{1.f,.58f,.012f},{.024f,.701f,.57f},{1.f,.82f,.54f}};
    // Swap the small team-specific plate with the gloves. The dial hardware,
    // LCD glyphs and live indicator banks remain resident between selections.
    {
        using namespace ShanghaiCockpit;
        FSurface PlateInk;
        if(Livery==0)Caption(PlateInk,-15.,-1.83,-66.8,1.22,{0x2c97});
        else if(Livery==1)Caption(PlateInk,-15.,-4.27,-66.8,1.22,{0x5bc9,0x5bc9});
        else Caption(PlateInk,-15.,-4.27,-66.8,1.22,{0x2c97,0x79ef});
        for(double Side:{-1.,1.})
        {
            for(int32 K=0;K<=Livery;++K)
                Stroke(PlateInk,-14.7,Side*(12.+4.*K),-71.,Side*(16.+4.*K),-66.,1.7);
            Stroke(PlateInk,-14.7,Side*23.,66.,Side*52.,66.,2.);
            Stroke(PlateInk,-14.7,Side*17.,66.,Side*20.,66.,2.);
        }
        PlateInk.Upload(SteeringWheel,TeamStamp,Paint,Welts[Livery],0.f,.36f,.19f);
    }
    struct FRing
    {
        double X,Y,Z,Width,Height;
        FSurface* Skin;
    };

    for (int32 Hand=0;Hand<2;++Hand)
    {
        const double Side=Hand==0 ? -1. : 1.;
        FSurface Fabric, Leather, Piping;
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
                    FSurface& Mesh = bWelt ? (Arc==4 ? Piping : Leather) : *Rings[K].Skin;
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
            // Two raised, staggered rows of short stitches follow the curved
            // palm reinforcement. Keep the thread on the outside of the glove.
            if(bPalm)for(int32 K=1;K<=4;++K)for(int32 Run=0;Run<2;++Run)
            {
                const int32 J=Side>0.?5+Run:19-Run;
                const FVector A=Vertex(K,J),B=Vertex(K+1,J);
                const FVector N=(A+B-Center(K)-Center(K+1)).GetSafeNormal();
                const FVector W=FVector::CrossProduct(N,B-A).GetSafeNormal()*.00043;
                for(int32 SeamIndex=0;SeamIndex<3;++SeamIndex)
                {
                    const double T=(SeamIndex+.12*Run)/3.;
                    const FVector P=A+(B-A)*T+N*.00062,Q=P+(B-A)*.235;
                    Piping.Quad(P-W,P+W,Q+W,Q-W,N);
                }
            }
            for (int32 K : {0,Last})
                for (int32 J=0; J<16; J+=2)
                    Rings[K].Skin->Quad(Center(K),Vertex(K,J),Vertex(K,J+1),Vertex(K,J+2),
                                        Center(K)-Center(K==0 ? 1 : Last-1));
        };

        // Sculpted palm with a contrasting welt around the thumb side.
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
        Fabric.Upload(GripHands[Hand],0,Paint,SuitTones[Livery],2.f,.81f);
        Leather.Upload(GripHands[Hand],1,Paint,Inlays[Livery],0.f,.56f);
        Piping.Upload(GripHands[Hand],2,Paint,Welts[Livery],0.f,.49f);
    }

    // Sleeve origin at the wrist. Its local X axis points to the elbow.
    // Share the same section layout on the left and right.
    FSurface Suit, Stripe, Band;
    constexpr double Lengths[]={-12.,4.,16.,19.,23.,26.,35.,38.,47.,52.,55.,58.,64.,68.,74.,79.,
                                  85.,91.,100.,113.,122.,129.,145.,172.,210.,243.,292.,310.};
    constexpr double Radii[]={30.,37.,39.,40.,42.,43.,43.,42.,42.,43.,43.,42.,38.,40.,47.,48.,
                                44.,47.,49.,50.,49.,46.,51.,53.,52.,49.,46.,32.};
    constexpr int32 Segments=40;
    constexpr int32 LastRing=static_cast<int32>(UE_ARRAY_COUNT(Lengths))-1;
    auto Ring=[&](int32 I,int32 J,double Extra=0.) {
        const double T=J*2.*UE_DOUBLE_PI/Segments;
        const double X=Lengths[I];
        const double Fold=FMath::SmoothStep(54.,89.,X);
        const double Wrinkle=2.4*FMath::Cos(4.*T+.031*X)+1.67*FMath::Cos(7.*T-.011*X);
        const double R=Radii[I]+Extra+Wrinkle*Fold;
        return MM(X+Fold*(4.7*FMath::Cos(3.*T)+3.1*FMath::Sin(.021*X+T)),
                  R*FMath::Cos(T)*.923,R*FMath::Sin(T));
    };
    auto Normal=[&](int32 I,int32 J){
        const auto Along=Ring(I==LastRing?I:I+1,J)-Ring(I?I-1:I,J);
        return FVector::CrossProduct(Ring(I,J+1)-Ring(I,J-1),Along).GetSafeNormal(1.e-19);
    };
    for(int32 K=0;K<LastRing;++K)
        for(int32 J=0;J<Segments;++J)
        {
            const int32 Panel=J%20;
            FSurface& Cloth=(K==2 || K==9 || (K>=13 && Panel==6)) ? Band :
                ((K>=4 && K<=7) || (K>=13 && Panel>=7 && Panel<=10)) ? Stripe : Suit;
            const FVector A=Ring(K,J), B=Ring(K,J+1);
            Cloth.Quad(A,B,Ring(K+1,J+1),Ring(K+1,J),FVector(0.,A.Y+B.Y,A.Z+B.Z));
            const int32 N=Cloth.Normals.Num()-4;
            // Quad can swap B and D to enforce outward winding. Apply smooth
            // normals to the actual emitted order to avoid a faceted sleeve.
            const bool bFlipped=(Cloth.Positions[N+1]-B*100.).SizeSquared()>1.e-14;
            Cloth.Normals[N]=Normal(K,J);Cloth.Normals[N+(bFlipped?3:1)]=Normal(K,J+1);
            Cloth.Normals[N+2]=Normal(K+1,J+1);Cloth.Normals[N+(bFlipped?1:3)]=Normal(K+1,J);
            // Two staggered rows of short embroidered stitches over the strap.
            if((K==4 || K==7) && J%2==0)
            {
                const auto P=Ring(K,J,.52),Q=Ring(K,J+1,.52);
                Band.Quad(P,Q,Q+FVector(.001,0,0),P+FVector(.001,0,0),Normal(K,J));
            }
        }
    for(const auto& Sleeve:Forearms)
    {
        Suit.Upload(Sleeve,0,Paint,SuitTones[Livery],2.f,.83f);
        Stripe.Upload(Sleeve,1,Paint,Inlays[Livery],0.f,.65f);
        Band.Upload(Sleeve,2,Paint,Welts[Livery],0.f,.57f);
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
        // Stagger the two arrivals and roll each palm around its own grip.
        // The sleeve IK follows the moving wrist. A skip or replay always
        // restores the exact neutral local pose, including on physical rims.
        auto* Hand=GripHands[I].Get();
        const auto Lift=bOpeningStage && !bGarage
            ? shsim::cockpit::reach(Intro,I) : shsim::cockpit::Approach{};
        const FRotator Roll(0.,0.,Lift.roll);
        const FVector Grip(-.4,Side*14.,0.);
        const FVector Offset=FVector(Lift.forward,Lift.across,Lift.rise)+Grip-Roll.RotateVector(Grip);
        Hand->SetRelativeLocationAndRotation(Offset,Roll);
        const FVector LocalWrist=Hand->GetRelativeTransform().TransformPosition(FVector(-6.,Side*16.2,-2.2));
        const FVector Wrist=SteeringWheel->GetRelativeTransform().TransformPosition(LocalWrist);
        const FVector Axis=(Wrist-Shoulder).GetSafeNormal();
        const double D=FMath::Clamp((Wrist-Shoulder).Size(),Upper-Lower+.01,Upper+Lower-.01);
        const double Reach=(D*D+Upper*Upper-Lower*Lower)/ (2.*D);
        const FVector Pole(0.,Side*shsim::cockpit::elbowPole(Side*Wrist.Y),-1.);
        const FVector Out=(Pole-Axis*FVector::DotProduct(Axis,Pole)).GetSafeNormal();
        const FVector Elbow=Shoulder+Axis*Reach+Out*FMath::Sqrt(FMath::Max(0.,Upper*Upper-Reach*Reach));
        Forearms[I]->SetRelativeLocationAndRotation(Wrist,(Elbow-Wrist).Rotation());
    }
}
