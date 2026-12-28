// Visual review only. Never rewind the simulation or its clocks, tyre sets,
// timing gates, wear and track history. No serialization or disk writes.
struct FShanghaiReplay
{
    struct FFrame {
        double Time=0.,S=0.,Speed=0.,Throttle=0.,Brake=0.;
        int32 Gear=1;
        struct FSpin {
            double Angle=0.,Omega=0.,Load=0.,Collapse=0.,Pressure=0.;
            shsim::footprint::CasingDynamics Casing;
        };
        FSpin Spin[4];
        FTransform Body,Upright[4],Controls,Flap,Opponents[5],Tyres[20];
        bool Grid=false;
    };
    static constexpr int32 Capacity=601;
    TArray<FFrame> Frames;
    int32 First=0,Count=0,View=0;
    double Time=0.,Play=0.;
    bool Still=false,Half=false,HoldBefore=false,CockpitBefore=false;
    FFrame Live{};
    const FFrame& At(int32 Id)const{return Frames[(First+Id)%Capacity];}
    void Read(AShanghaiCar& Pawn,FFrame& Out)const
    {
        const auto& Sim=Pawn.Drive;
        Out.Time=Time;Out.S=Sim.road.s;Out.Speed=Sim.car.speed;Out.Gear=Sim.car.gear;
        Out.Brake=Sim.input.brake;Out.Throttle=Sim.input.throttle;
        Out.Body=Pawn.GetActorTransform();
        Out.Controls=Pawn.SteeringWheel->GetRelativeTransform();
        Out.Flap=Pawn.RearFlap->GetRelativeTransform();
        for(int32 I=0;I<4;++I){
            const auto& W=Sim.car.wheels[I];
            Out.Spin[I]={W.rollingAngle,W.angularSpeed,W.load,W.collapse,W.pressure,W.casing};
            Out.Upright[I]=Pawn.Calipers[I]->GetRelativeTransform();
        }
        Out.Grid=Pawn.Race.showField() && Pawn.Rivals.Num()==5 && Pawn.RivalWheels.Num()==20;
        if(Out.Grid){
            for(int32 I=0;I<5;++I)Out.Opponents[I]=Pawn.Rivals[I]->GetComponentTransform();
            for(int32 I=0;I<20;++I)Out.Tyres[I]=Pawn.RivalWheels[I]->GetRelativeTransform();
        }
    }
    void Push(AShanghaiCar& Pawn,double Dt)
    {
        if(Pawn.Race.phase==shsim::RacePhase::Grid || Pawn.Drive.run.servicing()){
            Count=First=0;Time=0.;return;
        }
        Time+=FMath::Clamp(Dt,0.,.125);
        if(Count && Time-At(Count-1).Time<1./30.-1.e-6)return;
        if(Frames.IsEmpty())Frames.SetNum(Capacity);
        auto& Out=Frames[(First+Count)%Capacity];
        Read(Pawn,Out);
        if(Count==Capacity)First=(First+1)%Capacity;
        else ++Count;
    }
    void Draw(AShanghaiCar& Pawn,const FFrame& A,const FFrame& B,double Alpha)
    {
        auto Mix=[Alpha](const FTransform& Left,const FTransform& Right){
            FTransform Result;
            Result.Blend(Left,Right,Alpha);
            return Result;
        };
        Pawn.SetActorTransform(Mix(A.Body,B.Body));
        Pawn.SteeringWheel->SetRelativeTransform(Mix(A.Controls,B.Controls));
        Pawn.RearFlap->SetRelativeTransform(Mix(A.Flap,B.Flap));
        for(int32 I=0;I<4;++I){
            const auto Pivot=Mix(A.Upright[I],B.Upright[I]);
            // Recover full turns between captures from angular velocity.
            // Keep the deformed contact patch down even when video samples alias.
            const auto& Left=A.Spin[I];
            const auto& Right=B.Spin[I];
            auto Tyre=Pawn.Drive.car.wheels[I];
            const double Expected=.5*(Left.Omega+Right.Omega)*(B.Time-A.Time);
            const double Travel=Expected+std::remainder(Right.Angle-Left.Angle-Expected,2.*UE_DOUBLE_PI);
            Tyre.rollingAngle=Left.Angle+Alpha*Travel;
            Tyre.angularSpeed=FMath::Lerp(Left.Omega,Right.Omega,Alpha);
            const auto& Shape=Alpha<.5?Left:Right;
            Tyre.load=Shape.Load;Tyre.collapse=Shape.Collapse;Tyre.pressure=Shape.Pressure;
            Tyre.casing=Shape.Casing;
            Pawn.Casings[I].Update(Pawn.Wheels[I],I,Tyre,false);
            const FQuat Turn=FRotator(-FMath::RadiansToDegrees(Tyre.rollingAngle),0.,0.).Quaternion();
            Pawn.Wheels[I]->SetRelativeLocationAndRotation(Pivot.GetLocation(),Pivot.GetRotation()*Turn);
            Pawn.Calipers[I]->SetRelativeTransform(Pivot);
            Pawn.Rotors[I]->SetRelativeRotation(Turn);
            if(I<2)Pawn.Deflectors[I]->SetRelativeTransform(Pivot);
        }
        Pawn.UpdateLinkage();
        if(Pawn.Hands)Pawn.PoseForearms();
        if(A.Grid && B.Grid){
            for(int32 I=0;I<5;++I)Pawn.Rivals[I]->SetWorldTransform(Mix(A.Opponents[I],B.Opponents[I]));
            for(int32 I=0;I<20;++I)Pawn.RivalWheels[I]->SetRelativeTransform(Mix(A.Tyres[I],B.Tyres[I]));
        }
    }
};

bool AShanghaiCar::ReviewDrive(APlayerController* PC,float Dt)
{
    using UI=shsim::MenuPointer;
    if(!Tape || !Tape->Count || Race.phase==shsim::RacePhase::Grid || Drive.run.servicing() || bSettings || bPhoto || MouseUI.question || MouseUI.pit ||
       Screen!=EDriveScreen::Racing)return false;
    auto Hit=[PC](const FKey& Key){return PC->WasInputKeyJustPressed(Key);};
    const bool Enter=Hit(EKeys::F6) || (bHolding && PauseChoice==5 &&
        (Hit(EKeys::Enter)||Hit(EKeys::Gamepad_FaceButton_Bottom))) ||
        ((bHolding || Race.phase==shsim::RacePhase::Finished) && MouseUI.event==UI::Pause0+5);
    auto& History=*Tape;
    if(!bReplaying){
        if(!Enter)return false;
        History.Read(*this,History.Live);
        History.HoldBefore=bHolding;
        History.CockpitBefore=bCockpit;
        History.Play=FMath::Max(History.At(0).Time,History.At(History.Count-1).Time-10.);
        History.Still=History.Half=false;
        History.View=0;
        bReplaying=true;bHolding=true;bCockpit=false;
        ReleaseControls();FreezeSprays(true);
        AdjustCamera();
        if(GhostMesh)GhostMesh->SetHiddenInGame(true);
        MouseUI.clear();
    }else if(Hit(EKeys::Escape)||Hit(EKeys::F6)||Hit(EKeys::RightMouseButton)||
        Hit(EKeys::Gamepad_FaceButton_Right)||MouseUI.event==UI::Return){
        bReplaying=false;
        bHolding=History.HoldBefore;
        bCockpit=History.CockpitBefore;
        History.Draw(*this,History.Live,History.Live,0.);
        MouseUI.clear();PauseChoice=0;
        ApplyPose();AdjustCamera();ReleaseControls();
        return true;
    }else{
        if(Hit(EKeys::SpaceBar)||Hit(EKeys::Gamepad_FaceButton_Bottom)||MouseUI.event==UI::PlayPause){
            if(History.Play>=History.At(History.Count-1).Time){History.Play=History.At(0).Time;History.Still=false;}
            else History.Still=!History.Still;
        }
        if(Hit(EKeys::C)||Hit(EKeys::Gamepad_FaceButton_Top)||MouseUI.event==UI::Next)History.View=(History.View+1)%3;
        if(Hit(EKeys::Tab)||Hit(EKeys::Gamepad_FaceButton_Left)||MouseUI.event==UI::Slow)History.Half=!History.Half;
        const int32 N=int32(Hit(EKeys::Right)||Hit(EKeys::Gamepad_DPad_Right))-int32(Hit(EKeys::Left)||Hit(EKeys::Gamepad_DPad_Left));
        if(N)History.Play+=N;
        if(MouseUI.pressed==UI::Scrub || MouseUI.event==UI::Scrub)
            History.Play=FMath::Lerp(History.At(0).Time,History.At(History.Count-1).Time,FMath::Clamp((MouseUI.last.x-112.)/1056.,0.,1.));
        else if(!History.Still)History.Play+=Dt*(History.Half?.5:1.);
    }
    const double Start=History.At(0).Time,End=History.At(History.Count-1).Time;
    History.Play=FMath::Clamp(History.Play,Start,End);
    if(History.Play>=End)History.Still=true;
    int32 Index=0;
    while(Index+1<History.Count && History.At(Index+1).Time<=History.Play)++Index;
    const auto& A=History.At(Index);
    const auto& B=History.At(FMath::Min(History.Count-1,Index+1));
    const double Span=B.Time-A.Time;
    const double T=Span>0. && FVector::DistSquared(A.Body.GetLocation(),B.Body.GetLocation())<1800.*1800.?
        FMath::Clamp((History.Play-A.Time)/Span,0.,1.):0.;
    History.Draw(*this,A,B,T);
    if(History.View==2){
        // Fixed trackside shot per 110 m segment. Keep the camera on the
        // grass side of the pit wall, inside the local runoff width.
        const double Station=FMath::FloorToDouble(A.S/110.)*110.+74.;
        const auto Lane=Drive.track.at(Station);
        const FVector Pos((Lane.x+9.*FMath::Sin(Lane.yaw))*100.,(Lane.y-9.*FMath::Cos(Lane.yaw))*100.,
            shsim::surfaceAt(Station,-9.).z*100.+210.);
        const FVector Aim=GetActorLocation()+FVector(0.,0.,70.)-Pos;
        Camera->SetWorldLocationAndRotation(Pos,Aim.Rotation());
        Camera->SetFieldOfView(FMath::Clamp(84000./FMath::Max(1.,Aim.Size()),20.,82.));
    }else{
        Camera->SetRelativeLocationAndRotation(History.View?FVector(-824.,0.,287.):FVector(-108.,4.,151.),
            FRotator(History.View?-13.:-12.5,0.,0.));
        Camera->SetFieldOfView(History.View?74.f:88.f);
    }
    return true;
}

void AShanghaiCar::RecordReview(double Dt)
{
    if(Tape)Tape->Push(*this,Dt);
}
