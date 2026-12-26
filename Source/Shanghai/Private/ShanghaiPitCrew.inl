// Included outside ShanghaiMesh at the end of ShanghaiGeometry.cpp.
namespace ShanghaiService
{
    using ShanghaiMesh::FSurface;
    enum EPart : int32 { Suit, Band, Carbon, Ivory, Shield, Metal, Rubber, Compound, NumParts };

    double Phase(double Time, double Start, double End)
    {
        const double T = FMath::Clamp((Time-Start)/(End-Start),0.,1.);
        return T*T*(3.-2.*T);
    }

    // Fixed topology across all poses. All points are relative to the
    // stationary chassis, with Z=0 on the garage apron.
    void Sleeve(FSurface& Mesh, FVector A, FVector B, double Bottom, double Top)
    {
        const FVector Axis = (B-A).GetSafeNormal();
        const FVector U = FVector::CrossProduct(Axis,FMath::Abs(Axis.Z)>.95
            ? FVector(1,0,0) : FVector::UpVector).GetSafeNormal();
        const FVector V = FVector::CrossProduct(Axis,U);
        const double Slope=(Bottom-Top)/FMath::Max(.001,(B-A).Size());
        auto Normal=[&](const FVector& Radial){return (Radial+Axis*Slope).GetSafeNormal();};
        FVector P=U, Out=Normal(P);
        constexpr int32 Around=10;
        for (int32 I=1; I<=Around; ++I)
        {
            const double Angle=I*2.*UE_DOUBLE_PI/Around;
            const FVector Q=U*FMath::Cos(Angle)+V*FMath::Sin(Angle);
            Mesh.Quad(A+P*Bottom,A+Q*Bottom,B+Q*Top,B+P*Top,P+Q);
            const int32 N=Mesh.Normals.Num()-4;
            Mesh.Normals[N]=Mesh.Normals[N+1]=Out;
            P=Q; Out=Normal(Q);
            Mesh.Normals[N+2]=Mesh.Normals[N+3]=Out;
        }
    }

    FVector Joint(FVector A, FVector B, FVector Bend, double Segment)
    {
        const FVector Axis = (B-A).GetSafeNormal();
        const FVector Pole = (Bend-Axis*FVector::DotProduct(Axis,Bend)).GetSafeNormal();
        const double Height = FMath::Sqrt(FMath::Max(.001,Segment*Segment-(B-A).SizeSquared()*.25));
        return (A+B)*.5+Pole*Height;
    }

    // The worker faces the tool. Both knees track the planted feet and both
    // elbows follow the moving hand targets rather than rotating a rigid pose.
    void Mechanic(FSurface* Part, FVector Feet, FVector Grip, double Crouch,
                  double Reach, double HandGap, bool bJack)
    {
        const FVector Up = FVector::UpVector;
        const FVector Forward = FVector(Grip.X-Feet.X,Grip.Y-Feet.Y,0).GetSafeNormal();
        const FVector Across(-Forward.Y,Forward.X,0);
        const double Heading = FMath::Atan2(Forward.Y,Forward.X);
        // A staggered stance shifts the weight onto the knee nearest the tool.
        const double Lead=Feet.Y<0.?-1.:1.;
        const FVector Hip=Feet+Up*(.86-.30*Crouch)-Forward*.09+Across*(Lead*.026*Crouch);
        const FVector Chest = Hip+Up*(.46-.073*Crouch)+Forward*(.12+.20*Reach);
        const FVector Shoulder = Chest-Up*.055;
        const FVector Waist=FMath::Lerp(Hip,Chest,.37);
        Sleeve(Part[Suit],Hip-Up*.10,Waist,.166,.148);
        Sleeve(Part[Suit],Waist,Chest,.148,.187);
        Sleeve(Part[Band],FMath::Lerp(Hip,Chest,.82),FMath::Lerp(Hip,Chest,.87),.184,.186);
        Sleeve(Part[Carbon],Hip-Up*.061,Hip,.171,.17);
        Sleeve(Part[Suit],Chest-Up*.022,Chest+Up*.058+Forward*.027,.189,.087);
        Sleeve(Part[Carbon],Chest+Forward*.027,Chest+Up*.12+Forward*.052,.094,.081);
        for (double Side : {-1.,1.})
        {
            const FVector Foot = Feet+Across*(Side*.21)+Forward*(Side*.105)+Up*.078;
            const FVector Leg = Hip+Across*(Side*.105);
            const FVector Knee = Joint(Leg,Foot,Forward+Across*(Side*.52),.425);
            Part[Carbon].Box(Foot+Forward*.044,{.142,.075,.073},Heading);
            Sleeve(Part[Suit],Foot,Knee,.083,.107);
            Sleeve(Part[Suit],Knee,Leg,.11,.128);
            Sleeve(Part[Carbon],Knee+Forward*.031-Up*.066,Knee+Forward*.05+Up*.063,.073,.077);
            const FVector Arm = Shoulder+Across*(Side*.18);
            const FVector Hand = Grip+Across*(Side*HandGap);
            const FVector Elbow = Joint(Arm,Hand,Across*(Side*.8)-Up*.56,.333);
            Sleeve(Part[Suit],Arm,Elbow,.079,.061);
            Sleeve(Part[Suit],Shoulder+Across*(Side*.115),Arm+Across*(Side*.035),.085,.059);
            Sleeve(Part[Band],FMath::Lerp(Arm,Elbow,.19),FMath::Lerp(Arm,Elbow,.29),.08,.077);
            Sleeve(Part[Carbon],FMath::Lerp(Arm,Elbow,.87),FMath::Lerp(Elbow,Hand,.12),.065,.062);
            Sleeve(Part[Suit],Elbow,Hand,.061,.041);
            Sleeve(Part[Band],FMath::Lerp(Elbow,Hand,.67),FMath::Lerp(Elbow,Hand,.73),.052,.051);
            Sleeve(Part[Carbon],FMath::Lerp(Elbow,Hand,.80),Hand+Forward*.021,.049,.042);
            Sleeve(Part[Carbon],Hand+Forward*.021,Hand+Forward*.05-Up*.018,.042,.029);
            Sleeve(Part[Carbon],Hand+Forward*.05-Up*.018,Hand+Forward*.039-Up*.049,.03,.013);
        }

        // Closed helmet shell. The smoked faceplate wraps around the chin bar.
        const FVector Head=Chest+Up*.179+Forward*(.072+.022*Crouch)+Across*(.012*Lead);
        constexpr double H[]={-.145,-.098,-.065,-.042,.024,.047,.085,.124,.143};
        constexpr double R[]={.078,.119,.135,.139,.14,.135,.119,.078,.021};
        const double Angle=.19+.34*Reach;
        const FVector Eye=Forward*FMath::Cos(Angle)-Up*FMath::Sin(Angle);
        const FVector Crown=Forward*FMath::Sin(Angle)+Up*FMath::Cos(Angle);
        for (int32 I=0;I<16;++I)
        {
            auto Radial=[&](int32 K){
                const double A=K*UE_DOUBLE_PI/8.;
                return Eye*(1.12*FMath::Cos(A))+Across*FMath::Sin(A);
            };
            const FVector A=Radial(I),B=Radial(I+1);
            for(int32 Ring=0;Ring<8;++Ring)
            {
                const FVector Low=Head+Crown*H[Ring],High=Head+Crown*H[Ring+1];
                const bool bVisor=Ring==3 && (I<4||I>=12);
                const int32 Type=bVisor?Shield:Ring==0||Ring==2?Carbon:Ring==4?Band:bJack?Ivory:Suit;
                Part[Type].Quad(Low+A*R[Ring],Low+B*R[Ring],High+B*R[Ring+1],High+A*R[Ring+1],A+B);
            }
        }
        Sleeve(Part[bJack?Ivory:Suit],Head+Crown*.136,Head+Crown*.146,.04,.0005);
        for(double Sign:{-1.,1.})
        {
            const FVector Ear=Head+Across*(.133*Sign)-Eye*.032;
            Sleeve(Part[Carbon],Ear-Across*(.012*Sign),Ear+Across*(.009*Sign),.045,.039);
            Sleeve(Part[Band],Ear+Across*(.009*Sign),Ear+Across*(.018*Sign),.038,.004);
        }
    }

    void FreshWheel(FSurface* Part, FVector Hub, double Width)
    {
        for (int32 K=0; K<24; ++K)
        {
            const double A = K*UE_DOUBLE_PI/12., B = (K+1)*UE_DOUBLE_PI/12.;
            const FVector L(FMath::Cos(A),0,FMath::Sin(A)), R(FMath::Cos(B),0,FMath::Sin(B));
            const FVector Edge(0,Width-.023,0);
            Part[Rubber].Quad(Hub+L*.36-Edge,Hub+R*.36-Edge,Hub+R*.36+Edge,Hub+L*.36+Edge,L+R);
            for (double S : {-1.,1.})
            {
                const FVector Out(0,S,0), Center = Hub+Out*Width;
                auto Ring = [&](int32 Material, double Outer, double Inner, double Recess)
                {
                    const FVector End = Center-Out*Recess;
                    Part[Material].Quad(Center+L*Outer,Center+R*Outer,End+R*Inner,End+L*Inner,Out);
                };
                Part[Rubber].Quad(Hub+L*.36+Edge*S,Hub+R*.36+Edge*S,
                                  Center+R*.337,Center+L*.337,Out);
                Ring(Rubber,.337,.306,0.);
                Ring(Compound,.306,.289,0.);
                Ring(Rubber,.289,.239,0.);
                Ring(Metal,.239,.226,0.);
                Ring(Carbon,.226,.043,.014);
                Ring(Metal,.043,.004,.018);
            }
        }
    }

    struct FStop
    {
        double T, Lift, Approach, Release;

        explicit FStop(int32 Frame)
        {
            T = Frame/75.;
            Lift = .079*(Phase(T,.107,.224)-Phase(T,.764,.87));
            Approach = Phase(T,0.,.146);
            Release = Phase(T,.837,1.);
        }

        FVector OldWheel(double X, double Y) const
        {
            const double Pull = Phase(T,.277,.433);
            const double Carry = Phase(T,.36,.534);
            return {X+(X>0. ? 1. : -1.)*(Carry*.86+Release*.35),
                    Y+(Y>0. ? 1. : -1.)*(Pull*.676+Release*.24),
                    .36+Lift+Pull*(.15-Lift)};
        }

        void Corner(FSurface* Part, double X, double Y) const
        {
            const double End = X>0. ? 1. : -1.;
            const double Side = Y>0. ? 1. : -1.;
            const FVector Out(0,Side,0), Up = FVector::UpVector;
            const double Align = Phase(T,.424,.58), Fit = Phase(T,.56,.694);
            const double Retreat = 1.-Approach+Release;
            const FVector Old = OldWheel(X,Y);
            const FVector Fresh(X-End*(1.-Align)*.89,Y+Side*((1.-Fit)*.65+(1.-Approach)*.22),
                                .36+Lift+(1.-Fit)*(.17-Lift));
            const auto Casing=shsim::coachwork::TyreProfile::fitted(X>0.);
            FreshWheel(Part,Fresh-Out*Casing.dish,Casing.halfWidth);
            const double Work = Approach-Release;
            const FVector Take(Old.X+End*.32,Side*(1.83+.22*Retreat+.23*Phase(T,.29,.45)),0);
            const FVector FitFeet(Fresh.X-End*(.33+.42*Release),Side*(2.02+.24*Retreat-.18*Fit),0);
            const FVector TakeGrip = Old+Out*(.24+.24*(1.-Approach))+Up*(.17+.24*(1.-Approach));
            const FVector FitGrip = Fresh+Out*(.24+.55*Release)+Up*(.17+.25*Release);
            Mechanic(Part,Take,TakeGrip,Work,Work,.207,false);
            Mechanic(Part,FitFeet,FitGrip,Work,Work,.207,false);
            // Gun retracts with the outgoing tyre. Second gun seats the new nut.
            const FVector Tool = Old+Out*(.17+.41*(1.-Approach)+.13*Phase(T,.28,.36));
            Sleeve(Part[Metal],Tool,Tool+Out*.17,.044,.05);
            Part[Band].Box(Tool+Out*.222,{.066,.10,.062});
            Part[Carbon].Box(Tool+Out*.24-Up*.068,{.037,.039,.079});
            const FVector Nut = Fresh+Out*(.19+.53*Release);
            Sleeve(Part[Metal],Nut,Nut+Out*.14,.04,.046);
            Part[Band].Box(Nut+Out*.185,{.067,.074,.057});
        }

        void Jack(FSurface* Part, double End) const
        {
            const double Retreat = 1.-Approach+Release;
            const double Work = Approach-Release;
            const FVector Foot(End*((End>0. ? 2.61 : 2.26)+Retreat*.8),End*.63*Retreat,.048);
            const FVector Ahead(End,0,0);
            const FVector Pivot = Foot+Ahead*.38;
            const FVector Grip = Pivot+Ahead*(.21+Lift*3.9)+FVector(0,0,.84-Lift*3.55);
            Part[Carbon].Box(Foot+Ahead*.18,{.291,.162,.044});
            Part[Metal].Box(Foot+FVector(0,0,.044+Lift),{.12,.149,.033});
            Sleeve(Part[Metal],Foot+FVector(0,0,Lift),Pivot,.038,.043);
            Sleeve(Part[Band],Pivot,Grip,.037,.026);
            Part[Carbon].Box(Grip,{.029,.218,.029});
            for (double Side : {-1.,1.})
                Part[Carbon].Box(Pivot+FVector(0,Side*.18,.027),{.077,.044,.071});
            const FVector Feet(Grip.X+End*.48,Grip.Y-End*.44,0.);
            Mechanic(Part,Feet,Grip,.48+.36*Work,.8,.165,true);
        }
    };
}

void AShanghaiCar::UpdatePitCrew()
{
    using namespace ShanghaiService;
    if (bGarage || !Drive.run.servicing())
    {
        if (LastCrewFrame!=INDEX_NONE)
        {
            PitCrew->SetVisibility(false);
            LastCrewFrame = INDEX_NONE;
        }
        return;
    }

    // ApplyPose restored contact pose and all four wheel transforms first.
    // Lift only the visual assembly. Simulation and pit timing remain authoritative.
    constexpr double Duration = shsim::Session::serviceTicks/shsim::Session::hz;
    const int32 Frame = FMath::Clamp(FMath::FloorToInt(75.*(1.-Drive.run.serviceLeft/Duration)),0,75);
    const FStop Stop(Frame);
    const FVector JackHeight(0,0,Stop.Lift*100.);
    AddActorWorldOffset(JackHeight);
    PitCrew->SetRelativeLocation(-JackHeight);
    const auto& Setup = Drive.car.setup;
    for (int32 K=0; K<4; ++K)
    {
        const double X = K<2 ? Setup.frontArm : -Setup.rearArm;
        const double Y = Setup.track*(K%2==0 ? -.5 : .5);
        Wheels[K]->SetRelativeLocation(Stop.OldWheel(X,Y)*100.-JackHeight);
    }
    if (Frame==LastCrewFrame) return;
    const bool bEntering = LastCrewFrame==INDEX_NONE;
    LastCrewFrame = Frame;
    ShanghaiMesh::FSurface Part[NumParts];
    for (double X : {Setup.frontArm,-Setup.rearArm})
        for (double Sign : {-1.,1.})
            Stop.Corner(Part,X,Setup.track*.5*Sign);
    Stop.Jack(Part,1.);
    Stop.Jack(Part,-1.);

    const FLinearColor Suits[] = {{.019f,.047f,.113f},{.055f,.077f,.093f},{.42f,.012f,.018f}};
    const FLinearColor Trims[] = {{.99f,.208f,.011f},{.012f,.70f,.56f},{1.f,.59f,.023f}};
    const FLinearColor Tyres[] = {{.87f,.018f,.014f},{.957f,.488f,.013f},{.88f,.90f,.93f},{.017f,.77f,.21f},{.026f,.27f,1.f}};
    const FLinearColor Palette[NumParts] = {
        Suits[Drive.paint],Trims[Drive.paint],{.012f,.018f,.029f},{.86f,.91f,.95f},
        {.017f,.078f,.119f},{.33f,.40f,.47f},{.011f,.012f,.014f},Tyres[Drive.run.selected]
    };
    // Reuse section topology and material instances. No per-frame UObject
    // allocation. At most 75 mesh updates for an entire 2.5 second service.
    for (int32 I=0; I<NumParts; ++I)
    {
        if (!PitCrew->GetProcMeshSection(I))
        {
            Part[I].Upload(PitCrew,I,Paint,Palette[I]);
            continue;
        }
        PitCrew->UpdateMeshSection(I,Part[I].Positions,Part[I].Normals,
            TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>());
        if (bEntering)
            if (auto* Mat = Cast<UMaterialInstanceDynamic>(PitCrew->GetMaterial(I)))
                Mat->SetVectorParameterValue(TEXT("Color"),Palette[I]);
    }
    if (bEntering) PitCrew->SetVisibility(true);
}
