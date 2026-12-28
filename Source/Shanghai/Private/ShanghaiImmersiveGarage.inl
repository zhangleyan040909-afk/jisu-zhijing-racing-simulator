    if(Screen==S::Select)
    {
        const int32 Team=Sim.paint, Mode=Car->Practice;
        const TCHAR* Names[]={TEXT("红牛车队"),TEXT("梅赛德斯车队"),TEXT("法拉利车队")};
        const TCHAR* Numbers[]={TEXT("1"),TEXT("44"),TEXT("16")};
        const TCHAR* Profiles[]={TEXT("入弯灵敏"),TEXT("直道低阻"),TEXT("弯中稳定")};
        const TCHAR* Modes[]={TEXT("单圈计时"),TEXT("十四号弯训练"),TEXT("进站演练"),TEXT("排位赛 + 正赛"),TEXT("快速正赛"),TEXT("序章 · 第一圈")};
        constexpr int32 StageLaps[]={3,5,10,14,28,56};
        const int32 LapCount=StageLaps[Car->RaceLength];
        const FString Summaries[]={
            TEXT("挑战个人最佳圈速"),TEXT("重刹练习    /    415 m 计时段"),TEXT("距车位 110 m    /    限速 80"),
            FString::Printf(TEXT("1 圈排位    /    %d 圈正赛"),LapCount),FString::Printf(TEXT("%d 圈    /    6 车    /    末位发车"),LapCount),TEXT("清晨    /    车队无线电")};
        const TCHAR* Start=Mode==5?TEXT("进入座舱"):Mode==4?TEXT("开始正赛"):Mode==3?TEXT("开始排位"):TEXT("开始驾驶");
        const FLinearColor Scarlet(.82f,.024f,.016f), Rail(.005f,.006f,.008f), Selected(.019f,.022f,.026f);
        const FLinearColor Hairline=Fade(Soft,.21f);
        auto Chevron=[&](float X,float Y,float R,FLinearColor Color,float Weight) {
            Segment(X,Y-R,X+R,Y,Color,Weight);
            Segment(X+R,Y,X,Y+R,Color,Weight);
        };
        auto Hint=[&](const TCHAR* Key,const TCHAR* Caption,float X,float Width) {
            Keycap(Key,X,680,Width,1.f);
            Text(Caption,X+Width+10,683,15,Soft);
        };
        // Cover the side gutters as well as the 16:9 safe area on wider displays.
        DrawRect(Rail,0,OY+662*K,W,H-(OY+662*K));
        DrawRect(Hairline,0,OY+662*K,W,K);
        if(Car->bModeList)
        {
            const TCHAR* Details[]={
                TEXT("计时线起跑，跑完一圈后对照最佳成绩。"),
                TEXT("沿后直道加速，在发卡弯前练习重刹。"),
                TEXT("已预约软胎。对准停车线，按住制动完成换胎。"),
                TEXT("排位成绩决定发车顺序。无效圈从末位发车。"),
                TEXT("从第六位发车，正赛距离可在设置中选择。"),
                TEXT("进入座舱，回应工程师后从维修区起步。")};
            Box(-OX/K,80,W/K,582,Fade(InkBlue,.34f));
            LeftShade(950,1.f);
            Shade(412,.88f,true);
            Banner(TEXT("驾驶模式"));
            Label(TEXT("选择模式"),46,126,40,White);
            Box(46,212,374,1,Hairline);
            for(int32 I=0;I<6;++I) {
                const float Y=UiLayout::modeRow(I).y;
                const bool Active=Mode==I;
                const FLinearColor RowInk=Active?InkBlue:White;
                if(Active) {
                    Box(46,Y,374,64,FLinearColor(.92f,.90f,.86f));
                    Box(46,Y,5,64,Scarlet);
                }
                Box(46,Y+63,374,1,Hairline);
                Text(FString::Printf(TEXT("%02d"),I+1),66,Y+20,20,Active?Scarlet:Soft,0,true);
                Label(Modes[I],101,Y+20,19,RowInk);
                Chevron(386,Y+32,6,RowInk,1.8f);
            }
            const auto MapModeXY=TrackOutline(544,259,238,234,Soft,2.5f);
            const double StartAt=Mode==1?3390.:Mode==2?5240.:Mode==5?5350.:0.;
            const double Span=Mode==1?1521.:Mode==2?110.:Mode==5?260.:shsim::Circuit::Length;
            auto Locate=[&](double Along){const auto P=Sim.track.at(Along);return MapModeXY({-P.x,-P.y});};
            auto From=Locate(StartAt);
            for(int32 J=1;J<=120;++J){
                const auto To=Locate(StartAt+Span*J/120.);
                Segment(From.X,From.Y,To.X,To.Y,Mode==1?Scarlet:White,3.5f);
                From=To;
            }
            const auto Pin=Locate(Mode==1?4796.:StartAt);
            Ring(Pin.X,Pin.Y,6,Mint,3.f);
            Label(Models[Team],854,303,33,White);
            Text(Car->Transmission?TEXT("手动变速箱     Q / E  换挡"):TEXT("自动变速箱     X  倒挡"),854,362,17,Soft);
            Text(Summaries[Mode],854,402,17,White);
            Text(TEXT("F2     调整驾驶设置"),854,445,15,Soft);
            Label(Modes[Mode],540,520,37,White);
            Text(Details[Mode],540,579,19,White);
            Hint(TEXT("1 - 6"),TEXT("直接选择"),46,45);
            Text(TEXT("上下选模式   /   左右选车          手柄   A 出发    Y 收起"),230,683,15,Soft);
            Hint(TEXT("TAB / ESC"),TEXT("收起"),961,84);
            Hint(TEXT("ENTER"),Start,1098,60);
        }
        else
        {
            const float A=Car->bOpeningStage?FMath::SmoothStep(0.f,.56f,Car->SelectAge):1.f;
            const float Lift=12.f*(1.f-A);
            const float Edge=OX+316*K;
            DrawRect(InkBlue,0,OY+80*K,Edge,480*K);
            if(SideFade) DrawTexture(SideFade,Edge,OY+80*K,208*K,480*K,0,0,1,1,InkBlue);
            Banner(TEXT("车库"));
            for(int32 I=0;I<3;++I) Skew(46+8*I,126,5,16,Scarlet,7);
            Label(TEXT("选择赛车"),80,122,18,White);

            Box(1057,108,181,37,Fade(InkBlue,.8f));
            Chevron(1075,126,-5,White,1.5f);
            Keycap(TEXT("Q / E"),1091,114,43,1.f);
            Label(TEXT("环绕视角"),1145,117,14,White);
            Chevron(1220,126,5,White,1.5f);

            Skew(45,200+Lift,42,27,Fade(Team==2?Scarlet:TeamColours[Team],A),5);
            Text(Numbers[Team],68,200+Lift,22,Fade(Team==2?White:InkBlue,A),.5f,true);
            Label(Names[Team],102,199+Lift,22,Fade(White,A));
            // Three 1800 x 260 rows. Crop unused space to keep the wordmark clear of the car.
            if(ChassisNames)
                DrawTexture(ChassisNames,OX+39*K,OY+(230+Lift)*K,272*K,122.78f*K,0,Team/3.f,.32f,1.f/3.f,Fade(White,A));
            else Text(Models[Team],45,238+Lift,86,Fade(White,A),0,true);
            Text(Traits[Team],46,351+Lift,18,Fade(Soft,A));
            Box(135,354+Lift,1,16,Fade(Soft,.56f*A));
            Text(Profiles[Team],153,351+Lift,18,Fade(Soft,A));

            Box(46,421,267,1.5f,Hairline);
            for(int32 J=0;J<4;++J) for(int32 I=0;I<5;++I)
                if((I+J)%2==0) Skew(48+4*I-J,448+4*J,4,4,Soft,1);
            Label(TEXT("驾驶模式"),76,445,15,Soft);
            Keycap(TEXT("TAB"),275,444,38,1.f);
            Label(Modes[Mode],46,475,28,White);
            Chevron(300,492,6,Scarlet,2.6f);
            Text(Summaries[Mode],46,514,16,Soft);

            DrawRect(Rail,0,OY+559*K,W,103*K);
            DrawRect(Hairline,0,OY+559*K,W,K);
            Keycap(TEXT("A"),46,599,30,1.f);
            Keycap(TEXT("D"),635,599,30,1.f);
            for(int32 I=0;I<3;++I) {
                const bool Active=I==Team;
                const float X=UiLayout::carRow(I).x;
                if(Active) {
                    Box(X,560,172,102,Selected);
                    Box(X,657,172,5,Scarlet);
                    Segment(X+140,601,X+145,606,Scarlet,3);
                    Segment(X+145,606,X+154,595,Scarlet,3);
                }
                Box(X,560,1,102,Hairline);
                Text(Models[I],X+86,584,27,Active?White:Soft,.5f,true);
                Text(Names[I],X+86,619,13,Active?White:Soft,.5f);
            }
            Box(614,560,1,102,Hairline);
            Text(Car->Transmission?TEXT("手动    /    8 速"):TEXT("自动    /    8 速"),784,585,17,White,.5f);
            Text(Car->HasWheel()?TEXT("方向盘在线"):TEXT("鼠标右键暂停"),784,618,14,Car->HasWheel()?Mint:Soft,.5f);
            Skew(896,574,327,73,Scarlet,14);
            Label(Start,966,595,25,White);
            Keycap(TEXT("ENTER"),1081,599,54,1.f);
            Segment(1158,611,1180,611,White,3);
            Chevron(1171,611,9,White,3);

            Hint(TEXT("Q / E"),TEXT("环绕视角"),46,43);
            Hint(TEXT("1 - 6"),TEXT("驾驶模式"),183,43);
            Hint(TEXT("F2"),TEXT("驾驶设置"),321,30);
            Hint(TEXT("B"),Car->IsClay()?TEXT("恢复涂装"):TEXT("白模"),447,26);
            Text(TEXT("拖动环绕   滚轮缩放"),581,683,15,Soft);
            Hint(TEXT("F3"),TEXT("摄影  /  F4 机位  F9 拍照"),758,31);
            Hint(TEXT("0"),TEXT("重播开场"),1005,25);
            Hint(TEXT("ESC"),TEXT("退出"),1148,44);
            if(A<1.f) Veil(1.f-A);
        }
        if(Car->SwapAge<.8f) {
            const float P=Car->SwapAge;
            Veil(FMath::SmoothStep(0.f,.29f,P)*(1-FMath::SmoothStep(.45f,.79f,P)));
            const float Sweep=FMath::SmoothStep(0.f,.8f,P);
            DrawRect(Fade(TeamColours[Team],.58f*FMath::Sin(UE_PI*Sweep)),Sweep*W,0,K*2,H);
        }
        return;
    }
