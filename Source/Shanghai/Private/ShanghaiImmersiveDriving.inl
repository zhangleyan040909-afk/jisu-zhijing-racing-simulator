// Immersive layout, in 1280 x 720 logical pixels. Keep the racing line clear.
{
    const auto& R=SessionRace;
    const auto& V=Sim.car;
    const bool Field=R.showField(), Grid=R.phase==shsim::RacePhase::Grid;
    const bool Qualifying=R.phase==shsim::RacePhase::Qualifying;
    const bool Finished=R.phase==shsim::RacePhase::Finished;
    const bool PitUI=Car->WheelMenu>0.f || Run.servicing();
    const bool Coaching=Car->Practice==1 && Car->CoachMode && Sim.road.s>=4250. && Sim.road.s<5030. && !Run.requested;
    const FString Gear=V.gear<0?FString(TEXT("R")):FString::FromInt(V.gear);
    const bool DataOpen=Car->HasTelemetry() && !PitUI && !Finished;
    const FLinearColor Team=TeamColours[Sim.paint];
    const FString Best=Run.bestLap>0.?Clock(Run.bestLap):FString(TEXT("--:--.---"));
    const FString LapTime=Clock(Grid || Run.awaitingLine()?0.:Run.lapTime);
    const bool Quiet=Car->HudStyle==2;
    const bool Novice=Car->HudStyle==0;
    const bool Pod=Car->CameraMode==2 || Car->CameraMode==4;
    const auto& Trace=Car->Trace;
    const TCHAR* Corners[]={TEXT("左前"),TEXT("右前"),TEXT("左后"),TEXT("右后")};
    int32 Worst=0;
    auto Risk=[](const auto& W){return W.failed()?300:W.leaking()?200:W.wearPercent();};
    for(int32 I=1;I<4;++I)if(Risk(V.wheels[I])>Risk(V.wheels[Worst]))Worst=I;
    const auto& WorstWheel=V.wheels[Worst];
    const int32 RiskLevel=Risk(WorstWheel);
    if(Finished){
        Veil(.65f);
        Sprint(480,75,320);
        Box(372,172,536,373,Base);
        Box(372,172,536,4,Team);
        Label(TEXT("比赛结束"),408,205,32,White);
        Text(FString::Printf(TEXT("P%d  /  %d"),R.position,shsim::RaceControl::fieldSize),872,205,32,Team,1,true);
        Box(408,266,464,1,Muted);
        Label(TEXT("比赛用时"),408,289,20,White);
        Text(Clock(R.finishTime),872,284,27,White,1,true);
        Text(TEXT("最快单圈"),408,345,18,Soft);
        Text(Best,872,341,23,White,1,true);
        Text(FString::Printf(TEXT("发车   P%d          进站   %d          接触   %d"),R.gridPosition,Run.stops,R.contacts),408,400,18,Soft);
        const FString Debrief=Trace.lossTurn>0
            ? FString::Printf(TEXT("最大失时  T%02d   +%.3f s"),Trace.lossTurn,Trace.loss)
            : FString::Printf(TEXT("抱死  %d 次"),Trace.locks);
        Text(FString::Printf(TEXT("最高车速  %.0f km/h"),Trace.topSpeed),408,432,16,Mint);
        Text(Debrief,872,432,16,Soft,1);
        Box(408,461,464,1,Muted);
        Keycap(TEXT("5"),409,488,28,1);
        Text(TEXT("再赛一场"),449,490,17,White);
        Keycap(TEXT("F6"),576,488,34,1);
        Text(TEXT("即时回看"),622,490,17,White);
        Keycap(TEXT("G"),758,488,28,1);
        Text(TEXT("返回车库"),872,490,17,White,1);
    }else{
        Box(40,34,101,52,Base);
        Skew(134,34,114,52,Base,9);
        if(Field){
            Text(FString::Printf(TEXT("P%d"),R.position),54,39,35,White,0,true);
            Text(FString::Printf(TEXT("/ %d"),shsim::RaceControl::fieldSize),104,58,15,Soft,0,true);
            Label(TEXT("圈数"),152,59,14,Soft);
            Text(FString::FromInt(R.lap),181,45,26,White,0,true);
            Text(FString::Printf(TEXT("/ %d"),R.lapLimit),213,58,15,Soft,0,true);
        }else{
            const TCHAR* Mode=Qualifying?TEXT("排位赛"):Tutorial?TEXT("序章"):Car->Practice==1?TEXT("直道练习"):
                Car->Practice==2?TEXT("进站演练"):TEXT("单圈计时");
            Label(Mode,88,49,18,White,.5f);
            if(Quiet)Text(LapTime,235,49,18,Run.valid?White:Warm,1,true);
            else if(Car->Practice==1)Label(TEXT("T14"),192,48,20,Mint,.5f);
            else if(Car->Practice==2)Label(TEXT("PIT"),192,48,20,Warm,.5f);
            else Text(FString::Printf(TEXT("LAP  %02d"),Run.lap),193,47,20,White,.5f,true);
        }
        Skew(252,44,35,31,Fade(Base,.75f),5);
        Skew(265,55,4,9,White,1.5f);
        Skew(271,55,4,9,White,1.5f);

        if(!PitUI && !Grid && !Quiet && !DataOpen && Field && R.safetyLeft<=0. && Run.valid && !Run.awaitingLine()){
            auto ShowInterval=[&](float Y,const TCHAR* Title,double Value,int32 Place){
                if(Place<1||Place>shsim::RaceControl::fieldSize)return;
                Box(40,Y,194,25,Base);
                Label(Title,50,Y+4,14,Soft);
                Text(FString::Printf(TEXT("P%d"),Place),105,Y+3,15,White,0,true);
                Text(Value>=0?FString::Printf(TEXT("%.3f s"),Value):FString(TEXT("—")),223,Y+3,16,White,1,true);
            };
            ShowInterval(88,TEXT("前车"),Car->Nearby.ahead,R.position-1);
            ShowInterval(114,TEXT("后车"),Car->Nearby.behind,R.position+1);
        }
        if(Coaching && !Quiet && !DataOpen){
            const auto& Drill=Car->Coach;
            const bool Done=Drill.split>0.;
            const float Left=989;
            Box(Left,33,250,154,Base);
            Box(Left,33,250,3,Drill.invalid?Warm:Mint);
            Label(Done?TEXT("练习复盘"):TEXT("重刹训练"),1004,47,17,White);
            Text(Done?TEXT("2   重试"):TEXT("T14"),1222,46,17,Soft,1);
            Box(1005,75,216,1,Muted);
            auto Readout=[&](const TCHAR* Name,const FString& Mark,float Y,FLinearColor Hue){
                Text(Name,1005,Y,15,Soft); Text(Mark,1222,Y-2,18,Hue,1,true);
            };
            const auto To=shsim::BrakeCoach::apex-Sim.road.s;
            if(Drill.brakeAt<0.) Readout(TEXT("距弯心"),FString::Printf(TEXT("%.0f m"),FMath::Max(To,0.)),88,White);
            else Readout(TEXT("起刹距离"),FString::Printf(TEXT("%.0f m"),Drill.brakeAt),88,White);
            Readout(Drill.apexKph<0.?TEXT("前轮抱死"):TEXT("弯心车速"),Drill.apexKph<0.?
                FString::Printf(TEXT("%.2f s"),Drill.lockSeconds):FString::Printf(TEXT("%.0f km/h"),Drill.apexKph),119,
                Drill.lockSeconds>.1?Warm:White);
            if(Done)Readout(TEXT("415 m  用时"),Drill.invalid?FString(TEXT("无效")):FString::Printf(TEXT("%.3f s"),Drill.split),150,Drill.invalid?Warm:Mint);
            else if(Drill.invalid)Text(TEXT("本次无效    /    2   重新练习"),1005,151,15,Warm);
            else Text(To<0.?TEXT("回正方向，渐进给油"):Drill.brakeAt<0.?TEXT("留意左侧距离牌"):Drill.lockSeconds>.1?
                TEXT("前轮抱死，放松制动"):TEXT("转向时逐步松开刹车"),1005,151,15,Mint);
        }else if(!Run.servicing() && !Sim.lane() && !Quiet){
            for(int32 I=0;I<3;++I) {
                const float X=1024+73*I;
                const bool Active=!Grid && !Run.awaitingLine() && I==Run.completedSectors;
                Box(X,31,71,19,Active?(Run.valid?Mint:Warm):Base);
                Text(FString::Printf(TEXT("S%d"),I+1),X+35,32,14,Active?InkBlue:White,.5f,true);
            }
            Box(1024,51,217,77,Base);
            const bool Known=Trace.known && Run.valid && !Grid && !Run.outLap && !Run.awaitingLine();
            Label(TEXT("本圈"),1035,55,15,Soft);
            Text(LapTime,1229,53,19,Run.valid?White:Warm,1,true);
            Label(TEXT("最佳"),1035,78,15,Soft);
            Text(Trace.best.empty()?Best:Clock(Trace.best.back().time),1229,76,19,White,1,true);
            Box(1033,99,196,1,Muted);
            Label(TEXT("实时 Δ"),1035,104,15,White);
            Text(Known?FString::Printf(TEXT("%+.3f"),Trace.delta):FString(TEXT("--.---")),1229,101,21,
                Known?(Trace.delta<=0.?Mint:Warm):Soft,1,true);
        }
        if(!Tutorial && !Run.servicing()){
            if(!Quiet && Pod){
                Skew(535,613,213,66,Base,7);
                Text(Gear,574,610,51,White,.5f,true);
                Text(FString::Printf(TEXT("%.0f"),FMath::Abs(V.speed)*3.6),678,611,36,White,1,true);
                Text(TEXT("KM/H"),730,629,13,Soft,1,true);
                Text(FString::Printf(TEXT("ERS %.0f%%"),V.ersCharge*100.),614,654,14,Mint,0,true);
                Text(TEXT("DRS"),732,654,14,V.drsOpen?Mint:Sim.drsAvailable?Warm:Soft,1,true);
                for(int32 J=0;J<15;++J)Box(543+J*13.5f,605,11,5,V.rpm>6100.+405.*J?(J<5?Mint:J<10?Red:White):Muted);
                Box(542,681,98,4,Muted);Box(644,681,98,4,Muted);
                Box(542,681,98*Sim.input.brake,4,Red);Box(644,681,98*Sim.input.throttle,4,Mint);
            }
            if(!Quiet && (Novice || RiskLevel>=75)){
                const float Top=(!Pod&&!Car->InCockpit())?494.f:563.f;
                Box(1026,Top,214,106,Base);
                Label(TEXT("轮胎磨损"),1038,Top+8,15,White);
                Text(Tyres[Run.compound],1227,Top+8,15,Compounds[Run.compound],1);
                for(int32 I=0;I<4;++I){
                    const auto& Wh=V.wheels[I];
                    const float X=1038+(I%2)*100,Y=Top+36+(I/2)*33;
                    const FLinearColor Tone=Risk(Wh)>=95?Red:Risk(Wh)>=85?Warm:White;
                    Label(Corners[I],X,Y,14,Soft);
                    Text(FString::Printf(TEXT("%d%%"),Wh.wearPercent()),X+86,Y-2,17,Tone,1,true);
                    Box(X,Y+21,86,2,Muted);Box(X,Y+21,86.f*Wh.wearPercent()*.01f,2,Tone);
                }
            }
        }
        if(!Car->InCockpit() && !Run.servicing() && (!Pod || Tutorial || Quiet)){
            Skew(977,624,70,66,Fade(InkBlue,.36f),8);
            Skew(976,621,70,66,FLinearColor(.92f,.90f,.86f),8);
            Text(Gear,1014,618,57,InkBlue,.5f,true);
            const FString Speed=FString::Printf(TEXT("%.0f"),FMath::Abs(V.speed)*3.6);
            Text(Speed,1184,616,65,Fade(InkBlue,.7f),1,true);
            Text(Speed,1182,613,65,White,1,true);
            Text(TEXT("KM/H"),1222,672,12,InkBlue,1,true);
            Text(TEXT("KM/H"),1221,670,12,White,1,true);
        }

        if(Grid){
            Box(392,99,496,74,Base);
            Sprint(400,109,184);
            Box(597,114,1,44,Muted);
            for(int32 I=0;I<5;++I)
                Skew(614+50*I,111,44,22,I<R.lights?Red:FLinearColor(.09f,.013f,.012f),4);
            Label(TEXT("保持油门    等待熄灯"),736,140,16,White,.5f);
        }else if(Qualifying && !PitUI && R.elapsed<3.){
            Box(405,28,470,58,Base);
            Sprint(415,32,178);
            Box(603,44,2,25,Ember);
            Label(Run.valid?TEXT("排位赛    /    单圈定发车位"):TEXT("排位赛    /    本圈无效"),738,45,17,Run.valid?White:Warm,.5f);
        }else if(R.safetyLeft>0.){
            Skew(40,89,244,32,Warm,5);
            Text(FString::Printf(TEXT("VSC     %.0f KM/H     %.1f s"),shsim::RaceControl::vscLimit*3.6,R.safetyLeft),161,95,17,InkBlue,.5f,true);
        }else if(!PitUI && (!Run.valid || Run.awaitingLine())){
            Skew(40,89,124,29,Base,5);
            Label(Run.outLap?TEXT("出站圈"):Run.awaitingLine()?TEXT("等待过线"):TEXT("本圈无效"),102,94,15,Warm,.5f);
        }
        if(!Grid && !PitUI && !Coaching && Sim.wetness>.31 && Run.compound<3){
            Skew(980,131,259,32,Base,6);
            Label(Sim.wetness>.68?TEXT("积水较深    M  选择全雨胎"):TEXT("赛道湿滑    M  选择半雨胎"),1110,137,15,Warm,.5f);
        }
    }

    if(!Finished && !Grid && RiskLevel>=85 && !Run.servicing() && !Tutorial){
        const auto Tone=RiskLevel>=95?Red:Warm;
        const TCHAR* Note=WorstWheel.failed()?TEXT("爆胎  ·  减速靠边"):WorstWheel.leaking()?TEXT("持续漏气  ·  减速进站"):
            RiskLevel>=95?TEXT("临界磨损  ·  本圈进站"):TEXT("高磨损  ·  建议进站");
        const float WarningY=PitUI || Run.requested || Sim.lane() || Sim.limiter?168.f:94.f;
        Box(434,WarningY,412,39,Base);
        Box(434,WarningY,5,39,Tone);
        Text(FString::Printf(TEXT("%s  %d%%    %s"),Corners[Worst],WorstWheel.wearPercent(),Note),640,WarningY+8,19,Tone,.5f);
    }
    if(!Finished && Car->MapMode && !DataOpen && !PitUI && !Tutorial) {
        const bool CloseView=Car->InCockpit();
        auto XY=TrackOutline(CloseView?52:45,CloseView?575:487,CloseView?105:156,CloseView?80:151,White,2.f);
        for(double S:{0.,1430.,2999.}){
            const auto Gate=Sim.track.at(S);const auto P=XY({-Gate.x,-Gate.y});
            Box(P.X-2.5f,P.Y-2.5f,5,5,Mint);
        }
        if(Field)for(const auto& Bot:R.bots){
            const auto P=XY({-Bot.car.x,-Bot.car.y});
            Box(P.X-3,P.Y-3,6,6,Warm);
        }
        const auto P=XY({-V.x,-V.y});
        Box(P.X-6,P.Y-6,12,12,InkBlue);Box(P.X-4,P.Y-4,8,8,Mint);
        int32 Turn=0;while(Turn<16&&shsim::Circuit::TurnS[Turn]<Sim.road.s)++Turn;
        const double To=shsim::Circuit::TurnS[Turn%16]+(Turn==16?shsim::Circuit::Length:0.)-Sim.road.s;
        Skew(56,649,137,29,Base,4);
        Text(FString::Printf(TEXT("T%02d     %.0f m"),Turn%16+1,To),125,653,17,White,.5f,true);
    }
    if(!Grid && !Finished && V.gear<0){
        Box(494,525,292,36,Base);
        Label(TEXT("倒挡    /    停稳按 X 回前进挡"),640,532,17,Warm,.5f);
    }else if(!DataOpen && !Grid && !Finished && !Quiet && !PitUI && Car->SuggestedGear>0 && !Tutorial) {
        Skew(585,558,110,32,Base,5);
        Label(TEXT("弯心参考"),596,565,15,Soft);
        Text(FString::FromInt(Car->SuggestedGear),681,560,23,Warm,1,true);
    }
    if(DataOpen){
        // A wheel's roadGrip is the surface multiplier, separate from tyre temperature and wear.
        Box(40,128,307,352,Base);
        Label(TEXT("四轮遥测"),55,140,17,White);
        Text(Tyres[Run.compound],147,143,14,Compounds[Run.compound]);
        Keycap(TEXT("H"),262,137,26,1);
        Text(TEXT("收起"),332,142,14,Soft,1);
        const TCHAR* Titles[]={TEXT("车轮"),TEXT("胎温"),TEXT("盘温"),TEXT("PSI"),TEXT("磨损"),TEXT("滑移"),TEXT("路面")};
        const float ColX[]={78,116,155,193,236,290,333};
        for(int32 I=0;I<7;++I) Text(Titles[I],ColX[I],176,12,Soft,1);
        Box(54,197,279,1,Muted);
        const auto& CompoundData=shsim::TyreSpec::get(Run.compound);
        const TCHAR* Names[]={TEXT("FL"),TEXT("FR"),TEXT("RL"),TEXT("RR")};
        for(int32 I=0;I<4;++I){
            const auto& Wheel=V.wheels[I];
            const float Y=204+24*I;
            const bool Locked=Wheel.brakeLock>.52;
            const FLinearColor Heat=Wheel.tyreTemp>CompoundData.upperTemp?Red:
                Wheel.tyreTemp<CompoundData.lowerTemp?FLinearColor(.36f,.72f,1.f):Mint;
            if(Locked) Box(46,Y,3,16,Red);
            Text(Names[I],ColX[0],Y,14,Locked?Red:White,1,true);
            Text(FString::Printf(TEXT("%.0f°"),Wheel.tyreTemp),ColX[1],Y,14,Heat,1,true);
            Text(FString::Printf(TEXT("%.0f°"),Wheel.brakeTemp),ColX[2],Y,14,Wheel.brakeTemp>900.?Warm:White,1,true);
            Text(FString::Printf(TEXT("%.1f"),Wheel.pressure),ColX[3],Y,14,White,1,true);
            Text(FString::Printf(TEXT("%.0f%%"),double(Wheel.wearPercent())),ColX[4],Y,14,White,1,true);
            Text(FString::Printf(TEXT("%+.0f%%"),Wheel.slipRatio*100.),ColX[5],Y,13,Locked?Red:White,1,true);
            Text(FString::Printf(TEXT("%.2f"),Wheel.roadGrip),ColX[6],Y,14,Wheel.roadGrip<.85?Warm:White,1,true);
            Box(54,Y+18,279,1,Muted);
            Box(54,Y+18,279*FMath::Clamp(Wheel.utilization,0.,1.),1,Wheel.utilization>.95?Warm:Mint);
        }

        const TCHAR* Profiles[]={TEXT("柔和"),TEXT("渐进"),TEXT("快速")};
        const auto InputSource=Sim.input.steeringSource;
        const FString Device=InputSource==shsim::SteeringSource::Keys?
            FString::Printf(TEXT("键盘 %s   %.0f ms"),Profiles[Sim.keyResponse],Sim.keyHoldSeconds()*1000.):
            InputSource==shsim::SteeringSource::Stick?TEXT("手柄"):InputSource==shsim::SteeringSource::Rim?TEXT("方向盘"):TEXT("转向");
        Text(FString::Printf(TEXT("前轮转角  %+.2f°"),FMath::RadiansToDegrees(V.steering)),54,307,14,White);
        Text(Device,333,307,14,Soft,1);
        const float Axis=FMath::Clamp(float(Sim.input.steer),-1.f,1.f);
        Box(54,333,279,4,Muted);
        if(FMath::Abs(Axis)>.0001f) Box(193.5f+FMath::Min(0.f,Axis)*139.5f,333,FMath::Abs(Axis)*139.5f,4,Mint);
        Box(192.5f,329,2,12,Soft);
        auto Pedal=[&](float X,const TCHAR* Name,double Amount,FLinearColor Color){
            Text(Name,X,350,13,Soft);
            Box(X+35,356,96,5,Muted);
            Box(X+35,356,96*FMath::Clamp(Amount,0.,1.),5,Color);
        };
        Pedal(54,TEXT("油门"),Sim.input.throttle,Mint);
        Pedal(202,TEXT("制动"),Sim.input.brake,Red);
        Box(89+94*FMath::Clamp(Sim.throttleDemand,0.,1.),353,2,11,White);
        Box(237+94*FMath::Clamp(Sim.brakeDemand,0.,1.),353,2,11,White);
        Text(FString::Printf(TEXT("%.0f RPM"),V.rpm),54,377,14,V.rpm>11200.?Red:White,0,true);
        Text(FString::Printf(TEXT("ERS   %.0f%%"),V.ersCharge*100.),190,377,14,Sim.input.boost?Mint:White,.5f,true);
        Text(V.drsOpen?TEXT("DRS  开启"):Sim.drsAvailable?TEXT("DRS  就绪"):TEXT("DRS  关闭"),332,377,13,V.drsOpen?Mint:Soft,1);
        Box(54,402,279,1,Muted);
        Text(FString::Printf(TEXT("底板  %.0f mm     触底  %.0f%%"),V.floorHeight*1000.,V.floorContact*100.),54,414,13,Soft);
        Text(FString::Printf(TEXT("湿度  %.0f%%"),Sim.wetness*100.),332,414,13,Soft,1);
        Text(Sim.manualShift?TEXT("手动挡   白线为请求量"):TEXT("自动挡   白线为请求量"),54,442,13,Soft);
        Text(FString::Printf(TEXT("轮速差  %+.1f rad/s"),V.wheels[3].angularSpeed-V.wheels[2].angularSpeed),332,442,13,Soft,1);

        Box(40,488,307,181,Base);
        {
            auto XY=TrackOutline(54,509,120,120,Soft,2);
            for(double Station:{0.,1430.,2999.}){
                const auto Gate=Sim.track.at(Station);
                const auto P=XY({-Gate.x,-Gate.y});
                Box(P.X-2,P.Y-2,5,5,Mint);
            }
            if(Field)for(const auto& Bot:R.bots){
                const auto Opp=Sim.track.at(Bot.s);
                const auto P=XY({-Opp.x,-Opp.y});
                Box(P.X-3,P.Y-3,6,6,Warm);
            }
            const auto Point=XY({-V.x,-V.y});
            Box(Point.X-4,Point.Y-4,9,9,Red);
            int32 I=0;while(I<16 && shsim::Circuit::TurnS[I]<Sim.road.s) ++I;
            const double Distance=shsim::Circuit::TurnS[I%16]+(I==16?shsim::Circuit::Length:0.)-Sim.road.s;
            Text(FString::Printf(TEXT("T%02d     %.0f m"),I%16+1,Distance),114,639,14,White,.5f,true);
        }
        Text(TEXT("本圈"),201,504,13,Soft);
        Text(LapTime,332,503,16,Run.valid?White:Warm,1,true);
        Text(TEXT("最佳"),201,529,13,Soft);
        Text(Best,332,528,16,White,1,true);
        for(int32 I=0;I<3;++I){
            const float Y=557+22*I;
            const FLinearColor Tone=I<Run.completedSectors?(Run.valid?Mint:Warm):Soft;
            Text(FString::Printf(TEXT("S%d"),I+1),201,Y,14,Tone,0,true);
            const FString Split=Run.sector[I]>0.?FString::Printf(TEXT("%.3f"),Run.sector[I]):FString(TEXT("--.---"));
            Text(Split,332,Y,14,Tone,1,true);
        }
        Box(201,626,131,1,Muted);
        Text(Field?TEXT("总计"):TEXT("圈数"),201,639,13,Soft);
        Text(Field?Clock(R.elapsed):FString::FromInt(Run.lap),332,637,16,White,1,true);
    }
}
