// Pause-only strategy. The service clock and the vehicle remain frozen
// while selecting tyres. A request never repairs a wheel.
Veil(.47f);
LeftShade(805,.92f);
Banner(TEXT("进站策略"));
Box(40,119,290,566,Panel);
Label(TEXT("下次换胎"),60,145,24,White);
Label(Run.servicing()?TEXT("换胎中，选胎已锁定"):Run.requested?TEXT("已预约，停车前可改选"):TEXT("选择轮胎后请求进站"),60,193,16,Soft);
Box(53,233,264,1,Rule);
Text(TEXT("单击选胎    /    M   切换"),60,247,15,Soft);
const TCHAR* Marks[]={TEXT("S"),TEXT("M"),TEXT("H"),TEXT("I"),TEXT("W")};
for(int32 I=0;I<5;++I){
    const auto R=UiLayout::tyreRow(I);
    const bool Active=Run.selected==I;
    const auto Tone=Active?InkBlue:White;
    if(Active)Box(R.x,R.y,R.w,R.h,Focus);
    Ring(84,R.y+21,11,InkBlue,14);Ring(84,R.y+21,14,Compounds[I],2);
    Text(Marks[I],84,R.y+11,16,Compounds[I],.5f,true);
    Label(Tyres[I],114,R.y+10,17,Tone);
    Text(I<3?TEXT("干地"):I==3?TEXT("湿地"):TEXT("积水"),230,R.y+12,15,Tone);
}
const bool CanBook=Run.pitRequestEnabled && !Run.servicing();
Box(40,501,290,49,CanBook?Red:Muted);
Keycap(TEXT("P"),61,513,26,1);
Label(Run.servicing()?TEXT("更换中"):!CanBook?TEXT("暖胎后可进站"):Run.requested?TEXT("取消进站"):TEXT("请求进站"),101,514,17,White);
Text(TEXT("预约胎种"),59,567,15,Soft);
Label(Tyres[Run.selected],307,565,17,White,1);
Box(54,602,262,1,Rule);Keycap(TEXT("L"),63,630,27,1);
Text(Sim.limiter?TEXT("限速已开启    80 KM/H"):TEXT("开启限速    80 KM/H"),106,633,16,Sim.limiter?Mint:White);
Box(708,181,516,431,Base);
Box(708,181,516,3,Compounds[Run.compound]);
Label(FString(TEXT("当前    /    "))+Tyres[Run.compound],750,213,22,White);
Text(FString::Printf(TEXT("湿度 %.0f%%"),Sim.wetness*100.),1188,218,17,Soft,1);
Text(TEXT("车轮"),750,267,16,Soft);
Text(TEXT("胎温"),854,267,16,Soft);
Text(TEXT("胎压 PSI"),959,267,16,Soft);
Text(TEXT("磨损"),1187,267,16,Soft,1);
const TCHAR* Corner[]={TEXT("左前"),TEXT("右前"),TEXT("左后"),TEXT("右后")};
for(int32 I=0; I<4;++I){
    const auto& Wheel=Sim.car.wheels[I];
    const float Y=301+46*I;
    const auto Warn=Wheel.failed()?Red:Wheel.leaking() || Wheel.wearPercent()>=85?Warm:White;
    Box(749,Y-7,438,1,Rule);
    Text(Corner[I],750,Y,18,Warn);
    Text(FString::Printf(TEXT("%.0f°"),Wheel.tyreTemp),854,Y,19,White);
    Text(FString::Printf(TEXT("%.1f"),Wheel.pressure),960,Y,19,Warn,0,true);
    if(Wheel.failed() || Wheel.leaking())Text(Wheel.failed()?TEXT("失压"):TEXT("漏气"),1041,Y,17,Warn);
    Text(FString::Printf(TEXT("%d%%"),Wheel.wearPercent()),1187,Y,20,Warn,1,true);
}
Text(TEXT("右键或 ESC 返回暂停页"),750,481,15,Soft);
const auto ResumeArea=UiLayout::back();
Box(ResumeArea.x,ResumeArea.y,ResumeArea.w,ResumeArea.h,Focus);
Label(TEXT("继续驾驶    ENTER"),1040,539,19,InkBlue,.5f);
