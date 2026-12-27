// Immersive panels share the opening HUD's 1280 x 720 safe area.
if(Car->bSettings || (Screen==S::Racing && Car->bHolding))
{
    const FLinearColor Panel(.007f,.009f,.012f), Focus(.92f,.90f,.85f);
    const FLinearColor Rule=Fade(White,.22f);
    auto Footer=[&](){
        Box(-OX/K,662,W/K,58+OY/K,FLinearColor(.005f,.006f,.008f));
        Box(-OX/K,662,W/K,1,Fade(White,.12f));
        // Draw the arrows as strokes so the hints survive font fallback.
        auto Arrows=[&](float X,bool Across){
            const float Width=Across?46.f:32.f;
            Box(X,680,Width,24,Fade(White,.57f));
            Box(X+1,681,Width-2,22,Panel);
            for(int32 D=-1;D<=1;D+=2){
                const float Mid=X+Width*.5f+D*(Across?9.f:5.f);
                const float DX=Across?D*6.f:0.f, DY=Across?0.f:D*6.f;
                Segment(Mid-DX,692-DY,Mid+DX,692+DY,White,1.2f);
                for(int32 J=-1;J<=1;J+=2)
                    Segment(Mid+DX,692+DY,Mid+.4f*DX+J*.6f*DY,692+.4f*DY+J*.6f*DX,White,1.2f);
            }
        };
        Arrows(46,false);
        Text(TEXT("选择"),87,683,15,White);
        if(Car->bSettings){
            Arrows(145,true);
            Text(TEXT("调整"),201,683,15,White);
            Keycap(TEXT("R"),260,680,26,1);
            Text(TEXT("恢复默认"),296,683,15,White);
            Keycap(TEXT("ENTER / ESC"),1067,680,100,1);
            Text(TEXT("保存返回"),1176,683,15,White);
        }else{
            Keycap(TEXT("ENTER"),145,680,60,1);
            Text(TEXT("确认"),215,683,15,White);
            Keycap(TEXT("ESC"),267,680,42,1);
            Text(TEXT("继续驾驶"),319,683,15,White);
            Text(TEXT("驾驶时"),878,683,15,Soft,1);
            Keycap(TEXT("H"),911,680,27,1);
            Text(TEXT("遥测"),947,683,15,Soft);
            Keycap(TEXT("M"),1015,680,27,1);
            Text(TEXT("选胎"),1051,683,15,Soft);
            Keycap(TEXT("P"),1119,680,27,1);
            Text(TEXT("请求进站"),1155,683,15,Soft);
        }
    };
    if(Car->bSettings)
    {
        const TCHAR* Names[]={TEXT("键盘转向"),TEXT("赛道光照"),TEXT("图像质量"),TEXT("驾驶舱视野"),
            TEXT("镜头惯性"),TEXT("车手双手"),TEXT("引擎和传动"),TEXT("赛道环境"),TEXT("车队无线电")};
        const TCHAR* Responses[]={TEXT("柔和"),TEXT("渐进"),TEXT("快速")};
        const TCHAR* Lights[]={TEXT("日间"),TEXT("清晨"),TEXT("黄昏")};
        const TCHAR* Presets[]={TEXT("性能"),TEXT("均衡"),TEXT("精细")};
        const int32 Levels[]={Car->EngineLevel,Car->AmbientLevel,Car->RadioLevel};
        const int32 Row=Car->SettingRow;
        const TCHAR* SteeringHelp[]={TEXT("小幅修正更平缓，适合高速直道。"),TEXT("轻点修正路线，按住逐步加大转角。"),TEXT("转角建立更快，适合低速连续弯。")};
        const TCHAR* Help[]={SteeringHelp[Sim.keyResponse],TEXT("适用于练习与比赛。序章始终使用清晨光照。"),
            TEXT("调整阴影、反射与后视镜刷新率，保持分辨率。"),TEXT("扩大视野能看到更多两侧路况。默认 94°。"),
            TEXT("开启后，视角随加速、刹车和转向轻微移动。"),TEXT("控制驾驶舱内的手臂显示，方向盘照常转动。"),
            TEXT("调整动力单元、换挡和轮胎声的音量。"),TEXT("调整对手、赛道环境和湿地声的音量。"),TEXT("调整工程师通话的音量。")};
        const float NoteY=Row==0?398.f:554.f;
        Shade(Row==0?485.f:310.f,.98f,true);
        Box(600,NoteY-12,680,674-NoteY,Fade(InkBlue,.47f));
        Box(-OX/K,80,600+OX/K,582,Panel);
        Banner(TEXT("设置"));
        Label(TEXT("驾驶设置"),46,110,33,White);
        FString Current;
        for(int32 I=0;I<9;++I){
            const bool Chosen=Row==I;
            const float Y=176.f+I*48.8f+(I>=1?10.f:0.f)+(I>=6?10.f:0.f);
            const FLinearColor Tone=Chosen?InkBlue:White;
            if(I==0 || I==1 || I==6)Box(46,Y,512,1,Rule);
            Box(46,Y+48,512,1,Rule);
            if(Chosen){Box(46,Y,512,49,Focus);Box(46,Y,5,49,Red);}
            Label(Names[I],64,Y+13,18,Tone);
            FString Value;
            if(I==0)Value=Responses[Sim.keyResponse];
            else if(I==1)Value=Lights[Car->SessionLight];
            else if(I==2)Value=Presets[Car->Quality];
            else if(I==3)Value=FString::Printf(TEXT("%d°"),Car->CockpitFov);
            else if(I<6)Value=(I==4?Car->Motion:Car->Hands)?TEXT("开"):TEXT("关");
            else{
                const int32 Level=Levels[I-6];
                Value=FString::Printf(TEXT("%d%%"),Level*10);
                for(int32 J=0;J<10;++J)Box(264+13.6f*J,Y+20,10.5f,8,J<Level?Tone:Fade(Tone,.23f));
            }
            if(Chosen)Current=Value;
            Label(Value,476,Y+13,18,Tone,.5f);
            for(int32 D=-1;D<=1;D+=2){
                Segment(476+D*52,Y+19,476+D*57,Y+24,Tone,1.5f);
                Segment(476+D*57,Y+24,476+D*52,Y+29,Tone,1.5f);
            }
        }
        if(Row==0){
            Keycap(TEXT("A"),646,NoteY+1,26,1);
            Keycap(TEXT("D"),679,NoteY+1,26,1);
        }else if(Row>=6){
            for(int32 J=0;J<10;++J)Box(646+J*6,NoteY+10,4,10,J<Levels[Row-6]?White:Rule);
        }else{
            Box(646,NoteY+9,59,6,Rule);
            const float Fraction=Row==1?Car->SessionLight*.5f:Row==2?Car->Quality*.5f:
                Row==3?(Car->CockpitFov-78)/30.f:float(Row==4?Car->Motion:Car->Hands);
            Box(646,NoteY+9,59*Fraction,6,White);
            Box(646+55*Fraction,NoteY+4,4,16,Red);
        }
        Label(FString(Names[Row])+TEXT("   ")+Current,720,NoteY-2,24,White);
        Text(Help[Row],646,NoteY+40,17,White);
        if(Row==0){
            Text(TEXT("转向幅度"),646,486,14,Soft);
            Text(TEXT("响应示意"),1226,486,14,Soft,1);
            Text(TEXT("轻点"),646,614,14,Soft);
            Text(TEXT("持续按住"),1226,614,14,Soft,1);
            for(int32 J=0;J<=2;++J)
                for(int32 X=694;X<1174;X+=12)Box(X,511+46*J,6,1,Rule);
            for(int32 J=1;J<=3;++J)
                for(int32 Y=511;Y<603;Y+=12)Box(694+120*J,Y,1,6,Rule);
            // Drive::keyDemand at constant speed. The time axis is normalized
            // to the slowest profile, so all three traces share one scale.
            constexpr float Duration[]={1.21f,1.f,.79f};
            for(int32 Pass=1;Pass<=3;++Pass){
                const int32 Profile=(Sim.keyResponse+Pass)%3;
                float Prev=603;
                for(int32 J=1;J<=60;++J){
                    const float T=FMath::Min(1.f,J*Duration[0]/(60.f*Duration[Profile]));
                    const float Ease=T*T*T*(10.f+T*(6.f*T-15.f));
                    const float Linear=.1f+.05f*FMath::SmoothStep(0.f,.38f,T);
                    const float Y=603-92*(Linear*T+(1-Linear)*Ease);
                    Segment(686+J*8,Prev,694+J*8,Y,Pass==3?Red:Fade(White,.47f),Pass==3?4.f:1.8f);
                    Prev=Y;
                }
            }
        }
        Footer();
        return;
    }
    if(Screen==S::Racing && Car->bHolding)
    {
        const auto& Event=Car->Race;
        const bool Field=Event.showField();
        const bool Pit=Run.servicing() || Sim.lane();
        const TCHAR* Modes[]={TEXT("单圈计时"),TEXT("后直道练习"),TEXT("进站演练"),TEXT("周末正赛"),TEXT("快速正赛"),TEXT("第一圈")};
        const TCHAR* Teams[]={TEXT("红牛车队"),TEXT("梅赛德斯车队"),TEXT("法拉利车队")};
        const TCHAR* Items[]={TEXT("继续驾驶"),TEXT("驾驶设置"),TEXT("重新开始"),TEXT("返回车库")};
        const TCHAR* Keys[]={TEXT("ESC"),TEXT("F2"),TEXT("R"),TEXT("G")};
        Veil(.31f);
        LeftShade(837,.95f);
        Shade(341,.91f,true);
        Banner(TEXT("暂停"));
        Box(50,138,4,13,Red); Box(58,138,4,13,Red);
        Label(Event.phase==shsim::RacePhase::Qualifying?TEXT("排位赛"):Modes[Car->Practice],77,134,17,Soft);
        Label(Field?TEXT("比赛暂停"):TEXT("驾驶暂停"),46,168,40,White);
        for(int32 I=0;I<4;++I){
            const float Y=265+I*66.25f;
            const bool Chosen=Car->PauseChoice==I;
            const FLinearColor Tone=Chosen?InkBlue:White;
            Box(46,Y+65,373,1,Rule);
            if(Chosen){Box(46,Y,373,66,Focus);Box(46,Y,5,66,Red);}
            auto Stroke=[&](float X1,float Y1,float X2,float Y2){
                Segment(76+X1,Y+33+Y1,76+X2,Y+33+Y2,Tone,1.65f);
            };
            if(I==0){
                Stroke(-5,-7,6,0);Stroke(6,0,-5,7);Stroke(-5,7,-5,-7);
            }else if(I==1){
                for(int32 J=-1;J<=1;++J){
                    const float X=J==0?-3.f:2.f+J;
                    Stroke(-8,5*J,X,5*J);Stroke(X,5*J-2,X,5*J+2);Stroke(X+2,5*J,8,5*J);
                }
            }else if(I==2){
                for(int32 J=0;J<20;++J){
                    const float A=-2.83f+.26f*J;
                    Stroke(6.5f*FMath::Cos(A),6.5f*FMath::Sin(A),6.5f*FMath::Cos(A+.26f),6.5f*FMath::Sin(A+.26f));
                }
                Stroke(-7,-7,-7,-1);Stroke(-7,-1,-1,-1);
            }else{
                Stroke(-8,7,8,7);Stroke(-7,5,-7,-5);Stroke(-7,-5,0,-8);Stroke(0,-8,7,-5);Stroke(7,-5,7,5);
                Stroke(-4,5,-4,-2);Stroke(4,5,4,-2);Stroke(-4,-2,4,-2);Stroke(-4,1,4,1);
            }
            Label(Items[I],103,Y+21,19,Tone);
            const float KeyW=I==0?40.f:29.f;
            Box(399-KeyW,Y+21,KeyW,24,Fade(Tone,.78f));
            Box(400-KeyW,Y+22,KeyW-2,21,Chosen?Focus:InkBlue);
            Text(Keys[I],399-KeyW*.5f,Y+24,14,Tone,.5f,true);
        }
        Text(Models[Sim.paint],47,592,32,White,0,true);
        Text(Teams[Sim.paint],163,602,16,Soft);
        const float Start=1230-(Pit?209.f:397.f)-(Field?218.f:0.f);
        Box(Start,511,1230-Start,105,Fade(InkBlue,.73f));
        Box(Start,511,1230-Start,1,Fade(White,.43f));
        float Col=Start+18;
        if(Field){
            Text(TEXT("位置"),Col,527,16,White);
            Text(FString::Printf(TEXT("P%d"),Event.position),Col,551,33,White,0,true);
            Text(FString::Printf(TEXT("/ %d"),shsim::RaceControl::fieldSize),Col+48,563,21,Soft,0,true);
            Col+=109;
            Text(TEXT("圈数"),Col,527,16,White);
            Text(FString::FromInt(Event.lap),Col,551,33,White,0,true);
            Text(FString::Printf(TEXT("/ %d"),shsim::RaceControl::laps),Col+28,563,21,Soft,0,true);
            Col+=109;
        }
        if(Pit){
            Text(TEXT("维修区限速"),Col,527,16,White);
            Text(FString::Printf(TEXT("%.0f   KM/H"),shsim::Session::pitLimit*3.6),Col,551,31,White,0,true);
        }else{
            Text(Run.valid?TEXT("本圈"):TEXT("本圈无效"),Col,527,16,Run.valid?White:Warm);
            Text(Clock(Event.phase==shsim::RacePhase::Grid || Run.awaitingLine()?0.:Run.lapTime),Col,551,31,White,0,true);
            Text(TEXT("最佳圈速"),Col+192,527,16,White);
            Text(Run.bestLap>0?Clock(Run.bestLap):FString(TEXT("--:--.---")),Col+192,551,31,White,0,true);
        }
        Footer();
        return;
    }
}
