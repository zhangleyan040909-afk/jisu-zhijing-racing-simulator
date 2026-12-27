// Draw in the same safe area and type family used by the garage and opening.
const auto& R=Car->Race;
const auto& V=Sim.car;
const bool RaceOn=R.showField(), Grid=R.phase==shsim::RacePhase::Grid;
const bool VSC=R.safetyLeft>0.;
const FLinearColor Team=TeamColours[Sim.paint];
const bool InPit=Run.servicing()||Sim.lane()||Run.requested||Run.missedBox||Sim.limiter;
if(RaceOn){
    Box(383,28,514,60,Base);Box(383,28,4,60,VSC?Warm:Team);
    Text(FString::Printf(TEXT("P%d"),R.position),409,35,36,White,0,true);
    Text(TEXT("/ 6"),466,50,16,Soft,0,true);
    Text(FString::Printf(TEXT("LAP  %d / %d"),R.lap,shsim::RaceControl::laps),546,47,18,White,0,true);
    const FString Timing=VSC?FString::Printf(TEXT("VSC   80 km/h   %.1f s"),R.safetyLeft):Clock(R.elapsed);
    Text(Timing,876,45,VSC?17:21,VSC?Warm:White,1,true);
    if(Grid){
        Box(392,99,496,74,Base);
        Sprint(400,109,184);
        Box(585,114,1,44,Muted);
        for(int32 I=0;I<5;++I) {
            const float X=607+54*I;
            Box(X,111,44,22,I<R.lights?Red:FLinearColor(.09f,.013f,.012f));
        }
        Text(TEXT("保持油门    等待熄灯"),740,140,16,White,.5f);
    }
}
if(R.phase==shsim::RacePhase::Qualifying) {
    Box(405,28,470,58,Base);
    Sprint(415,32,178);
    Box(603,44,2,25,Ember);
    Text(Run.valid?TEXT("排位赛     /     计时圈"):TEXT("排位赛     /     本圈无效"),738,45,17,Run.valid?White:Warm,.5f);
}
// Compact gear repeater remains in view even when steering across the display.
Box(1012,575,235,115,Base); Box(1012,575,235,3,Team);
Text(FString::Printf(TEXT("%03.0f"),V.speed*3.6),1029,584,47,White,0,true);
Text(TEXT("KM/H"),1125,613,13,Soft,0,true);
Text(FString::Printf(TEXT("%d"),V.gear),1226,581,49,Team,1,true);
Text(FString::Printf(TEXT("%05.0f   RPM"),V.rpm),1030,643,15,Soft,0,true);
Box(1030,669,198,4,Muted);
Box(1030,669,198*FMath::Clamp(V.rpm/13000.,0.,1.),4,V.rpm>11200.?Red:Team);
// The mirrors occupy the lower corners above the tyre and gear displays.
const bool Seated=Car->InCockpit();
const float EnergyY=Seated?(Car->HasTelemetry()?169.f:222.f):501.f;
const float EnergyX=Seated && Car->HasTelemetry()?844.f:1012.f;
Box(EnergyX,EnergyY,235,Seated && Car->HasTelemetry()?50.f:65.f,Base);
Text(V.drsOpen?TEXT("DRS  开启"):Sim.drsAvailable?TEXT("DRS  就绪"):TEXT("DRS  关闭"),EnergyX+17,EnergyY+10,15,V.drsOpen?Mint:Soft);
Text(FString::Printf(TEXT("ERS   %.0f%%"),V.ersCharge*100.),EnergyX+216,EnergyY+11,15,White,1,true);
Box(EnergyX+17,EnergyY+38,199,5,Muted);Box(EnergyX+17,EnergyY+38,199*FMath::Clamp(V.ersCharge,0.,1.),5,Mint);
if(!InPit && Car->WheelMenu<=0.f) {
    const float PedalsY=Seated?167.f:485.f;
    Box(30,PedalsY,237,86,Base);
    Text(Models[Sim.paint],46,PedalsY+10,17,Team,0,true);
    Text(FString::Printf(TEXT("湿度   %.0f%%"),Sim.wetness*100.),250,PedalsY+10,15,Soft,1);
    auto Bar=[&](float Y,const TCHAR* Name,double Amount,FLinearColor Ink){
        Text(Name,46,Y-7,13,White);
        Box(93,Y,156,5,Muted);Box(93,Y,156*FMath::Clamp(Amount,0.,1.),5,Ink);
    };
    Bar(PedalsY+46,TEXT("油门"),Sim.input.throttle,Mint);
    Bar(PedalsY+67,TEXT("刹车"),Sim.input.brake,Red);
    const float Axis=FMath::Clamp(float(Sim.input.steer),-1.f,1.f);
    Box(93,PedalsY+81,156,2,Muted);
    Box(170,PedalsY+78,2,7,Soft);
    Box(169+77*Axis,PedalsY+78,4,7,Mint);
}
if(Car->HasTelemetry()){
    if(!Car->bHolding && R.phase!=shsim::RacePhase::Finished){
        const TCHAR* Profiles[]={TEXT("柔和"),TEXT("渐进"),TEXT("快速")};
        const bool Digital=Sim.input.steeringSource==shsim::SteeringSource::Keys;
        const FString SourceLabel=Digital?FString::Printf(TEXT("键盘 %s     %.0f ms"),Profiles[Sim.keyResponse],Sim.keyHoldSeconds()*1000.):
            Sim.input.steeringSource==shsim::SteeringSource::Stick?TEXT("手柄"):Sim.input.steeringSource==shsim::SteeringSource::Rim?TEXT("方向盘"):TEXT("转向");
        Box(453,612,374,58,Base);
        Text(SourceLabel,470,620,15,Soft);
        Text(FString::Printf(TEXT("前轮    %+.2f°"),FMath::RadiansToDegrees(V.steering)),810,619,16,White,1);
        const float Axis=FMath::Clamp(float(Sim.input.steer),-1.f,1.f);
        Box(470,651,340,4,Muted);
        if(FMath::Abs(Axis)>.0001f) Box(640+FMath::Min(0.f,Axis)*170,651,FMath::Abs(Axis)*170,4,Mint);
        Box(639,647,2,12,Soft);
    }
    Box(936,221,311,234,Base);Box(936,221,4,30,Red);
    Text(TEXT("实时遥测     /     CSV"),950,228,16,White);
    Text(TEXT("胎温     盘温      PSI      磨损     滑移"),995,258,14,Soft);
    const TCHAR* Axle[]={TEXT("FL"),TEXT("FR"),TEXT("RL"),TEXT("RR")};
    for(int32 I=0;I<4;++I){
        const auto& Tyre=V.wheels[I];
        const float Y=284+25*I;
        Text(Axle[I],950,Y,14,Tyre.brakeLock>.55?Warm:Soft,0,true);
        Text(FString::Printf(TEXT("%.0f"),Tyre.tyreTemp),1021,Y,14,White,1,true);
        Text(FString::Printf(TEXT("%.0f"),Tyre.brakeTemp),1070,Y,14,Tyre.brakeTemp>900?Warm:White,1,true);
        Text(FString::Printf(TEXT("%.1f"),Tyre.pressure),1117,Y,14,White,1,true);
        Text(FString::Printf(TEXT("%.0f%%"),Tyre.wear*100.),1170,Y,14,White,1,true);
        Text(FString::Printf(TEXT("%+.0f%%"),Tyre.slipRatio*100.),1231,Y,14,Tyre.brakeLock>.55?Warm:White,1,true);
    }
    Text(FString::Printf(TEXT("底板  %.0f mm      触底  %.0f%%"),V.floorHeight*1000.,V.floorContact*100.),951,391,15,Mint);
    Box(951,416,279,1,Muted);
    Text(FString::Printf(TEXT("限滑  %+.0f Nm"),V.diffTorque),951,424,14,Soft);
    Text(FString::Printf(TEXT("轮速差  %+.1f rad/s"),V.wheels[3].angularSpeed-V.wheels[2].angularSpeed),1231,424,14,White,1);
}
if(!Grid && !InPit && Car->WheelMenu<=0.f && !Car->bHolding && Sim.wetness>.31 && Run.compound<3){
    const float WetY=Seated?263.f:236.f;
    Box(30,WetY,245,36,Base);
    Text(Sim.wetness>.68?TEXT("积水较深    M  选择全雨胎"):TEXT("赛道湿滑    M  选择半雨胎"),44,WetY+9,15,Warm);
}
if(R.phase==shsim::RacePhase::Finished || Car->bHolding){
    const bool Done=R.phase==shsim::RacePhase::Finished;
    Veil(.61f);
    if(Done) Sprint(480,77,320);
    Box(374,177,532,366,Base);
    Box(374,177,532,5,Team);
    Text(Done?TEXT("比赛结束"):TEXT("驾驶暂停"),410,209,32,White);
    Text(Done?FString::Printf(TEXT("P%d   /   6"),R.position):FString(Models[Sim.paint]),870,212,27,Team,1,true);
    Box(411,268,458,1,Muted);
    if(Done){
        Text(FString::Printf(TEXT("比赛用时      %s"),*Clock(R.finishTime)),411,298,21,White);
        Text(FString::Printf(TEXT("发车   P%d       进站   %d       接触   %d"),R.gridPosition,Run.stops,R.contacts),411,350,18,Soft);
        Text(FString::Printf(TEXT("最快单圈      %s"),Run.bestLap>0?*Clock(Run.bestLap):TEXT("--:--.---")),411,396,18,Soft);
    }else{
        Text(TEXT("左 SHIFT   能量释放      空格   DRS"),411,294,18,White);
        Text(TEXT("M   选胎       P   请求进站       L   限速"),411,335,18,Soft);
        Text(TEXT("N   天气       K   虚拟安全车    H   遥测"),411,376,18,Soft);
        Text(TEXT("F2   设置      F3   摄影      F   镜头惯性"),411,417,18,Soft);
    }
    Box(411,461,458,1,Muted);
    Text(Done?TEXT("5    再赛一场"):TEXT("ESC    继续"),411,487,18,White);
    Text(TEXT("G    返回车库"),869,487,18,White,1);
}
