void AShanghaiHUD::OpeningHUD(const AShanghaiCar* Car)
{
    if(Car->bPhoto)return;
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
    const TCHAR* Cars[]={TEXT("红牛"),TEXT("梅赛德斯"),TEXT("法拉利")};
    const TCHAR* Models[]={TEXT("RB20"),TEXT("W15"),TEXT("SF-24")};
    const FLinearColor TeamColours[]={FLinearColor(1.f,.63f,.014f),Mint,Red};
    const TCHAR* Traits[]={TEXT("均衡调校"),TEXT("低阻调校"),TEXT("高下压力")};
    const TCHAR* Tyres[]={TEXT("软胎"),TEXT("中性胎"),TEXT("硬胎"),TEXT("半雨胎"),TEXT("全雨胎")};
    const FLinearColor Compounds[]={Red,Warm,White,{.07f,.95f,.26f},{.13f,.48f,1.f}};
    auto Clock=[](double V)->FString{
        int32 T=FMath::RoundToInt(FMath::Clamp(V,0.,36000.)*1000.);
        return FString::Printf(TEXT("%02d:%02d.%03d"),T/60000,T/1000%60,T%1000);
    };
    if(Car->bSettings)
    {
        Veil(.63f);
        Box(326,33,628,654,Base);
        Box(326,33,5,75,Red);
        Text(TEXT("驾驶设置"),366,53,30,White);
        Text(TEXT("PROJECT SHANGHAI     /     04.00"),912,67,13,Soft,1,true);
        Box(366,108,548,1,Muted);
        const TCHAR* Labels[]={TEXT("键盘转向    A / D"),TEXT("赛道光照"),TEXT("图像质量"),TEXT("驾驶舱视野"),TEXT("镜头惯性"),TEXT("车手双手"),TEXT("引擎和传动"),TEXT("赛道环境"),TEXT("车队无线电")};
        const TCHAR* Response[]={TEXT("柔和"),TEXT("渐进"),TEXT("快速")};
        const TCHAR* Times[]={TEXT("日间"),TEXT("清晨"),TEXT("黄昏")};
        const TCHAR* Presets[]={TEXT("性能"),TEXT("均衡"),TEXT("精细")};
        const int32 AudioLevels[]={Car->EngineLevel,Car->AmbientLevel,Car->RadioLevel};
        for(int32 I=0;I<9;++I)
        {
            const float Y=120.f+I*49.f;
            const bool Active=I==Car->SettingRow;
            if(Active){Box(365,Y,550,44,Muted);Box(365,Y,4,44,Red);}
            Text(Labels[I],386,Y+10,18,Active?White:Soft);
            FString Value;
            if(I==0) Value=Response[Sim.keyResponse];
            else if(I==1) Value=Times[Car->SessionLight];
            else if(I==2) Value=Presets[Car->Quality];
            else if(I==3)Value=FString::Printf(TEXT("%d°"),Car->CockpitFov);
            else if(I<6) Value=(I==4?Car->Motion:Car->Hands)?TEXT("开"):TEXT("关");
            else {
                const int32 V=AudioLevels[I-6];
                Value=FString::Printf(TEXT("%d%%"),V*10);
                for(int32 J=0;J<10;++J)Box(594+16*J,Y+21,13,6,J<V?Mint:Muted);
            }
            Text(Value,817,Y+10,18,White,.5f);
            if(Active){Text(TEXT("<"),765,Y+10,18,White);Text(TEXT(">"),867,Y+10,18,White);}
        }
        const TCHAR* Notes[]={TEXT("轻点修线，长按逐渐加大转角。高速时转向更缓。"),
            TEXT("适用于计时、练习和比赛。片头与序章保持清晨光照。"),
            TEXT("调整阴影、反射和后视镜刷新率，保留当前分辨率。"),
            TEXT("视野范围 78° 至 108°，建议先从 94° 开始。"),
            TEXT("关闭后固定驾驶镜头，减轻加速和过弯时的晃动。"),
            TEXT("隐藏双手可减少大转角时对仪表的遮挡。"),
            TEXT("调整动力单元、换挡和轮胎声。"),
            TEXT("调整对手、赛道环境和湿地声。"),
            TEXT("单独调整工程师通话音量。")};
        Box(366,565,548,1,Muted);
        Text(Notes[Car->SettingRow],372,580,16,Mint);
        Text(TEXT("上下选择    /    左右调整"),372,632,16,Soft);
        Text(TEXT("ENTER    保存并返回"),909,630,18,White,1);
        return;
    }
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
        if(T>3.f) Text(TEXT("空格   /   跳过"),1227,680,15,Soft,1.f);
        return;
    }
    if(Screen==S::Select)
    {
        Tint(328.f);
        const int32 Team=Sim.paint;
        Box(942,595,302,92,Base);
        Box(942,595,4,92,TeamColours[Team]);
        Text(Models[Team],963,604,28,White,0,true);
        Text(TEXT("2024   /   SHANGHAI"),1224,613,14,Soft,1,true);
        const TCHAR* Profile[]={TEXT("前拉杆    /    后推杆     ·     入弯灵敏"),TEXT("前推杆    /    后推杆     ·     直道低阻"),TEXT("前推杆    /    后拉杆     ·     弯中稳定")};
        Text(Profile[Team],963,651,15,TeamColours[Team]);
        SymbolAt(38,29,86,1);
        Text(TEXT("上海 · 极速之境"),135,29,25,White);
        Text(TEXT("PROJECT   SHANGHAI    /    4.0.0"),136,62,11,Soft,0,true);
        Box(40,101,309,1,Muted);
        Text(TEXT("选择赛车   /   A  D"),43,117,16,Soft);
        Text(TEXT("2024  SPEC"),338,119,13,Soft,1,true);
        for(int32 I=0;I<3;++I) {
            const float Y=151+39*I;
            if(I==Sim.paint) Box(41,Y,308,36,Muted);
            Box(41,Y,4,36,TeamColours[I]);
            Text(Cars[I],56,Y+5,18,White);
            Text(Models[I],153,Y+6,18,White,0,true);
            Text(Traits[I],333,Y+8,15,Soft,1);
        }
        Text(TEXT("驾驶模式     /     1 – 6"),43,288,16,Soft);
        const TCHAR* Modes[]={TEXT("单圈计时"),TEXT("后直道练习"),TEXT("进站演练"),TEXT("排位赛 + 三圈正赛"),TEXT("快速正赛  ·  第六位发车"),TEXT("序章  ·  第一圈")};
        for(int32 I=0;I<6;++I) {
            const int32 Mode=(I+5)%6;
            const float Y=322+36*I;
            const bool bActive=Mode==Car->Practice;
            if(bActive){Box(41,Y,308,34,Muted);Box(41,Y,4,34,Red);}
            Text(FString::Printf(TEXT("%02d"),Mode+1),58,Y+7,14,bActive?White:Soft,0,true);
            Text(Modes[Mode],99,Y+4,18,bActive?White:Soft);
            if(bActive)Text(TEXT(">"),332,Y+4,18,White,1,true);
        }
        Box(41,555,308,53,Red);
        Text(Car->Practice==5?TEXT("进入座舱"):TEXT("开始驾驶"),60,566,22,White);
        Text(TEXT("ENTER  >"),329,573,15,White,1,true);
        Text(Car->IsClay()?TEXT("B   恢复涂装     Q / E  环绕     滚轮  缩放"):TEXT("B   白模     Q / E  环绕     滚轮  缩放"),43,631,14,White);
        Text(Car->HasWheel()?TEXT("F2  设置     方向盘在线    ESC  退出"):TEXT("F2 设置    F3 摄影  F4 机位  0 重播    ESC 退出"),43,660,14,Soft);
        return;
    }
    using Phase=shsim::Phase;
    const auto Step=Sim.prologue.phase;
    const bool Waiting=Sim.prologue.waiting();
    const bool Tutorial=Car->Practice==5;
    const auto& SessionRace=Car->Race;
    if(Sim.wetness>.01){
        const double WorldTime=GetWorld()->GetTimeSeconds();
        for(int32 I=0; I<int32(245*Sim.wetness); ++I){
            const double T=FMath::Frac(I*.791+WorldTime*(1.4+.088*(I%8)));
            const float X=W*FMath::Frac((I*79%257)/257.f+.019f*WorldTime);
            const float Y=H*T;
            const float Slant=(X-W*.5f)/W*Sim.car.speed*.32f;
            DrawLine(X,Y,X+K*(Slant+1.2f),Y+K*(8+I%15),FLinearColor(.71f,.81f,.89f,.25f),.9f*K);
        }
    }
    if(!Waiting) {
        Box(30,28,304,99,Base); Box(30,28,4,99,Red);
        Text(FString::Printf(TEXT("LAP  %02d"),SessionRace.showField()?SessionRace.lap:Run.lap),48,43,22,White,0,true);
        Text(Clock(SessionRace.phase==shsim::RacePhase::Grid || Run.awaitingLine()?0.:Run.lapTime),314,37,28,White,1,true);
        const TCHAR* Session=SessionRace.phase==shsim::RacePhase::Grid?TEXT("等待发车"):
            SessionRace.phase==shsim::RacePhase::Finished?TEXT("已完赛"):
            Run.servicing()?TEXT("换胎中"):Sim.lane()?TEXT("维修区"):Run.outLap?TEXT("出站圈"):
            Run.awaitingLine()?(Car->Practice==1?TEXT("自由练习"):TEXT("等待过线")):
            Run.valid?TEXT("计时中"):TEXT("本圈无效");
        Text(Session,48,77,16,Run.valid?Mint:Warm);
        Text(TEXT("BEST   ")+(Run.bestLap>0?Clock(Run.bestLap):FString(TEXT("--:--.---"))),313,77,16,Soft,1,true);
        for(int32 I=0;I<3;++I){
            Box(48+90*I,107,84,3,I<Run.completedSectors?Mint:Muted);
            if(Run.sector[I]>0){
                Box(48+90*I,128,84,24,Base);
                Text(FString::Printf(TEXT("%.3f"),Run.sector[I]),90+90*I,130,14,White,.5f,true);
            }
        }
        {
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
            for(double Station:{0.,1430.,2999.}){
                const auto Gate=Sim.track.at(Station);
                const auto P=XY({-Gate.x,-Gate.y});
                Box(P.X-2,P.Y-2,5,5,Mint);
            }
            if(SessionRace.showField())for(const auto& Bot:SessionRace.bots){
                const auto Opp=Sim.track.at(Bot.s);
                const auto P=XY({-Opp.x,-Opp.y});
                Box(P.X-3,P.Y-3,6,6,Warm);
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
            const auto& Spec=shsim::TyreSpec::get(Run.compound);
            const auto& Contact=Sim.car.wheels[I];
            const bool Locked=Contact.brakeLock>.52;
            const bool Hot=Contact.tyreTemp>Spec.upperTemp, Cold=Contact.tyreTemp<Spec.lowerTemp;
            Box(X,Y,4,16,Locked||Hot?Red:Cold?Warm:Mint);
            const TCHAR* WheelNames[]={TEXT("FL"),TEXT("FR"),TEXT("RL"),TEXT("RR")};
            const FString Limit=Locked?TEXT("锁"):Hot?TEXT("热"):Cold?TEXT("冷"):TEXT("");
            Text(FString::Printf(TEXT("%s %.0f°C"),WheelNames[I],Contact.tyreTemp),X+9,Y-2,14,White,0,true);
            Text(Limit,X+80,Y-3,13,Locked||Hot?Red:Warm);
        }
        if(Tutorial && !Car->HasTelemetry() && !Car->InCockpit()){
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
    if(Waiting) Goal=TEXT("[ T ]    确认无线电通讯     /     手柄 A");
    else if(Run.servicing()) Goal=FString::Printf(TEXT("保持制动      正在更换%s     %.1f s"),Tyres[Run.selected],Run.serviceLeft);
    else if(Run.missedBox && Sim.lane()) Goal=TEXT("错过停车位     P   重新请求进站");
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
    if(!Goal.IsEmpty() && (Tutorial || Run.servicing() || Sim.lane() || Sim.limiter || Run.requested || Run.missedBox)) {
        const float GoalY=SessionRace.phase==shsim::RacePhase::Idle?30.f:175.f;
        Box(359,GoalY,562,45,Base);
        Text(Goal,640,GoalY+11,18,Run.speeding&&Sim.lane()?Red:White,.5f);
    }
    if(!Run.servicing() && (Car->WheelMenu>0.f || Run.requested)){
        const float ChoicesY=Car->InCockpit()?176.f:376.f;
        Box(31,ChoicesY,235,188,Base);
        Text(Run.requested?TEXT("M   更改轮胎    /    P   取消"):Run.pitRequestEnabled?TEXT("M   换胎选择    /    P   确认"):TEXT("暖胎后可请求进站"),46,ChoicesY+12,16,Soft);
        for(int32 I=0;I<5;++I) {
            if(I==Run.selected)Box(46,ChoicesY+43+I*27,200,24,Muted);
            Text(Tyres[I],55,ChoicesY+43+I*27,16,Compounds[I]);
            if(I==Run.selected)Text(Run.requested?TEXT("已请求"):TEXT("待确认"),237,ChoicesY+44+I*27,14,White,1.f);
        }
    }
    int32 Cue=Waiting?0:Car->GetRadioCue();
    if(Cue>=0 && SessionRace.phase!=shsim::RacePhase::Grid) {
        Box(354,94,572,73,Base);
        Box(354,94,4,73,Red);
        Text(UShanghaiAudio::Caption(Cue,false),640,104,18,White,.5f);
        Text(UShanghaiAudio::Caption(Cue,true),640,133,17,Soft,.5f);
    }
    if(!Waiting && Tutorial)Text(TEXT("C   视角     M   轮胎     P   进站     L   限速     ESC   暂停"),640,679,14,White,.5f);
    if(!Tutorial || Car->bHolding || Car->HasTelemetry()) {
        #include "ShanghaiDashboard.inl"
    }
}
