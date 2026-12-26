// DrawHUD local coordinates are in 1280x720 design pixels.
const float Mid=Canvas->SizeX*.5f;
auto Label=[&](float Left,float Top,const FString& Value,FLinearColor Ink,float Font=1.f){
    DrawText(Value,Ink,Left,Top,GEngine->GetMediumFont(),Font*Scale);
};
const auto& Engine=Sim.car;
const float RightX=Canvas->SizeX-267*Scale;
const float BaseY=Bottom-2*Scale;
DrawRect(Panel,RightX,BaseY,249*Scale,100*Scale);
Label(RightX+12*Scale,BaseY+7*Scale,FString::Printf(TEXT("ERS   %3.0f%%      %+.0f kW"),
    Engine.ersCharge*100.,Engine.ersPower),Accent,1.08f);
DrawRect(FLinearColor(.13f,.18f,.2f),RightX+12*Scale,BaseY+32*Scale,220*Scale,4*Scale);
DrawRect(Accent,RightX+12*Scale,BaseY+32*Scale,220*Scale*Engine.ersCharge,4*Scale);
Label(RightX+12*Scale,BaseY+44*Scale,
    FString::Printf(TEXT("DRS  %s      WET  %02.0f%%"),Engine.drsOpen?TEXT("OPEN"):Sim.drsAvailable?TEXT("READY"):TEXT("OFF"),100.*Sim.wetness),
    Engine.drsOpen?Accent:FLinearColor::White);
Label(RightX+12*Scale,BaseY+72*Scale,TEXT("SHIFT  Boost     SPACE  DRS"),FLinearColor::White,.92f);

if(Race.showField())
{
    const bool bVSC=Race.safetyLeft>0.;
    DrawRect(Panel,Mid-126*Scale,16*Scale,252*Scale,62*Scale);
    Label(Mid-110*Scale,20*Scale,FString::Printf(TEXT("P%d / 6       LAP %d / %d"),Race.position,Race.lap,shsim::RaceControl::laps),
          FLinearColor::White,1.39f);
    const FString Detail=bVSC?FString::Printf(TEXT("VSC    80 KM/H    %.1f s"),Race.safetyLeft):
        FString::Printf(TEXT("GRID %d      RACE  %06.2f"),Race.gridPosition,Race.elapsed);
    Label(Mid-110*Scale,52*Scale,Detail,bVSC?Caution:Accent,1.02f);
    if(Race.phase==RacePhase::Grid)
    {
        DrawRect(Panel,Mid-130*Scale,88*Scale,260*Scale,67*Scale);
        for(int32 I=0;I<5;++I)
        {
            const float Left=Mid+(I*48-115)*Scale;
            DrawRect(I<Race.lights?FLinearColor(1.f,.008f,.003f):FLinearColor(.11f,.045f,.045f),Left,99*Scale,37*Scale,21*Scale);
        }
        Label(Mid-110*Scale,129*Scale,TEXT("HOLD THROTTLE    /    STAND BY"),FLinearColor::White,.92f);
    }
}
if(Car->HasTelemetry())
{
    const float X=Canvas->SizeX-297*Scale;
    DrawRect(Panel,X,226*Scale,279*Scale,192*Scale);
    Label(X+12*Scale,234*Scale,TEXT("LIVE DATA     /     CSV   REC"),Accent,1.08f);
    Label(X+12*Scale,261*Scale,TEXT("       TYRE     BRAKE    PSI     WEAR"),FLinearColor::White,.90f);
    const TCHAR* Axles[]={TEXT("FL"),TEXT("FR"),TEXT("RL"),TEXT("RR")};
    for(int32 I=0;I<4;++I)
    {
        const auto& W=Engine.wheels[I];
        Label(X+12*Scale,(284+I*23)*Scale,FString::Printf(TEXT("%s     %3.0f C     %4.0f C    %2.1f    %2.0f%%"),
            Axles[I],W.tyreTemp,W.brakeTemp,W.pressure,W.wear*100.),W.brakeTemp>900?Caution:FLinearColor::White,.91f);
    }
    Label(X+12*Scale,385*Scale,FString::Printf(TEXT("FLOOR   %.0f mm       H   Hide"),Engine.floorHeight*1000.),Accent);
}
if(Car->IsPausedDrive() || Race.phase==RacePhase::Finished)
{
    const bool bDone=Race.phase==RacePhase::Finished;
    const float X=Mid-238*Scale, Y=Canvas->SizeY*.5f-132*Scale;
    DrawRect(FLinearColor(.005f,.009f,.015f,.52f),0,0,Canvas->SizeX,Canvas->SizeY);
    DrawRect(Panel,X,Y,476*Scale,264*Scale);
    DrawRect(Accent,X,Y,476*Scale,4*Scale);
    Label(X+24*Scale,Y+24*Scale,bDone?FString::Printf(TEXT("FINISH     /     P%d"),Race.position):FString(TEXT("SESSION PAUSED")),Accent,1.8f);
    if(bDone)
    {
        Label(X+24*Scale,Y+84*Scale,FString::Printf(TEXT("Total     %.3f s      /      Grid  P%d"),Race.finishTime,Race.gridPosition),FLinearColor::White,1.28f);
        Label(X+24*Scale,Y+130*Scale,FString::Printf(TEXT("Stops   %d         Contacts   %d"),Run.stops,Race.contacts),FLinearColor::White,1.14f);
        Label(X+24*Scale,Y+206*Scale,TEXT("5    Race again               G    Garage"),Accent,1.14f);
    }
    else
    {
        Label(X+24*Scale,Y+84*Scale,TEXT("SHIFT   ERS       SPACE   DRS       H   Telemetry"),FLinearColor::White,1.03f);
        Label(X+24*Scale,Y+120*Scale,TEXT("N   Weather       K   Virtual safety car"),FLinearColor::White,1.03f);
        Label(X+24*Scale,Y+156*Scale,TEXT("P   Box      M   Compound      L   Limiter"),FLinearColor::White,1.03f);
        Label(X+24*Scale,Y+206*Scale,TEXT("ESC   Resume                  G   Garage"),Accent,1.16f);
    }
}
