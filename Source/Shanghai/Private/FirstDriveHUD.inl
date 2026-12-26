void AShanghaiHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* Car=Cast<AShanghaiCar>(GetOwningPawn());
    if(!Car || !Canvas || !GEngine) return;
    using S=EDriveScreen;
    const auto Screen=Car->Screen;
    const auto& Sim=Car->Drive;
    const auto& Run=Sim.run;
    if(!Han) {
        auto NewFace=[this](const TCHAR* Face){
            UFont* Font=NewObject<UFont>(this);
            Font->FontCacheType=EFontCacheType::Runtime;
            Font->LegacyFontSize=28;
            Font->LegacyFontName=FName(TEXT("Regular"));
            FString Dir=FPaths::EngineContentDir()/TEXT("Slate/Fonts");
            auto& Family=Font->GetMutableInternalCompositeFont();
            Family.DefaultTypeface.Fonts.Emplace(Font->LegacyFontName,Dir/Face,EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
            Family.FallbackTypeface.Typeface.Fonts.Emplace(Font->LegacyFontName,Dir/TEXT("DroidSansFallback.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
            return Font;
        };
        Han=NewFace(TEXT("Roboto-Medium.ttf"));
        Latin=NewFace(TEXT("Roboto-BlackItalic.ttf"));
        Symbol=UKismetRenderingLibrary::ImportFileAsTexture2D(this,FPaths::ProjectContentDir()/TEXT("Brand/Logo.png"));
    }
    float W=Canvas->SizeX,H=Canvas->SizeY;
    const float K=FMath::Min(W/1280.f,H/720.f);
    if(K<=0) return;
    const float OX=W*.5f-640*K, OY=H*.5f-360*K;
    const FLinearColor White(.97f,.97f,.97f), Soft(.61f,.65f,.72f), Red(1.f,.044f,.019f), Warm(1.f,.55f,.13f), Mint(.20f,.96f,.69f);
    const FLinearColor Base(.003f,.005f,.011f,.91f), Muted(.22f,.24f,.28f,.76f);
    auto Fade=[](FLinearColor Ink,float A){Ink.A*=FMath::Clamp(A,0.f,1.f);return Ink;};
    auto Box=[&](float X,float Y,float Width,float Height,FLinearColor Color) {
        DrawRect(Color,X*K+OX,Y*K+OY,Width*K,Height*K);
    };
    auto Text=[&](const FString& Str,float X,float Y,float Size,FLinearColor Ink,float Align=0.f,bool Bold=false) {
        UFont* Font=Bold?Latin.Get():Han.Get();
        float Scale=Size*K/37.f;
        float Wid=0,Hei=0;
        if(Align>0.f) GetTextSize(Str,Wid,Hei,Font,Scale);
        DrawText(Str,Ink,OX+X*K-Wid*Align,OY+Y*K,Font,Scale);
    };
    auto SymbolAt=[&](float X,float Y,float Size,float Alpha) {
        if(Symbol) DrawTexture(Symbol,OX+K*X,OY+K*Y,K*Size,K*Size*.5625f,0,0,1,1,Fade(White,Alpha));
    };
    auto Veil=[&](float A){DrawRect(FLinearColor(.001f,.001f,.002f,FMath::Clamp(A,0.f,1.f)),0,0,W,H);};
    auto Tint=[&](float Width) {
        DrawRect(Base,0,0,OX+Width*K,H);
        for(int32 I=0;I<80;++I) DrawRect(Fade(Base,1.f-I/80.f),OX+(Width+I*3.f)*K,0,3.2f*K,H);
    };
    const TCHAR* Cars[]={TEXT("INDIGO"),TEXT("SILVER"),TEXT("SCARLET")};
    const TCHAR* Traits[]={TEXT("均衡调校"),TEXT("低阻调校"),TEXT("高下压力")};
    const TCHAR* Tyres[]={TEXT("软胎"),TEXT("中性胎"),TEXT("硬胎")};
    const FLinearColor Compounds[]={Red,Warm,White};
    auto Clock=[](double V)->FString{
        int32 T=FMath::RoundToInt(FMath::Clamp(V,0.,36000.)*1000.);
        return FString::Printf(TEXT("%02d:%02d.%03d"),T/60000,T/1000%60,T%1000);
    };
    if(Screen==S::Opening || Screen==S::Walk || Screen==S::Power)
    {
        const float T=Car->Intro;
        auto Ramp=[&](float A,float B) {return FMath::SmoothStep(A,B,T);};
        const float Bars=1-Ramp(31,37);
        DrawRect(FLinearColor::Black,0,0,W,(OY+44*K)*Bars);
        DrawRect(FLinearColor::Black,0,H-(OY+44*K)*Bars,W,(OY+44*K)*Bars);
        if(Screen==S::Opening)
        {
            Veil(1-Ramp(4.6f,9.5f));
            float End=1-Ramp(6.5f,9.f);
            if(End>.001f) {
                SymbolAt(551,164,178,End*Ramp(2.55f,3.72f));
                const float A=Ramp(.32f,1.76f)*End,B=Ramp(2.1f,3.2f)*End;
                Text(TEXT("上 海"),530,307,61,Fade(White,A),1);
                Text(TEXT("•"),562,299,72,Fade(Red,Ramp(1.6f,2.05f)*End),.5f);
                Text(TEXT("极 速 之 境"),593,307,61,Fade(White,B));
                Text(TEXT("P R O J E C T      S H A N G H A I"),640,405,17,Fade(Soft,B),.5f,true);
            }
            const float Cap=Ramp(8,9.4f)*(1-Ramp(12.4f,13.7f));
            Box(68,540,4,58,Fade(Red,Cap));
            Text(TEXT("上海国际赛车场"),89,533,30,Fade(White,Cap));
            Text(TEXT("SHANGHAI   /   06:12   CST"),90,577,14,Fade(White,Cap),0,true);
            Veil(Ramp(13.6f,14.f)*(1-Ramp(14.f,14.56f)));
        } else {
            Veil((1-Ramp(22.f,22.65f))+Ramp(29.7f,30.37f)*(1-Ramp(30.59f,31.56f)));
            const float A=Ramp(30.14f,30.44f)*(1-Ramp(31.08f,31.68f));
            Text(TEXT("•"),640,354,50,Fade(Red,A),.5f);
        }
        if(!Car->bTrailer && T>3.f) Text(TEXT("空格   /   跳过"),1227,680,15,Soft,1.f);
        return;
    }
    if(Screen==S::Quit)
    {
        Veil(.74f);
        Box(430,258,420,206,Base);
        Text(TEXT("退出游戏？"),640,295,32,White,.5f);
        for(int32 I=0;I<2;++I){
            Box(468+I*174,369,168,54,Car->QuitIndex==I?Red:Muted);
            Text(I?TEXT("退出"):TEXT("取消"),552+I*174,383,19,White,.5f);
        }
        return;
    }
    if(Screen!=S::Racing)
    {
        const bool Wide=Screen==S::Options || Screen==S::Record;
        if(!Car->bGarage) Veil(.48f);
        Tint(Wide?527.f:321.f);
        SymbolAt(51,49,88,1);
        Text(TEXT("上海 · 极速之境"),151,53,25,White);
        Text(TEXT("PROJECT   SHANGHAI"),152,87,11,Soft,0,true);
        Box(55,124,Wide?478:296,1,Muted);
        auto Item=[&](const TCHAR* Label,int32 I,int32 Focus,float Y,float Line){
            bool Active=I==Focus;
            if(Active){Box(54,Y,302,Line-4,Fade(Red,.94f));Box(54,Y,4,Line-4,White);}
            Text(FString::Printf(TEXT("%02d"),I+1),73,Y+13,14,Active?White:Soft,0,true);
            Text(Label,117,Y+8,21,Active?White:Soft);
            if(Active) Text(TEXT(">"),331,Y+9,19,White,1,true);
        };
        if(Screen==S::Home)
        {
            const TCHAR* Labels[]={Car->bFinished?TEXT("重温序章"):TEXT("序章 · 第一圈"),TEXT("单圈计时"),TEXT("自由练习"),TEXT("后直道练习"),TEXT("进站演练"),TEXT("驾驶记录"),TEXT("游戏设置"),TEXT("退出游戏")};
            Text(TEXT("上海国际赛车场    /    5.451 km"),57,149,15,Soft);
            for(int32 I=0;I<8;++I) Item(Labels[I],I,Car->MenuIndex,197+47*I,47);
            Text(TEXT("方向键  选择      ENTER  确认"),56,630,15,White);
            Text(TEXT("FIRST DRIVE     /     1.0.0 RC1"),56,664,13,Soft,0,true);
        }
        if(Screen==S::Pause)
        {
            Text(TEXT("已暂停"),55,164,36,White);
            const TCHAR* Labels[]={TEXT("继续驾驶"),TEXT("重新开始"),TEXT("游戏设置"),TEXT("返回车库"),TEXT("退出游戏")};
            for(int32 I=0;I<5;++I) Item(Labels[I],I,Car->PauseIndex,248+I*48,48);
            Text(TEXT("ESC   /   返回赛道"),57,642,16,Soft);
        }
        if(Screen==S::Select)
        {
            const TCHAR* Modes[]={TEXT("单圈计时"),TEXT("后直道练习"),TEXT("进站演练"),TEXT("序章 · 第一圈"),TEXT("自由练习")};
            Text(Modes[Car->Practice],55,150,31,White);
            Text(TEXT("01     /     SELECT YOUR CAR"),57,195,13,Soft,0,true);
            for(int32 I=0;I<3;++I) {
                float Y=222+60*I;
                bool Active=I==Sim.paint;
                if(Active){Box(54,Y,311,53,FLinearColor(.10f,.112f,.145f,.86f));Box(54,Y,4,53,Red);}
                Text(Cars[I],72,Y+10,25,Active?White:Soft,0,true);
                Text(Traits[I],345,Y+15,16,Active?White:Soft,1.f);
            }
            Box(54,418,311,1,Muted);
            int32 C=Car->Practice==2?1:Car->RaceTyre;
            Text(Car->bFirstDrive || Car->Practice==2 ? TEXT("起步轮胎"):TEXT("起步轮胎    [ M ]"),57,436,17,White);
            Text(Tyres[C],345,435,18,Compounds[C],1);
            Text(Car->bFirstDrive?TEXT("无线电确认后，驾驶赛车驶出维修区。"):TEXT("A / D    切换赛车"),57,477,15,Soft);
            Box(54,512,312,54,Red);
            Text(Car->bFirstDrive?TEXT("进入座舱"):TEXT("开始驾驶"),74,524,22,White);
            Text(TEXT("ENTER  >"),344,529,15,White,1,true);
            Text(TEXT("Q / E  环绕     滚轮  缩放     B  白模"),57,591,15,White);
            Text(TEXT("ESC  主菜单"),57,635,16,Soft);
        }
        if(Screen==S::Record)
        {
            Text(TEXT("驾驶记录"),61,155,33,White);
            Text(TEXT("最佳有效圈    /    5.451 km"),63,223,17,Soft);
            for(int32 I=0;I<3;++I) {
                Box(62,263+I*57,461,1,Muted);
                Text(Cars[I],62,277+I*57,24,White,0,true);
                Text(Car->BestTimes[I]>0?Clock(Car->BestTimes[I]):FString(TEXT("--:--.---")),516,277+I*57,24,Mint,1,true);
            }
            Text(FString::Printf(TEXT("累计里程     %.2f km"),Car->TotalDistance),62,460,19,White);
            Text(FString::Printf(TEXT("有效圈数     %.0f                换胎次数     %.0f"),Car->Laps,Car->Stops),62,505,19,White);
            Text(Car->bFinished?TEXT("已完成序章 · 第一圈"):TEXT("完成首次进站换胎，结束序章"),62,552,17,Soft);
            Text(TEXT("ESC   返回车库"),62,642,17,Soft);
        }
        if(Screen==S::Options)
        {
            const TCHAR* Labels[]={TEXT("画质"),TEXT("帧率上限"),TEXT("声音"),TEXT("工程师字幕"),TEXT("赛道地图"),TEXT("座舱振动"),TEXT("方向盘与手柄反馈"),TEXT("显示模式"),TEXT("返回")};
            auto Yes=[](bool Value){return Value?TEXT("开启"):TEXT("关闭");};
            auto* Settings=GEngine->GetGameUserSettings();
            const TCHAR* Values[]={Car->Quality==0?TEXT("流畅"):Car->Quality==1?TEXT("均衡"):TEXT("精细"),
                Car->FrameLimit==0?TEXT("30 FPS"):Car->FrameLimit==1?TEXT("60 FPS"):TEXT("120 FPS"),
                Yes(!Car->IsRadioMuted()),Car->bChinese?TEXT("中英双语"):TEXT("英语"),
                Yes(Car->bMap),Yes(Car->bShake),Yes(Car->bFeedback),
                Settings && Settings->GetFullscreenMode()==EWindowMode::Windowed?TEXT("窗口"):TEXT("全屏"),TEXT("ESC")};
            for(int32 I=0;I<9;++I) {
                float Y=171+43*I;
                if(I==Car->OptionIndex)Box(67,Y,475,39,Red);
                Text(Labels[I],80,Y+7,18,White);
                Text(Values[I],526,Y+7,18,White,1);
            }
            Text(Car->RaceInput.HasWheel()?TEXT("已检测到方向盘"):TEXT("键盘与手柄可用"),68,586,17,Soft);
            Text(TEXT("方向键  选择与调整     ESC  返回"),68,636,16,White);
        }
        return;
    }
    using Phase=shsim::Phase;
    const auto Step=Sim.prologue.phase;
    const bool Waiting=Sim.prologue.waiting();
    if(!Waiting && !(Car->bTrailer && Car->ReviewFrame<1101)) {
        Box(30,28,304,99,Base); Box(30,28,4,99,Red);
        Text(FString::Printf(TEXT("LAP  %02d"),Run.lap),48,43,22,White,0,true);
        Text(Clock(Waiting?0.:Run.lapTime),314,37,28,White,1,true);
        const TCHAR* Session=Car->Practice==4?TEXT("自由练习"):Run.servicing()?TEXT("换胎中"):Sim.lane()?TEXT("维修区"):Run.outLap?TEXT("出站圈"):Run.valid?TEXT("计时中"):TEXT("本圈无效");
        Text(Session,48,77,16,Run.valid?Mint:Warm);
        Text(TEXT("BEST   ")+(Run.bestLap>0?Clock(Run.bestLap):FString(TEXT("--:--.---"))),313,77,16,Soft,1,true);
        for(int32 I=0;I<3;++I){
            Box(48+90*I,107,84,3,I<Run.completedSectors?Mint:Muted);
            if(Run.sector[I]>0){
                Box(48+90*I,128,84,24,Base);
                Text(FString::Printf(TEXT("%.3f"),Run.sector[I]),90+90*I,130,14,White,.5f,true);
            }
        }
        if(Car->bMap){
            Box(1092,28,155,182,Base);
            struct FPlan{
                TArray<FVector2D> Points;
                FVector2D Origin;
                double Span;
                explicit FPlan(const shsim::Circuit& Track){
                    double X0=1.e7,Y0=1.e7,X1=-1.e7,Y1=-1.e7;
                    for(int32 I=0;I<=200;++I){
                        auto P=Track.at(5451.*I/200.);
                        X0=FMath::Min(X0,-P.x);Y0=FMath::Min(Y0,-P.y);
                        X1=FMath::Max(X1,-P.x);Y1=FMath::Max(Y1,-P.y);
                        Points.Emplace(-P.x,-P.y);
                    }
                    Origin=FVector2D(X0,Y0);Span=FMath::Max(X1-X0,Y1-Y0);
                }
            };
            static const FPlan Plan(Sim.track);
            auto XY=[&](FVector2D P){return FVector2D(1108,46)+(P-Plan.Origin)*(123./Plan.Span);};
            for(int32 I=1;I<Plan.Points.Num();++I) {
                auto A=XY(Plan.Points[I-1]),B=XY(Plan.Points[I]);
                DrawLine(OX+K*A.X,OY+K*A.Y,OX+K*B.X,OY+K*B.Y,Soft,2*K);
            }
            auto Point=XY({-Sim.car.x,-Sim.car.y});
            Box(Point.X-4,Point.Y-4,9,9,Red);
            int32 I=0;while(I<16 && shsim::Circuit::TurnS[I]<Sim.road.s) ++I;
            Text(FString::Printf(TEXT("T%02d    %04.0f m"),I%16+1,shsim::Circuit::TurnS[I%16]+(I==16?5451.:0.)-Sim.road.s),1170,175,16,White,.5f,true);
        }
        Box(30,581,237,109,Base);
        Text(Tyres[Run.compound],46,593,18,Compounds[Run.compound]);
        Text(FString::Printf(TEXT("%.0f °C    /    %.0f%%"),Run.temperature,Run.wear*100),251,594,17,White,1,true);
        for(int32 I=0;I<4;++I) {
            float X=46+106*(I%2),Y=628+25*(I/2);
            Box(X,Y,4,16,Sim.car.wheels[I].brakeLock>.52?Red:Sim.tyreTemp[I]<79.?Warm:Mint);
            const TCHAR* WheelNames[]={TEXT("FL"),TEXT("FR"),TEXT("RL"),TEXT("RR")};
            Text(FString::Printf(TEXT("%s  %.1f kN"),WheelNames[I],Sim.car.wheels[I].load*.001),X+10,Y-3,14,White,0,true);
        }
        if(!Car->InCockpit()){
            Box(1016,581,230,109,Base);
            Text(FString::Printf(TEXT("%03.0f"),Sim.car.speed*3.6),1034,588,49,White,0,true);
            Text(TEXT("KM/H"),1133,618,14,Soft,0,true);
            Text(FString::Printf(TEXT("%d"),Sim.car.gear),1226,585,52,Red,1,true);
            Text(FString::Printf(TEXT("%05.0f  RPM"),Sim.car.rpm),1036,650,16,White,0,true);
            Box(1135,654,92,5,Muted); Box(1135,654,92*Sim.input.throttle,5,Mint);
            Box(1135,665,92,5,Muted); Box(1135,665,92*Sim.input.brake,5,Red);
        }
    }
    FString Goal;
    if(Waiting) Goal=TEXT("[ T ]   确认无线电通讯");
    else if(Run.servicing()) Goal=FString::Printf(TEXT("保持制动      正在更换%s     %.1f s"),Tyres[Run.selected],Run.serviceLeft);
    else if(Run.missedBox && Sim.lane()) Goal=TEXT("错过停车位     R   重试进站");
    else if(Run.requested && Sim.lane() && Sim.road.s>5000 && Sim.road.s<=5354.) Goal=FString::Printf(TEXT("停车位    %+.1f m     横向偏差    %+.1f m    |    S   制动"),5350.-Sim.road.s,Sim.road.offset-14.);
    else if(Sim.lane() && Sim.road.s>=150. && Sim.road.s<240) Goal=TEXT("向左并线     L   解除限速器");
    else if(Sim.lane()) Goal=Run.speeding?TEXT("维修区超速     S   立即减速"):Sim.limiter?TEXT("维修区限速 80 km/h     W   加速     S   制动"):TEXT("维修区限速 80 km/h     L   开启限速器");
    else if(Sim.limiter) Goal=TEXT("L    解除维修区限速器");
    else if(Run.requested) Goal=TEXT("进站已确认    赛道右侧驶入     L   限速     S   停车");
    else if(Step==Phase::Box) Goal=TEXT("轮胎策略     M   选择中性胎     P   请求进站");
    else if(Step==Phase::WarmUp) Goal=TEXT("暖胎圈     逐步加速，过计时线后开始计时");
    else if(Step==Phase::Complete && Run.clock-Sim.prologue.phaseStart<10) Goal=TEXT("序章完成   ·   第一圈      继续自由驾驶");
    else if(Step==Phase::Timed && Run.clock-Sim.prologue.phaseStart<12.) Goal=TEXT("计时开始     完成一个计时圈");
    else if(!Sim.running) Goal=TEXT("W   加速     S   制动     A / D   转向     C   视角");
    else if(Car->Practice==1 && Sim.road.s<4600) Goal=TEXT("后直道练习    注意十四号弯制动距离");
    if(!Goal.IsEmpty() && !Car->bTrailer) {
        Box(359,30,562,45,Base);
        Text(Goal,640,41,18,Run.speeding&&Sim.lane()?Red:White,.5f);
    }
    if(!Run.servicing() && (Car->WheelMenu>0.f || Run.requested)){
        Box(31,430,235,134,Base);
        Text(Run.pitRequestEnabled?TEXT("M   换胎选择    /    P   确认"):TEXT("暖胎后可请求进站"),46,442,16,Soft);
        for(int32 I=0;I<3;++I) {
            if(I==Run.selected)Box(46,473+I*27,200,24,Muted);
            Text(Tyres[I],55,473+I*27,16,Compounds[I]);
            if(I==Run.selected)Text(Run.requested?TEXT("已请求"):TEXT("待确认"),237,474+I*27,14,White,1.f);
        }
    }
    int32 Cue=Waiting?0:Car->GetRadioCue();
    if(Car->bTrailer){
        float T=(Car->ReviewFrame-21)/24.f;
        Cue=T>=40 && T<43.f?0:T>=44 && T<46.85f?9:-1;
    }
    if(Cue>=0) {
        Box(354,94,572,Car->bChinese?73:48,Base);
        Box(354,94,4,Car->bChinese?73:48,Red);
        Text(UShanghaiAudio::Caption(Cue,false),640,104,18,White,.5f);
        if(Car->bChinese) Text(UShanghaiAudio::Caption(Cue,true),640,133,17,Soft,.5f);
    }
    if(!Car->bTrailer && !Waiting) Text(TEXT("C   视角     M   轮胎     P   进站     L   限速     ESC   暂停"),640,679,14,White,.5f);
}
