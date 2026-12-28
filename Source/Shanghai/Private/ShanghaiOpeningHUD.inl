void AShanghaiHUD::OpeningHUD(const AShanghaiCar* Car)
{
    if(Car->bPhoto)return;
    using S=EDriveScreen;
    const auto Screen=Car->Screen;
    const auto& Sim=Car->Drive;
    const auto& Run=Sim.run;
    if(!Han) {
        auto NewFace=[this](const TCHAR* Face,int32 PointSize=28){
            UFont* Font=NewObject<UFont>(this);
            Font->FontCacheType=EFontCacheType::Runtime;
            Font->LegacyFontSize=PointSize;
            Font->LegacyFontName=FName(TEXT("Regular"));
            FString Dir=FPaths::EngineContentDir()/TEXT("Slate/Fonts");
            auto& Family=Font->GetMutableInternalCompositeFont();
            Family.DefaultTypeface.Fonts.Emplace(Font->LegacyFontName,Dir/Face,EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
            Family.FallbackTypeface.Typeface.Fonts.Emplace(Font->LegacyFontName,Dir/TEXT("DroidSansFallback.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
            return Font;
        };
        Han=NewFace(TEXT("Roboto-Medium.ttf"));
        Latin=NewFace(TEXT("Roboto-BlackItalic.ttf"));
        Digits=NewFace(TEXT("Roboto-BlackItalic.ttf"),72);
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
        const bool Large=Bold && Size*K>=41.f;
        UFont* Font=Large?Digits.Get():Bold?Latin.Get():Han.Get();
        float Scale=Size*K/(Large?96.f:37.f);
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
    #include "ShanghaiImmersiveKit.inl"
    #include "ShanghaiReplayHUD.inl"
    #include "ShanghaiImmersivePanels.inl"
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
            Text(TEXT("鼠标左键或空格    /    跳过"),1215,661,14,Fade(Soft,Bars*.72f),1.f);
        return;
    }
    #include "ShanghaiImmersiveGarage.inl"
    using Phase=shsim::Phase;
    const auto Step=Sim.prologue.phase;
    const bool Waiting=Sim.prologue.waiting();
    const bool Tutorial=Car->Practice==5;
    const auto& SessionRace=Car->Race;
    if(Car->RainNow>.01){
        const double WorldTime=GetWorld()->GetTimeSeconds();
        for(int32 I=0; I<int32(245*Car->RainNow); ++I){
            const double T=FMath::Frac(I*.791+WorldTime*(1.4+.088*(I%8)));
            const float X=W*FMath::Frac((I*79%257)/257.f+.019f*WorldTime);
            const float Y=H*T;
            const float Slant=(X-W*.5f)/W*Sim.car.speed*.32f;
            DrawLine(X,Y,X+K*(Slant+1.2f),Y+K*(8+I%15),FLinearColor(.71f,.81f,.89f,.25f),.9f*K);
        }
    }
    if(!Waiting) {
        #include "ShanghaiImmersiveDriving.inl"
        if(SessionRace.phase==shsim::RacePhase::Finished) return;
        #include "ShanghaiImmersivePit.inl"
    }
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
    const int32 Cue=Waiting?-1:Car->GetRadioCue();
    if(Cue>=0 && SessionRace.phase!=shsim::RacePhase::Grid) {
        const bool Reserved=Tutorial || Run.requested || Sim.lane() || Sim.limiter ||
            SessionRace.phase==shsim::RacePhase::Qualifying;
        const float RadioY=Run.servicing()?132.f:Reserved?92.f:31.f;
        Box(375,RadioY,530,56,Base);
        Box(375,RadioY,3,56,Red);
        Text(UShanghaiAudio::Caption(Cue,false),640,RadioY+6,16,White,.5f);
        Text(UShanghaiAudio::Caption(Cue,true),640,RadioY+30,15,Soft,.5f);
    }
    if(!Waiting && Tutorial && !Run.servicing()) Text(TEXT("C   视角     M   轮胎     P   进站     L   限速     ESC   暂停"),640,679,14,White,.5f);
}
