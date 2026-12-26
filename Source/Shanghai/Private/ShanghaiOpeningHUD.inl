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
        auto Brand=[this](const TCHAR* Name){
            return UKismetRenderingLibrary::ImportFileAsTexture2D(this,FPaths::ProjectContentDir()/TEXT("Brand")/Name);
        };
        Symbol=Brand(TEXT("Logo.png"));
        MorningMark=Brand(TEXT("Wordmark-A.png"));
        SprintMark=Brand(TEXT("Wordmark-B.png"));
        Dawn=Brand(TEXT("FirstLight.png"));
        LocationCard=Brand(TEXT("Location.png"));
        ChassisNames=Brand(TEXT("Chassis.png"));
        SideFade=Brand(TEXT("SoftEdge.png"));
        TopFade=Brand(TEXT("Shade.png"));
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
    const FLinearColor Paper(.99f,.88f,.68f), Ember(.78f,.054f,.019f), InkBlue(.002f,.004f,.007f);
    auto Plate=[&](UTexture2D* Tex,float X,float Y,float BW,float BH,float Alpha=1.f){
        if(Tex && Alpha>0.f) DrawTexture(Tex,OX+X*K,OY+Y*K,BW*K,BH*K,0,0,1,1,Fade(White,Alpha));
    };
    auto Shade=[&](float Height,float Alpha,bool Bottom=false) {
        if(!TopFade || Alpha<=0.f)return;
        const float Depth=OY+Height*K;
        DrawTexture(TopFade,0,Bottom?H-Depth:0,W,Depth,0,Bottom?1:0,1,Bottom?-1:1,Fade(InkBlue,Alpha));
    };
    auto LeftShade=[&](float Width,float Alpha){
        const float Opaque=OX+Width*K*.26f;
        DrawRect(Fade(InkBlue,Alpha),0,0,Opaque,H);
        if(SideFade) DrawTexture(SideFade,Opaque,0,Width*K*.74f,H,0,0,1,1,Fade(InkBlue,Alpha));
    };
    auto Keycap=[&](const TCHAR* Key,float X,float Y,float Width,float Alpha) {
        Box(X,Y,Width,25,Fade(Soft,.72f*Alpha));
        Box(X+1,Y+1,Width-2,23,Fade(InkBlue,Alpha));
        Text(Key,X+Width*.5f,Y+4,15,Fade(White,Alpha),.5f,true);
    };
    auto Sprint=[&](float X,float Y,float Width) {
        if(SprintMark) Plate(SprintMark,X,Y,Width,Width/3.6f);
        else SymbolAt(X,Y,Width*.45f,1.f);
    };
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
        const bool Establish=Screen==S::Opening;
        const float Bars=Establish ? 1-Ramp(20.45f,22.f) : 1-Ramp(30.75f,34.6f);
        if(Establish && T<5.f) {
            const float Reveal=1-Ramp(3.52f,4.99f);
            if(Dawn) {
                const float Scale=1.04f-.035f*Ramp(0.f,5.f);
                DrawTexture(Dawn,0,0,W,H,.5f-.5f/Scale,.5f-.5f/Scale,1.f/Scale,1.f/Scale,
                    Fade(White,(1-.105f*Ramp(.1f,2.6f))*Reveal));
            } else Veil(Reveal);
            const float FadeOut=1.f-Ramp(3.57f,4.55f);
            if(MorningMark) {
                // Each slice follows a gap between ink contours. The seal and
                // English baseline move independently of the four ideographs.
                auto Slice=[&](float U,float V0,float Span,float Height,float Opacity,float Rise){
                    if(Opacity<=.001f) return;
                    const float Unit=.21f;
                    DrawTexture(MorningMark,OX+(262+U*Unit)*K,OY+(257+V0*Unit+Rise)*K,
                        Span*Unit*K,Height*Unit*K,U/3600,V0/1000,Span/3600,Height/1000,Fade(White,FadeOut*Opacity));
                };
                const float Boundaries[]={670,1340,1990,2644,3600};
                for(int32 I=0; I<4; ++I) {
                    const float A=Ramp(.39f+I*.16f,1.54f+I*.16f);
                    Slice(Boundaries[I],0,Boundaries[I+1]-Boundaries[I],720,A,9*(1-A));
                }
                const float Stamp=Ramp(1.23f,1.85f);
                Slice(0,0,670,720,Stamp,-6*(1-Stamp));
                Slice(0,720,3600,280,Ramp(1.36f,2.46f),0);
            } else Text(TEXT("上海 · 极速之境"),640,302,55,Fade(Paper,FadeOut*Ramp(.4f,1.7f)),.5f);
            Veil(1.f-Ramp(0,.85f));
        }
        if(Establish && T>=5.f && T<8.5f) {
            const float A=Ramp(5.12f,5.85f)*(1.f-Ramp(7.72f,8.4f));
            Shade(358,.91f*A,true);
            if(LocationCard) Plate(LocationCard,80,489+10*(1-A),360,100,A);
            else Text(TEXT("上海国际赛车场    /    06:12"),84,518,28,Fade(Paper,A));
        }
        if(Establish) {
            if(T>8.18f && T<8.82f) {
                const float Edge=W*.15f;
                const float Right=(W+2*Edge)*Ramp(8.21f,8.48f)-Edge;
                const float Left=(W+2*Edge)*Ramp(8.51f,8.8f)-Edge;
                DrawRect(InkBlue,Left,0,Right-Left,H);
                if(SideFade) {
                    DrawTexture(SideFade,Left-Edge,0,Edge,H,1,0,-1,1,InkBlue);
                    DrawTexture(SideFade,Right,0,Edge,H,0,0,1,1,InkBlue);
                }
            }
            if(Car->bShortIntro) Veil(Ramp(4.45f,5.f)*(1-Ramp(17.f,17.6f)));
        } else {
            // Fall into the helmet before switching the garage for the live pit lane.
            Veil(1.f-Ramp(22.f,22.54f));
            const float Blink=Ramp(29.24f,30.3f)*(1-Ramp(30.68f,31.43f));
            if(Blink>0.f) {
                const float Cut=(H+K*170)*Blink-K*170;
                if(Cut>0) DrawRect(InkBlue,0,0,W,Cut);
                if(TopFade) DrawTexture(TopFade,0,Cut,W,K*170,0,0,1,1,InkBlue);
            }
        }
        const float Height=(OY+94*K)*Bars;
        DrawRect(FLinearColor::Black,0,0,W,Height);
        DrawRect(FLinearColor::Black,0,H-Height,W,Height);
        if(T>4.9f && T<29.1f)
            Text(TEXT("空格    /    跳过"),1215,661,14,Fade(Soft,Bars*.72f),1.f);
        return;
    }
    if(Screen==S::Select)
    {
        const int32 Team=Sim.paint;
        const float A=Car->bOpeningStage ? FMath::SmoothStep(0.f,.56f,Car->SelectAge) : 1.f;
        const float Lift=12.f*(1-A);
        const bool Competitive=Car->Practice==3 || Car->Practice==4;
        const TCHAR* Names[]={TEXT("红牛车队"),TEXT("梅赛德斯车队"),TEXT("法拉利车队")};
        const TCHAR* Profiles[]={TEXT("入弯灵敏"),TEXT("直道低阻"),TEXT("弯中稳定")};
        const TCHAR* Modes[]={TEXT("单圈计时"),TEXT("后直道练习"),TEXT("进站演练"),TEXT("排位赛 + 三圈正赛"),TEXT("快速正赛"),TEXT("第一圈")};
        const TCHAR* Sections[]={TEXT("计时"),TEXT("练习"),TEXT("练习"),TEXT("周末"),TEXT("正赛"),TEXT("序章")};
        LeftShade(610,.97f*A);
        Shade(195,.68f*A);
        Shade(262,.8f*A,true);
        if(Competitive) Plate(SprintMark,50,25,246,68,A);
        else {
            SymbolAt(61,46,76,A);
            Text(TEXT("P R O J E C T     S H A N G H A I"),156,62,12,Fade(Paper,A));
        }
        Text(TEXT("06:12     /     CST"),1212,60,16,Fade(Paper,A),1,true);
        Text(FString::Printf(TEXT("0%d"),Team+1),69,185+Lift,19,Fade(White,A),0,true);
        Text(TEXT("/    03"),101,190+Lift,13,Fade(Soft,A));
        Box(69,220+Lift,28,2,Fade(Ember,A));
        Text(Names[Team],68,244+Lift,27,Fade(Paper,A));
        if(ChassisNames)
            DrawTexture(ChassisNames,OX+60*K,OY+(280+Lift)*K,810*K,117*K,0,Team/3.f,1,1.f/3,Fade(White,A));
        else Text(Models[Team],61,285+Lift,92,Fade(White,A),0,true);
        Text(Traits[Team],69,404+Lift,17,Fade(White,A));
        Box(165,407+Lift,1,16,Fade(Soft,.64f*A));
        Text(Profiles[Team],184,404+Lift,17,Fade(White,A));
        Keycap(TEXT("A"),69,468+Lift,28,A);Keycap(TEXT("D"),104,468+Lift,28,A);
        Text(TEXT("切换赛车"),147,471+Lift,15,Fade(White,A));
        Box(67,562,1146,1,Fade(Soft,.45f*A));
        if(Competitive) Box(67,562,184,2,Fade(Ember,A));
        Text(Sections[Car->Practice],68,596,20,Fade(Paper,A));
        Box(133,609,45,1,Fade(Paper,A));
        Text(Modes[Car->Practice],197,590,27,Fade(White,A));
        Keycap(TEXT("1 – 6"),476,597,56,A);
        Text(TEXT("驾驶模式"),548,600,15,Fade(White,A));
        Box(997,583,216,55,Fade(Ember,A));
        Text(Car->Practice==5?TEXT("进入座舱"):TEXT("开始驾驶"),1017,599,19,Fade(White,A));
        Text(TEXT("ENTER"),1191,602,14,Fade(White,A),1,true);
        Text(Car->IsClay()?TEXT("TAB    模式与操作          B    恢复涂装"):TEXT("TAB    模式与操作          B    白模"),69,661,14,Fade(Soft,A));
        Text(Car->HasWheel()?TEXT("方向盘在线      F2    设置"):TEXT("F2    设置      F3    摄影      0    重播      ESC    退出"),1212,661,14,Fade(Soft,A),1);
        if(Car->bModeList) {
            Veil(.56f);
            Box(305,84,670,552,Base);
            Text(TEXT("驾驶模式"),351,120,28,Paper);
            Text(TEXT("1 – 6    选择      TAB    收起"),923,131,15,Soft,1);
            for(int32 I=0; I<6; ++I){
                const float Y=189+43*I;
                const bool Active=Car->Practice==I;
                if(Active){Box(348,Y,580,41,Muted);Box(348,Y,4,41,Ember);}
                Text(FString::Printf(TEXT("%02d"),I+1),366,Y+10,18,Active?Paper:Soft,0,true);
                Text(I==4?TEXT("快速正赛  ·  第六位发车"):Modes[I],431,Y+9,18,White);
                if(Active)Text(I==5?TEXT("ENTER    进入座舱"):TEXT("ENTER    开始驾驶"),905,Y+11,15,Paper,1);
            }
            Box(348,470,580,1,Muted);
            Text(TEXT("A / D  选车      Q / E  环绕      ↑ / ↓  高度      滚轮  缩放"),353,493,16,White);
            Text(TEXT("B  白模      F3  摄影      F4  切换摄影机位      F9  拍照"),353,535,16,Soft);
            Text(TEXT("手柄    左右选车      上下选模式      A 确认      Y 收起"),353,577,16,Soft);
        }
        if(Car->SwapAge<.8f) {
            const float P=Car->SwapAge;
            Veil(FMath::SmoothStep(0.f,.29f,P)*(1-FMath::SmoothStep(.45f,.79f,P)));
            const float Sweep=FMath::SmoothStep(0.f,.8f,P);
            DrawRect(Fade(TeamColours[Team],.58f*FMath::Sin(UE_PI*Sweep)),Sweep*W,0,K*2,H);
        }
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
    if(Waiting) {
        const float Time=Car->RadioAge;
        const float Voice=Car->RaceAudio->VoiceLevel();
        const float Talk=1.f-FMath::SmoothStep(3.35f,3.82f,Time);
        const float Reply=(Car->IsRadioMuted() || Car->RadioLevel==0)?1.f:FMath::SmoothStep(1.85f,2.21f,Time);
        Shade(306,.97f);
        if(Talk>.001f) {
            for(int32 I=0; I<11; ++I) {
                const float Peak=2.5f+Voice*(4.f+12.f*FMath::Square(FMath::Sin(I*1.39f+Time*12.f)));
                Box(551+3.8f*I,60-Peak*.5f,2,Peak,Fade(Ember,Talk));
            }
            Text(TEXT("车队工程师"),611,50,16,Fade(Paper,Talk));
            Text(UShanghaiAudio::Caption(0,true),640,79,25,Fade(White,Talk),.5f);
            Text(UShanghaiAudio::Caption(0,false),640,122,16,Fade(Soft,Talk),.5f);
        }
        const float Y=72+99*Talk;
        Box(529,Y-11,222,48,Fade(InkBlue,.81f*Reply));
        Keycap(TEXT("T"),548,Y,29,Reply);
        Text(TEXT("确认通话   /   手柄 A"),592,Y+3,15,Fade(Paper,Reply));
    }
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
    int32 Cue=Waiting?-1:Car->GetRadioCue();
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
