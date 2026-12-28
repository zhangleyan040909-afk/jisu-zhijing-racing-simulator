// The tyre panel and the telemetry panel share the same side of the HUD.
const bool Strategy=Car->WheelMenu>0.f;
const FLinearColor Signal(.82f,.024f,.016f), Yellow(1.f,.61f,.006f);
auto TyreIcon=[&](int32 Index,float X,float Y,float Radius){
    const TCHAR* Mark[]={TEXT("S"),TEXT("M"),TEXT("H"),TEXT("I"),TEXT("W")};
    const auto Color=Index==1?Yellow:Compounds[Index];
    Ring(X,Y,Radius,Color,3);
    Text(Mark[Index],X,Y-.76f*Radius,Radius*1.27f,Color,.5f,true);
};
auto LimitSign=[&](float X,float Y){
    // Solid circular backing so the limit remains legible on every material.
    for(int32 J=-14;J<=14;++J){
        const float DX=FMath::Sqrt(225.f-J*J);
        Box(X-DX,Y+J,DX*2,1.1f,White);
    }
    Ring(X,Y,15.5f,Signal,4);
    Text(FString::FromInt(FMath::RoundToInt(shsim::Session::pitLimit*3.6)),X,Y-10,17,InkBlue,.5f,true);
};
if(Run.servicing()){
    constexpr double Duration=shsim::Session::serviceTicks/shsim::Session::hz;
    const float Progress=FMath::Clamp(1.-Run.serviceLeft/Duration,0.,1.);
    Box(390,33,500,90,Base);
    Box(390,33,500,4,Yellow);
    LimitSign(428,77);
    const double Brake=Sim.brakeDemand;
    Label(Brake>.02?TEXT("保持制动"):TEXT("自动驻车"),463,48,23,White);
    Text(TEXT("换胎中，轮胎选择已锁定"),463,83,15,Soft);
    Text(FString::Printf(TEXT("%.1f s"),Run.serviceLeft),870,43,42,White,1,true);
    Box(390,116,500,7,Muted);
    Box(390,116,500*Progress,7,Mint);
    Box(44,598,164,70,Base);
    TyreIcon(Run.selected,80,633,17);
    Text(TEXT("正在安装"),115,609,14,Soft);
    Label(Tyres[Run.selected],115,631,20,White);
    Box(44,668,164,37,Fade(InkBlue,.67f));
    Text(FString::Printf(TEXT("换胎时间    %.1f s"),Duration),59,678,15,White);
    Box(1042,609,194,57,Base);
    Keycap(TEXT("S"),1061,623,26,1);
    Label(Brake>.02?TEXT("制动中"):TEXT("已松开"),1099,625,16,White);
    Text(FString::Printf(TEXT("%.0f%%"),100*Brake),1217,623,18,White,1,true);
    Box(1042,662,194,4,Muted);
    Box(1042,662,194*Brake,4,Signal);
} else {
    if(Strategy){
        Box(40,126,290,558,Base);
        Box(40,126,290,48,Fade(White,.08f));
        Box(40,126,5,48,Signal);
        Label(TEXT("进站策略"),64,138,20,White);
        Text(Run.requested?TEXT("已确认"):TEXT("待确认"),310,143,14,Run.requested?Mint:Soft,1);
        TyreIcon(Run.compound,77,206,17);
        Label(Tyres[Run.compound],106,183,17,White);
        const TCHAR* Corner[]={TEXT("左前"),TEXT("右前"),TEXT("左后"),TEXT("右后")};
        int32 Worst=0;
        auto Severity=[](const shsim::WheelState& Wheel){return (Wheel.failed()?300:Wheel.leaking()?150:0)+Wheel.wearPercent();};
        for(int32 I=1;I<4;++I)if(Severity(Sim.car.wheels[I])>Severity(Sim.car.wheels[Worst]))Worst=I;
        const auto& Wheel=Sim.car.wheels[Worst];
        Text(FString::Printf(TEXT("%s %s %d%%"),Corner[Worst],Wheel.failed()?TEXT("失压"):Wheel.leaking()?TEXT("漏气"):TEXT("磨损"),
            Wheel.wearPercent()),106,209,14,Wheel.failed()?Red:Severity(Wheel)>=85?Warm:Soft);
        Text(FString::Printf(TEXT("湿度 %.0f%%"),Sim.wetness*100.),311,195,14,White,1);
        Box(52,238,266,1,Muted);
        Text(TEXT("回车确定   ESC 收起"),61,249,15,Soft);
        Keycap(TEXT("M"),247,246,27,1);
        Text(TEXT("切换"),282,250,14,Soft);
        for(int32 I=0;I<5;++I){
            const float Y=UiLayout::tyreRow(I).y;
            const bool Active=Car->TyrePreview==I;
            if(Active){
                Box(52,Y,266,42,FLinearColor(.92f,.9f,.86f));
                Ring(84,Y+21,9,InkBlue,16);
                Segment(283,Y+21,289,Y+27,InkBlue,2.6f);
                Segment(289,Y+27,298,Y+15,InkBlue,2.6f);
            }
            TyreIcon(I,84,Y+21,13);
            Label(Tyres[I],114,Y+10,17,Active?InkBlue:White);
            Text(I<3?TEXT("干地"):I==3?TEXT("湿地"):TEXT("积水"),212,Y+11,15,Active?InkBlue:Soft);
        }
        Box(40,501,290,49,Run.pitRequestEnabled?Signal:Muted);
        Keycap(TEXT("P"),61,513,26,1);
        Label(!Run.pitRequestEnabled?TEXT("暖胎后可进站"):Run.requested?TEXT("取消进站"):TEXT("请求进站"),101,514,17,White);
        if(Run.pitRequestEnabled){
            Segment(289,526,305,526,White,2);
            Segment(298,519,305,526,White,2);
            Segment(305,526,298,533,White,2);
        }
        Text(Run.requested?TEXT("已预约"):TEXT("预选轮胎"),59,567,15,Soft);
        Label(Tyres[Run.selected],307,565,17,White,1);
        Box(54,602,262,1,Muted);
        LimitSign(72,643);
        Keycap(TEXT("L"),106,631,26,1);
        Text(Sim.limiter?TEXT("限速已开启"):TEXT("开启限速"),147,634,16,Sim.limiter?Mint:White);
    }
    FString Goal;
    const bool TooFast=Run.inLimitZone() && Sim.car.speed>shsim::Session::pitLimit+.01;
    if(TooFast) Goal=Sim.limiter?TEXT("维修区超速     S   立即减速"):TEXT("维修区超速     S   立即减速     L   开启限速器");
    else if(Run.missedBox && Sim.lane()) Goal=TEXT("错过停车位     P   重新请求进站");
    else if(Run.requested && Sim.lane() && Sim.road.s>5000 && Sim.road.s<=shsim::Session::boxS+4.) {
        Goal=FString::Printf(TEXT("距车位  %+.1f m     横向偏差  %+.1f m    /    S   制动"),
            shsim::Session::boxS-Sim.road.s,Sim.road.offset-shsim::Session::boxOffset);
    }
    else if(Sim.lane() && Sim.road.s>=150. && Sim.road.s<240) Goal=TEXT("向左并线     L   解除限速器");
    else if(Sim.lane()) Goal=Sim.limiter?TEXT("维修区限速 80 km/h     W   加速     S   制动"):TEXT("维修区限速 80 km/h     L   开启限速器");
    else if(Sim.limiter) Goal=TEXT("L    解除维修区限速器");
    else if(Run.requested) Goal=FString::Printf(TEXT("进站   /   %s      右侧入口  %.0f m      L   限速"),Tyres[Run.selected],
        FMath::Fmod(5050.-Sim.road.s+shsim::Circuit::Length,shsim::Circuit::Length));
    else if(Step==Phase::Box) Goal=TEXT("轮胎策略     M   选中性胎  回车确认     P   请求进站");
    else if(Step==Phase::WarmUp) Goal=TEXT("暖胎圈     逐步加速，过计时线后开始计时");
    else if(Step==Phase::Complete && Run.clock-Sim.prologue.phaseStart<10) Goal=TEXT("序章完成   ·   第一圈      继续自由驾驶");
    else if(Step==Phase::Timed && Run.clock-Sim.prologue.phaseStart<12.) Goal=TEXT("计时开始     完成一个计时圈");
    else if(!Sim.running) Goal=TEXT("W   加速     S   制动     A / D   转向     C   视角");
    if(!Goal.IsEmpty() && (Tutorial || Sim.lane() || Sim.limiter || Run.requested || Run.missedBox)){
        Box(359,34,562,45,Base);
        Text(Goal,640,45,18,TooFast?Warm:White,.5f);
    }
}
