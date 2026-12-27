// Immersive layout, in 1280 x 720 logical pixels. Keep the racing line clear.
{
    const auto& R=SessionRace;
    const auto& V=Sim.car;
    const bool Field=R.showField(), Grid=R.phase==shsim::RacePhase::Grid;
    const bool Qualifying=R.phase==shsim::RacePhase::Qualifying;
    const bool Finished=R.phase==shsim::RacePhase::Finished;
    const bool PitUI=Car->WheelMenu>0.f || Run.requested || Run.servicing() || Sim.lane() || Sim.limiter;
    const bool DataOpen=Car->HasTelemetry() && !PitUI && !Finished;
    const FLinearColor Team=TeamColours[Sim.paint];
    const FString Best=Run.bestLap>0.?Clock(Run.bestLap):FString(TEXT("--:--.---"));
    const FString LapTime=Clock(Grid || Run.awaitingLine()?0.:Run.lapTime);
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
        Box(408,461,464,1,Muted);
        Keycap(TEXT("5"),409,488,28,1);
        Text(TEXT("再赛一场"),449,490,17,White);
        Keycap(TEXT("G"),758,488,28,1);
        Text(TEXT("返回车库"),872,490,17,White,1);
    }else{
        Box(40,34,101,52,Base);
        Skew(134,34,114,52,Base,9);
        if(Field){
            Text(FString::Printf(TEXT("P%d"),R.position),54,39,35,White,0,true);
            Text(FString::Printf(TEXT("/ %d"),shsim::RaceControl::fieldSize),104,58,15,Soft,0,true);
            Label(TEXT("圈数"),152,59,14,Soft);
            Text(FString::FromInt(R.lap),191,44,29,White,0,true);
            Text(FString::Printf(TEXT("/ %d"),shsim::RaceControl::laps),212,58,15,Soft,0,true);
        }else{
            const TCHAR* Mode=Qualifying?TEXT("排位赛"):Tutorial?TEXT("序章"):Car->Practice==1?TEXT("直道练习"):
                Car->Practice==2?TEXT("进站演练"):TEXT("单圈计时");
            Label(Mode,88,49,18,White,.5f);
            Text(LapTime,235,49,18,Run.valid?White:Warm,1,true);
        }
        Skew(252,44,35,31,Fade(Base,.75f),5);
        Skew(265,55,4,9,White,1.5f);
        Skew(271,55,4,9,White,1.5f);

        if(!Run.servicing() && !Sim.lane()){
            const bool Known=Run.hasLapDelta;
            const double Gap=Run.lapDelta;
            const FString Reading=Known?FString::Printf(TEXT("%+.3f"),Gap):FString(TEXT("--.---"));
            const FLinearColor Pen=Known?InkBlue:Soft;
            Skew(1111,34,130,43,Known?(Gap<=0.?Mint:Warm):Base,8);
            Segment(1129,60,1134,49,Pen,2);
            Segment(1134,49,1139,60,Pen,2);
            Segment(1128,60,1140,60,Pen,2);
            Text(Reading,1226,41,FMath::Min(23.f,143.f/Reading.Len()),Pen,1,true);
        }

        if(!Car->InCockpit() && !Run.servicing()){
            Skew(987,624,74,66,Fade(InkBlue,.36f),8);
            Skew(986,621,74,66,FLinearColor(.92f,.90f,.86f),8);
            Text(FString::FromInt(V.gear),1022,620,57,InkBlue,.5f,true);
            const FString Speed=FString::Printf(TEXT("%.0f"),V.speed*3.6);
            Text(Speed,1184,614,67,Fade(InkBlue,.7f),1,true);
            Text(Speed,1182,611,67,White,1,true);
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
        if(!Grid && !PitUI && Sim.wetness>.31 && Run.compound<3){
            Skew(980,88,259,32,Base,6);
            Label(Sim.wetness>.68?TEXT("积水较深    M  选择全雨胎"):TEXT("赛道湿滑    M  选择半雨胎"),1110,94,15,Warm,.5f);
        }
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
            Text(FString::Printf(TEXT("%.0f%%"),Wheel.wear*100.),ColX[4],Y,14,White,1,true);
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
        Text(FString::Printf(TEXT("%.0f RPM"),V.rpm),54,377,14,V.rpm>11200.?Red:White,0,true);
        Text(FString::Printf(TEXT("ERS   %.0f%%"),V.ersCharge*100.),190,377,14,Sim.input.boost?Mint:White,.5f,true);
        Text(V.drsOpen?TEXT("DRS  开启"):Sim.drsAvailable?TEXT("DRS  就绪"):TEXT("DRS  关闭"),332,377,13,V.drsOpen?Mint:Soft,1);
        Box(54,402,279,1,Muted);
        Text(FString::Printf(TEXT("底板  %.0f mm     触底  %.0f%%"),V.floorHeight*1000.,V.floorContact*100.),54,414,13,Soft);
        Text(FString::Printf(TEXT("湿度  %.0f%%"),Sim.wetness*100.),332,414,13,Soft,1);
        Text(FString::Printf(TEXT("限滑  %+.0f Nm"),V.diffTorque),54,442,13,Soft);
        Text(FString::Printf(TEXT("轮速差  %+.1f rad/s"),V.wheels[3].angularSpeed-V.wheels[2].angularSpeed),332,442,13,Soft,1);

        Box(40,488,307,181,Base);
        {
            struct FTrackPlan{
                TArray<FVector2D> Points;
                FVector2D Origin;
                double Span;
                explicit FTrackPlan(const shsim::Circuit& Track){
                    double X0=1.e7,Y0=1.e7,X1=-1.e7,Y1=-1.e7;
                    for(int32 I=0;I<=200;++I){
                        const auto P=Track.at(shsim::Circuit::Length*I/200.);
                        X0=FMath::Min(X0,-P.x);Y0=FMath::Min(Y0,-P.y);
                        X1=FMath::Max(X1,-P.x);Y1=FMath::Max(Y1,-P.y);
                        Points.Emplace(-P.x,-P.y);
                    }
                    Origin=FVector2D(X0,Y0);
                    Span=FMath::Max(X1-X0,Y1-Y0);
                }
            };
            static const FTrackPlan Plan(Sim.track);
            auto XY=[&](FVector2D P){return FVector2D(54,509)+(P-Plan.Origin)*(120./Plan.Span);};
            for(int32 I=1;I<Plan.Points.Num();++I){
                const auto A=XY(Plan.Points[I-1]),B=XY(Plan.Points[I]);
                Segment(A.X,A.Y,B.X,B.Y,Soft,2);
            }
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
