// Immersive panels share the opening HUD's 1280 x 720 safe area.
using UiLayout=shsim::MenuPointer;
if(Car->MouseUI.question){
    const auto Target=Car->MouseUI.question;
    Veil(.68f);
    Box(400,234,480,255,Base);Box(400,234,480,4,Red);
    Label(Target==UiLayout::Quit?TEXT("退出极速之境？"):Target==UiLayout::ToGarage?TEXT("返回车库？"):
        Target==UiLayout::Restart?TEXT("重新开始？"):TEXT("切换驾驶模式？"),640,277,30,White,.5f);
    Text(Target==UiLayout::Quit?TEXT("确认后将关闭游戏。"):TEXT("这会结束当前场次，未完成的成绩将丢失。"),640,336,17,Soft,.5f);
    const auto YesArea=UiLayout::accept(),NoArea=UiLayout::cancel();
    Box(NoArea.x,NoArea.y,NoArea.w,NoArea.h,Muted);
    Box(YesArea.x,YesArea.y,YesArea.w,YesArea.h,Red);
    Label(TEXT("取消    ESC"),539,407,17,White,.5f);
    Label(TEXT("确认    ENTER"),741,407,17,White,.5f);
    return;
}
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
            Keycap(TEXT("TAB"),413,680,42,1);
            Text(TEXT("切换页面"),465,683,15,White);
            Text(TEXT("点击选项或滚轮调整"),604,683,15,Soft);
            Keycap(TEXT("ESC"),890,680,42,1);
            Text(TEXT("取消更改"),944,683,15,White);
            Box(1054,670,180,43,Red);
            Keycap(TEXT("ENTER"),1067,680,62,1);
            Text(TEXT("保存返回"),1142,683,15,White);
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
        const bool Extended=Car->MouseUI.tab>=3;
        const float NoteY=Extended?446.f:Row==0?398.f:554.f;
        Shade(Extended?652.f:Row==0?485.f:310.f,.98f,true);
        Box(600,NoteY-12,680,674-NoteY,Fade(InkBlue,.47f));
        Box(-OX/K,80,600+OX/K,582,Panel);
        Banner(TEXT("设置"));
        const TCHAR* TabTitles[]={TEXT("通用"),TEXT("比赛"),TEXT("操控"),TEXT("驾驶"),TEXT("设备")};
        for(int32 Page=0;Page<UiLayout::tabCount;++Page){
            const auto R=UiLayout::tabRect(Page);
            const bool Active=Page==Car->MouseUI.tab;
            Box(R.x,R.y,R.w,R.h,Active?Fade(White,.13f):Fade(White,.045f));
            if(Active)Box(R.x,R.y+R.h-3,R.w,3,Red);
            Label(TabTitles[Page],R.x+R.w*.5f,R.y+15,18,Active?White:Soft,.5f);
        }
        if(Car->MouseUI.tab){
            const bool HandlingPage=Car->MouseUI.tab==2;
            const TCHAR* RaceLabels[]={TEXT("动态赛车线"),TEXT("驾驶界面"),TEXT("赛道小地图"),TEXT("驾驶机位"),
                TEXT("正赛距离"),TEXT("轮胎消耗"),TEXT("最佳圈幽灵车")};
            const TCHAR* Guide[]={TEXT("关闭"),TEXT("仅弯道"),TEXT("全程"),TEXT("仅刹车"),TEXT("仅弯心")};
            const TCHAR* Styles[]={TEXT("新手"),TEXT("标准"),TEXT("沉浸")};
            const TCHAR* Views[]={TEXT("跟车"),TEXT("座舱"),TEXT("T-Cam"),TEXT("头盔"),TEXT("前翼"),TEXT("远跟车")};
            const TCHAR* Lengths[]={TEXT("3 圈"),TEXT("5 圈"),TEXT("10 圈"),TEXT("14 圈"),TEXT("28 圈"),TEXT("56 圈")};
            const TCHAR* Rates[]={TEXT("1 倍"),TEXT("2 倍"),TEXT("3 倍"),TEXT("5 倍"),TEXT("自动")};
            const TCHAR* RaceValues[]={Guide[Car->GuideMode],Styles[Car->HudStyle],Car->MapMode?TEXT("开"):TEXT("关"),
                Views[Car->CameraMode],Lengths[Car->RaceLength],Rates[Car->WearRate],Car->GhostMode?TEXT("开"):TEXT("关")};
            const TCHAR* RaceTips[]={TEXT("红色减速，黄色收油，绿色可加速。提示不会接管方向。"),
                TEXT("选择适合驾驶习惯的信息量，地图可单独开关。"),TEXT("控制小地图。按 H 另可查看四轮遥测。"),
                TEXT("驾驶时按 C 也可以切换机位。"),TEXT("用于下一场正赛，不改变当前比赛的终点。"),
                TEXT("用于下一场驾驶。倍数越高，轮胎磨损越快。"),TEXT("有个人最佳有效圈轨迹后可进行对照。")};
            const TCHAR* HandlingLabels[]={TEXT("键盘油门与制动"),TEXT("防抱死辅助"),TEXT("牵引力辅助"),TEXT("赛车线宽度"),
                TEXT("车载机位高度"),TEXT("车载机位俯仰"),TEXT("建议挡位")};
            const TCHAR* Pedals[]={TEXT("直接"),TEXT("渐进"),TEXT("柔和")};
            const TCHAR* Strength[]={TEXT("关闭"),TEXT("低"),TEXT("高")};
            const TCHAR* LineWidths[]={TEXT("窄"),TEXT("标准"),TEXT("宽")};
            const TCHAR* Heights[]={TEXT("-4 cm"),TEXT("-2 cm"),TEXT("0 cm"),TEXT("+2 cm"),TEXT("+4 cm")};
            const TCHAR* Pitches[]={TEXT("-4°"),TEXT("-2°"),TEXT("0°"),TEXT("+2°"),TEXT("+4°")};
            const TCHAR* HandlingValues[]={Pedals[Car->PedalMode],Strength[Car->BrakeAssist],Strength[Car->TractionAssist],
                LineWidths[Car->LineWeight],Heights[Car->SeatHeight],Pitches[Car->SeatPitch],Car->ShowAdvice?TEXT("开"):TEXT("关")};
            const TCHAR* HandlingTips[]={TEXT("仅调整键盘油门与刹车的响应速度，保留手柄和踏板输入。"),
                TEXT("重刹接近抱死时减小制动力。关闭后由车手控制。"),
                TEXT("驱动轮打滑时收小油门，帮助控制出弯加速。"),
                TEXT("调整路面标记的宽度。请在比赛与辅助页开启赛车线。"),
                TEXT("正值上移，负值下移。适用于座舱、头盔及 T-Cam。"),
                TEXT("正值抬头，负值低头。适用于座舱、头盔及 T-Cam。"),
                TEXT("控制推荐挡位提示，实际挡位仍由仪表显示。")};
            const bool DevicePage=Car->MouseUI.tab==4;
            const TCHAR* SessionLabels[]={TEXT("变速箱"),TEXT("键盘抓地辅助"),TEXT("座舱 Halo"),TEXT("场次天气"),
                TEXT("十四号弯教练"),TEXT("显示模式"),TEXT("帧率上限")};
            const TCHAR* SkyNames[]={TEXT("动态"),TEXT("干地"),TEXT("小雨"),TEXT("大雨")};
            const TCHAR* Displays[]={TEXT("保持"),TEXT("窗口"),TEXT("无边框")};
            const TCHAR* Caps[]={TEXT("不限"),TEXT("60"),TEXT("90"),TEXT("120"),TEXT("144")};
            const TCHAR* SessionValues[]={Car->Transmission?TEXT("手动"):TEXT("自动"),Car->GripAssist?TEXT("开"):TEXT("关"),
                Car->ShowHalo?TEXT("显示"):TEXT("隐藏"),SkyNames[Car->WeatherMode],Car->CoachMode?TEXT("开"):TEXT("关"),
                Displays[Car->DisplayMode],Caps[Car->FrameLimit]};
            const TCHAR* SessionTips[]={TEXT("手动模式用 Q 降挡、E 升挡。停稳按 X 切换倒挡。"),
                TEXT("关闭后保留按键渐进，油刹和转向不再按抓地余量修正。"),
                TEXT("控制座舱和头盔视角的保护架。T-Cam 仍显示完整结构。"),
                TEXT("下一场生效。动态正赛会变天，练习时按 N 切换降雨。"),
                TEXT("后直道练习显示刹车点、抱死和弯心速度。按 2 重试。"),
                TEXT("保存后应用。无边框使用桌面分辨率。"),
                TEXT("上限用于控制功耗和帧时间，实际帧率取决于硬件。")};
            const TCHAR* HardwareLabels[]={TEXT("方向盘"),TEXT("物理转动范围"),TEXT("满舵行程"),TEXT("油门轴"),
                TEXT("制动轴"),TEXT("反转踏板"),TEXT("附加转向死区")};
            const TCHAR* Devices[]={TEXT("关闭"),TEXT("启用"),TEXT("力反馈")};
            const TCHAR* Arcs[]={TEXT("360°"),TEXT("540°"),TEXT("720°"),TEXT("900°"),TEXT("1080°")};
            const TCHAR* Locks[]={TEXT("300°"),TEXT("360°"),TEXT("450°"),TEXT("540°")};
            const TCHAR* Channels[]={TEXT("Y"),TEXT("Z"),TEXT("Rx"),TEXT("Ry"),TEXT("Rz"),TEXT("滑块 1"),TEXT("滑块 2")};
            const TCHAR* Reversed[]={TEXT("无"),TEXT("油门"),TEXT("制动"),TEXT("双踏板")};
            const TCHAR* Dead[]={TEXT("0%"),TEXT("2%"),TEXT("4%"),TEXT("6%")};
            const TCHAR* HardwareValues[]={Devices[Car->DeviceMode],Arcs[Car->WheelArc],Locks[Car->LockArc],Channels[Car->GasChannel],
                Channels[Car->BrakeChannel],Reversed[Car->PedalInvert],Dead[Car->WheelDead]};
            const TCHAR* HardwareTips[]={TEXT("力反馈须单独选中，保存后生效。连接后请先松开踏板。"),
                TEXT("选择驱动内设置的总转角，例如 900°。"),
                TEXT("方向盘转过一半行程时达到单边最大转角。"),
                TEXT("踩下油门，检查绿色进度条。松开时应回到零。"),
                TEXT("踩下刹车，检查红色进度条。请使用独立踏板轴。"),
                TEXT("松开踏板时读数为满格，可尝试反转对应踏板。"),
                TEXT("回正后仍有漂移时，可在基础死区上再加少量余量。")};
            const auto Extra=DevicePage?HardwareLabels:Extended?SessionLabels:HandlingPage?HandlingLabels:RaceLabels;
            const auto Values=DevicePage?HardwareValues:Extended?SessionValues:HandlingPage?HandlingValues:RaceValues;
            const auto Tips=DevicePage?HardwareTips:Extended?SessionTips:HandlingPage?HandlingTips:RaceTips;
            static_assert(UE_ARRAY_COUNT(RaceLabels)==UiLayout::extraCount && UE_ARRAY_COUNT(HandlingLabels)==UiLayout::extraCount &&
                UE_ARRAY_COUNT(RaceValues)==UiLayout::extraCount && UE_ARRAY_COUNT(HandlingValues)==UiLayout::extraCount &&
                UE_ARRAY_COUNT(RaceTips)==UiLayout::extraCount && UE_ARRAY_COUNT(HandlingTips)==UiLayout::extraCount);
            for(int32 I=0;I<UiLayout::extraCount;++I){
                const bool Chosen=Row==I;
                const float Y=UiLayout::rowY(I,true);
                const FLinearColor Tone=Chosen?InkBlue:White;
                Box(46,Y+48,512,1,Rule);
                if(Chosen){Box(46,Y,512,49,Focus);Box(46,Y,5,49,Red);}
                Label(Extra[I],64,Y+13,18,Tone);
                Label(Values[I],476,Y+13,18,Tone,.5f);
                for(int32 D=-1;D<=1;D+=2){
                    Segment(476+D*52,Y+19,476+D*57,Y+24,Tone,1.5f);
                    Segment(476+D*57,Y+24,476+D*52,Y+29,Tone,1.5f);
                }
            }
            Label(FString(Extra[Row])+TEXT("     ")+Values[Row],646,NoteY-2,24,White);
            Text(Tips[Row],646,NoteY+42,16,White);
            if(Extended){
                Box(622,134,612,283,Fade(Panel,.86f));
                Box(622,134,3,283,Red);
                Label(DevicePage?TEXT("实时输入"):TEXT("快速操作"),657,157,24,White);
                if(DevicePage){
                    const bool Duplicate=Car->DeviceMode && Car->GasChannel==Car->BrakeChannel;
                    const bool Offline=Car->DeviceMode && !Car->HasWheel();
                    const TCHAR* Connection=Car->bWheelOverride?TEXT("启动参数优先"):Duplicate?TEXT("踏板轴重复"):
                        Offline?TEXT("未检测到方向盘"):Car->HasWheel()?TEXT("方向盘已连接"):TEXT("键盘  /  手柄");
                    Text(Connection,1200,162,16,Duplicate || Offline?Warm:Soft,1);
                    const double Data[]={Car->TestAxes.steer,Car->TestAxes.throttle,Car->TestAxes.brake};
                    const TCHAR* AxisNames[]={TEXT("转向"),TEXT("油门"),TEXT("制动")};
                    for(int32 I=0;I<3;++I){
                        const float Y=225+I*52;
                        Text(AxisNames[I],657,Y-11,16,Soft);
                        Box(736,Y-4,360,8,Muted);
                        const float Origin=I?736:916;
                        const float Amount=Data[I]*(I?360:180);
                        if(FMath::Abs(Amount)>.1f)Box(Origin+FMath::Min(0.f,Amount),Y-4,FMath::Abs(Amount),8,I==2?Red:I?Mint:White);
                        if(!I)Box(915,Y-9,2,18,Soft);
                        Text(FString::Printf(TEXT("%.0f%%"),100.*Data[I]),1200,Y-12,18,White,1,true);
                    }
                    Text(TEXT("F5   重新检测           预览时不会输出力反馈"),657,373,15,Soft);
                }else{
                    const TCHAR* Actions[]={TEXT("升挡  /  降挡"),TEXT("切换倒挡"),TEXT("轮胎策略"),TEXT("确认进站"),TEXT("回看驾驶")};
                    const TCHAR* Keyboard[]={TEXT("E  /  Q"),TEXT("X"),TEXT("M"),TEXT("P"),TEXT("F6")};
                    const TCHAR* Gamepad[]={TEXT("A  /  十字键下"),TEXT("按左摇杆"),TEXT("十字键右"),TEXT("X"),TEXT("暂停菜单")};
                    Text(TEXT("键盘"),935,165,15,Soft,1);Text(TEXT("手柄"),1198,165,15,Soft,1);
                    for(int32 I=0;I<5;++I){
                        const float Y=211+I*39;
                        Box(657,Y-8,541,1,Fade(White,.1f));
                        Text(Actions[I],657,Y,16,Soft);
                        Label(Keyboard[I],935,Y,16,White,1);
                        Label(Gamepad[I],1198,Y,16,White,1);
                    }
                }
            }else if(Row==0 && HandlingPage){
                const TCHAR* Explanations[]={TEXT("按下立即响应，松开时快速卸力。"),TEXT("按住逐渐加深，松开后回落。"),
                    TEXT("用更长时间建立输入，方便细调。")};
                Keycap(TEXT("W"),646,NoteY+94,29,1);
                Keycap(TEXT("S"),682,NoteY+94,29,1);
                Text(Explanations[Car->PedalMode],730,NoteY+97,16,Soft);
            }else if(Row==0){
                for(int32 I=0;I<6;++I) Skew(659+64*I,NoteY+96,50,19,I<2?Red:I<4?Warm:Mint,6);
                Text(TEXT("制动"),662,NoteY+130,16,White);
                Text(TEXT("收油"),790,NoteY+130,16,White);
                Text(TEXT("加速"),918,NoteY+130,16,White);
            }
            Footer();
            return;
        }
        FString Current;
        for(int32 I=0;I<9;++I){
            const bool Chosen=Row==I;
            const float Y=UiLayout::rowY(I,false);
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
        if(Car->MouseUI.pit){
            #include "ShanghaiStrategy.inl"
            return;
        }
        const auto& Event=Car->Race;
        const bool Field=Event.showField();
        const bool Pit=Run.servicing() || Sim.lane();
        const TCHAR* Modes[]={TEXT("单圈计时"),TEXT("后直道练习"),TEXT("进站演练"),TEXT("周末正赛"),TEXT("快速正赛"),TEXT("第一圈")};
        const TCHAR* Teams[]={TEXT("红牛车队"),TEXT("梅赛德斯车队"),TEXT("法拉利车队")};
        const TCHAR* Items[]={TEXT("继续驾驶"),TEXT("驾驶设置"),TEXT("重新开始"),TEXT("返回车库"),TEXT("进站策略"),TEXT("即时回看")};
        const TCHAR* Keys[]={TEXT("ESC"),TEXT("F2"),TEXT("R"),TEXT("G"),TEXT("P"),TEXT("F6")};
        Veil(.31f);
        LeftShade(837,.95f);
        Shade(341,.91f,true);
        Banner(TEXT("暂停"));
        Box(50,138,4,13,Red); Box(58,138,4,13,Red);
        Label(Event.phase==shsim::RacePhase::Qualifying?TEXT("排位赛"):Modes[Car->Practice],77,134,17,Soft);
        Label(Field?TEXT("比赛暂停"):TEXT("驾驶暂停"),46,168,40,White);
        for(int32 I=0;I<UiLayout::pauseCount;++I){
            const float Y=UiLayout::pauseRow(I).y;
            const bool Chosen=Car->PauseChoice==I;
            const FLinearColor Tone=Chosen?InkBlue:White;
            Box(46,Y+62,373,1,Rule);
            if(Chosen){Box(46,Y,373,62,Focus);Box(46,Y,5,62,Red);}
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
            }else if(I==5){
                Stroke(8,-7,-1,0);Stroke(-1,0,8,7);Stroke(-1,-7,-10,0);Stroke(-10,0,-1,7);
            }else if(I==4){
                Ring(76,Y+33,8,Tone,1.6f);Ring(76,Y+33,3,Tone,1.6f);
            }else{
                Stroke(-8,7,8,7);Stroke(-7,5,-7,-5);Stroke(-7,-5,0,-8);Stroke(0,-8,7,-5);Stroke(7,-5,7,5);
                Stroke(-4,5,-4,-2);Stroke(4,5,4,-2);Stroke(-4,-2,4,-2);Stroke(-4,1,4,1);
            }
            const bool Empty=I==5 && (!Car->Tape || Car->Tape->Count==0);
            Label(Empty?TEXT("起步后可回看"):Items[I],103,Y+21,19,Empty?Fade(Tone,.55f):Tone);
            const float KeyW=I==0?40.f:29.f;
            Box(399-KeyW,Y+21,KeyW,24,Fade(Tone,.78f));
            Box(400-KeyW,Y+22,KeyW-2,21,Chosen?Focus:InkBlue);
            Text(Keys[I],399-KeyW*.5f,Y+24,14,Tone,.5f,true);
        }
        Text(Models[Sim.paint],47,624,22,White,0,true);
        Text(Teams[Sim.paint],163,627,15,Soft);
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
            Text(FString::Printf(TEXT("/ %d"),Event.lapLimit),Col+28,563,21,Soft,0,true);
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
