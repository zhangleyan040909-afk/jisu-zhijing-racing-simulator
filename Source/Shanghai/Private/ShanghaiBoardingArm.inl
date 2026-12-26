#include "ShanghaiStep.inl"

// Separate left hand for the climb over the rail. The driver's two racing
// gloves keep their steering-wheel attachment throughout the transition.
void AShanghaiCar::BuildBoardingArm()
{
    using ShanghaiMesh::FSurface;
    using ShanghaiStage::Round;
    using ShanghaiCoachwork::Tube;
    for(int32 I=0;I<4;++I)
    {
        auto* Mesh=ShanghaiStage::Part(this);
        Mesh->SetVisibility(false);
        BoardingArm.Add(Mesh);
    }
    // +X along the rail, +Y inboard. Palm above the tube, thumb opposed
    // on the outboard face and fingertips hooking under the inner edge.
    FSurface Palm,Trim,Thread,Fingers,Grips,Welts;
    Round(Palm,{0,-.025,.053},{.048,.061,.024},24);
    Round(Palm,{-.005,-.069,.063},{.039,.044,.031},20);
    Round(Trim,{.034,-.034,.043},{.021,.033,.024},16);
    Round(Palm,{.046,-.038,.021},{.014,.013,.029},16);
    Round(Trim,{.050,-.033,-.002},{.012,.014,.018},16);
    Tube(Thread,{.026,-.047,.062},{.042,-.028,.050},.002);
    // A swept, padded four-finger shell with separate knuckle seams.
    for(int32 I=0;I<4;++I)
    {
        const double X=.0325-.0215*I,R=I==3?.010:.0112;
        const double Curl=I==3?1.72:I==2?2.24:2.06;
        const double Radius=.0395+(I==1?.001:0.);
        auto Center=[&](double V){
            return FVector(X,.001+Radius*FMath::Sin(V),Radius*FMath::Cos(V));
        };
        const auto Start=Center(.14);
        Round(Palm,Start+FVector(0,-.003,.009),{R,.021,.016},14);
        Round(Trim,Start+FVector(0,-.006,.022),{R*.81,.015,.005},12);
        const auto Ref=FVector(0.,0.,.041);
        auto Point=[&](int32 K,int32 J)
        {
            const double V=.14+(Curl-.14)*K/14.,U=J*UE_DOUBLE_PI/6.;
            const double Width=R*(1.-.14*K/14.);
            return Center(V)-Ref+Width*FVector(FMath::Cos(U),FMath::Sin(V)*FMath::Sin(U),FMath::Cos(V)*FMath::Sin(U));
        };
        for(int32 K=0;K<14;++K)for(int32 J=0;J<12;++J)
        {
            const auto A=Point(K,J),B=Point(K,J+1),C=Point(K+1,J+1),D=Point(K+1,J);
            const auto Axis=Center(.14+(Curl-.14)*(K+.5)/14.)-Ref;
            auto& Layer=(K==4 || K==9) ? Grips : (J==3 && K<8 ? Welts : Fingers);
            Layer.Quad(A,B,C,D,(A+B+C+D)*.25-Axis);
            for(int32 N=Layer.Positions.Num()-4;N<Layer.Positions.Num();++N)
            {
                const auto V=Layer.Positions[N]*.01;
                const bool Next=(C-V).SizeSquared()<1.e-15 || (D-V).SizeSquared()<1.e-15;
                Layer.Normals[N]=(V+Ref-Center(.14+(Curl-.14)*(K+(Next?1:0))/14.)).GetSafeNormal();
            }
        }
        Round(Grips,Center(Curl)-Ref,FVector(R*.88),12);
    }
    // Embroidered double chevron follows the dorsal pad.
    for(double S:{-1.,1.})for(double Shift:{-.014,0.})
    {
        auto P=[&](double T){
            const double X=S*.032*T,Y=Shift-.009-.018*T;
            const double Z=.054+.024*FMath::Sqrt(1.-FMath::Square(X/.048)-FMath::Square((Y+.025)/.061));
            return FVector(X,Y,Z);
        };
        for(int32 K=0;K<5;++K)
            Tube(Shift==0.?Thread:Trim,P(K*.2),P((K+1)*.2),.0026);
    }
    auto Upload=[&](int32 Part,FSurface& A,FSurface& B,FSurface& C){
        A.Upload(BoardingArm[Part],0,nullptr,FLinearColor::White);
        B.Upload(BoardingArm[Part],1,nullptr,FLinearColor::White);
        C.Upload(BoardingArm[Part],2,nullptr,FLinearColor::White);
    };
    Upload(0,Palm,Trim,Thread);
    Upload(1,Fingers,Grips,Welts);
    // Reuse the race suit's wrinkled cuff, extending it to the shoulder
    // with a separate smoothly tapered upper sleeve.
    for(int32 Section=0;Section<3;++Section)
        BoardingArm[2]->SetProcMeshSection(Section,*Forearms[0]->GetProcMeshSection(Section));
    FSurface Upper;
    ShanghaiCoachwork::Loft(Upper,{{-.041,0,0,.027,.028},{-.013,0,0,.055,.057},
        {.051,0,0,.058,.057},{.145,0,0,.064,.066},{.287,0,0,.075,.073},{.403,0,0,.066,.068}});
    Upper.Upload(BoardingArm[3],0,nullptr,FLinearColor::White);
    ShanghaiStep::Build(this,BoardingArm);
}

void AShanghaiCar::PoseBoardingHand()
{
    if(BoardingArm.Num()!=10)return;
    const bool Boarding=Screen==EDriveScreen::Walk && bGarage;
    ShanghaiStep::Pose(BoardingArm,Forearms,Intro,Boarding && Hands && !bClay);
    // A removable rim clears the opening before the driver's boots enter.
    const bool Rim=!(Boarding && Intro>=24.55f);
    if(SteeringWheel->IsVisible()!=Rim)SteeringWheel->SetVisibility(Rim);
    const bool Visible=Screen==EDriveScreen::Walk && bGarage && Hands && !bClay &&
        Intro>26.90f && Intro<29.77f;
    if(BoardingArm[0]->IsVisible()!=Visible)
    {
        for(int32 I=0;I<4;++I)BoardingArm[I]->SetVisibility(Visible);
        if(Visible)for(int32 K=0;K<4;++K)
        {
            auto* Palette=K<2 ? GripHands[0].Get() : Forearms[0].Get();
            for(int32 I=0;I<(K==3?1:3);++I)
                BoardingArm[K]->SetMaterial(I,Palette->GetMaterial(I));
        }
    }
    if(!Visible)return;
    const auto Eye=Camera->GetRelativeTransform();
    auto Rail=[](double T){
        const auto P=shsim::coachwork::HaloPoint::at(T);
        return FVector(P.x,-P.y,P.z)*100.;
    };
    constexpr double T=.59;
    const FVector Contact=Rail(T);
    const auto Brace=shsim::cockpit::brace(Intro);
    const double Out=Brace.out;
    const FVector Rest=Eye.TransformPosition(FVector(28.,-53.,-33.));
    const FVector Position=FMath::Lerp(Contact,Rest,Out)+FVector(0,0,29.*Out*(1.-Out));
    FRotator Rotation=(Rail(T+.002)-Rail(T-.002)).Rotation();
    // Compress the wrist against the rail as the right leg takes weight.
    const double Load=shsim::ingress::ease(Intro,27.68,28.18)*(1.-shsim::ingress::ease(Intro,28.42,28.85));
    Rotation.Roll=Out*24.-4.8*Load;
    const FTransform Glove(Rotation,Position);
    BoardingArm[0]->SetRelativeLocationAndRotation(Position,Rotation);
    BoardingArm[1]->SetRelativeLocationAndRotation(Glove.TransformPosition(FVector(0,0,4.1)),
        Glove.GetRotation()*FRotator(0.,0.,-49.*(1.-Brace.curl)).Quaternion());
    const FVector Wrist=Glove.TransformPosition(FVector(-.5,-8.,6.5));
    // Keep the sleeve's shoulder just below the view and solve the elbow
    // on the 29 cm forearm / 39 cm upper-arm intersection circle. The knuckle
    // transform stays locked to the rail while the shoulder crosses over.
    constexpr double Fore=29.,Upper=39.;
    const FVector Shoulder=Eye.TransformPosition(FVector(20.,-19.,-26.));
    const FVector Delta=Shoulder-Wrist;
    const double Distance=FMath::Clamp(Delta.Size(),Upper-Fore+.1,Upper+Fore-.1);
    const FVector Axis=Delta.GetSafeNormal();
    const FVector Pole=Eye.TransformVectorNoScale({0.,-.80,-.52});
    const FVector Bend=(Pole-Axis*FVector::DotProduct(Pole,Axis)).GetSafeNormal();
    const double Along=(Fore*Fore-Upper*Upper+Distance*Distance)/(2.*Distance);
    const FVector Elbow=Wrist+Along*Axis+Bend*FMath::Sqrt(FMath::Max(0.,Fore*Fore-Along*Along));
    BoardingArm[2]->SetRelativeLocationAndRotation(Wrist,(Elbow-Wrist).Rotation());
    BoardingArm[3]->SetRelativeLocationAndRotation(Elbow,(Shoulder-Elbow).Rotation());
}
