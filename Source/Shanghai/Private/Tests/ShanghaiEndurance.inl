// Opt-in delivery check. The pilot changes only throttle, steering and brake.
// Four ordinary 60 Hz controller updates per displayed frame, 240 Hz physics.
// Camera, UI, scene, ambient effects and opponents render once, never on a null RHI.
namespace ShanghaiEndurance
{
using namespace shsim;
DriverInput pilot(const Drive& d) {
    const auto& c=d.car;
    const auto aim=d.track.at(d.road.s+4.+c.speed*.52);
    const double dx=aim.x-c.x, dy=aim.y-c.y;
    const double turn=2.*(dy*std::cos(c.yaw)-dx*std::sin(c.yaw))/(std::max)(dx*dx+dy*dy,1.);
    const double steer=std::atan((c.setup.frontArm+c.setup.rearArm)*turn)/
        (.010+.479/(1.+c.speed*c.speed/360.));
    double desired=57.;
    for (int ahead=0;ahead<=240;ahead+=8) {
        const double s=d.road.s+ahead+c.speed*.24;
        const double angle=d.track.at(s+5.).yaw-d.track.at(s-5.).yaw;
        const double curve=std::abs(std::atan2(std::sin(angle),std::cos(angle)))/10.;
        desired=(std::min)(desired,std::sqrt(8./(std::max)(curve,.001)+ahead*12.));
    }
    const double error=desired-c.speed;
    return {std::clamp(.07+.2*error,0.,1.),std::clamp(-.11*error,0.,.65),std::clamp(steer,-1.,1.)};
}
}
void AShanghaiCar::CaptureEndurance()
{
    using shsim::RacePhase;
    if(CaptureFrame==1)
    {
        SelectSetup(2);
        bCockpit=false;
        StartDrive(4);
        FrameTimes.Reserve(14700);
    }
    const double Now=FPlatformTime::Seconds();
    if(CaptureFrame>75) FrameTimes.Add(static_cast<float>((Now-PerfStart)*1000.));
    PerfStart=Now;
    if(Race.lap==2 && !bCockpit){bCockpit=true;AdjustCamera();}
    else if(Race.lap>=3 && bCockpit){bCockpit=false;AdjustCamera();}
    for(int32 T=0;T<4;++T)
    {
        const auto Demand=ShanghaiEndurance::pilot(Drive);
        if(T<3) Race.advance(Drive,1./60.,Demand);
        else RunSession(1./60.,Demand,false,false);
    }
    MaxRain=FMath::Max(MaxRain,Drive.wetness);
    if(CaptureFrame%50==0)
        PeakProcess=FMath::Max(PeakProcess,static_cast<uint64>(FPlatformMemory::GetStats().UsedPhysical));
    if(Race.phase==RacePhase::Finished || CaptureFrame>13950)
    {
        FrameTimes.Sort();
        const bool Ok=Race.phase==RacePhase::Finished && Race.lap==3 && Drive.run.lap==4 &&
            Race.elapsed>350. && Race.elapsed<850. && Rivals.Num()==5 && MaxRain>.46 && Drive.wetness<.01;
        const auto Percent=[this](double P){return FrameTimes.IsEmpty()?0.f:FrameTimes[int32(P*(FrameTimes.Num()-1))];};
        int32 Slow=0;
        for(float Time:FrameTimes)if(Time>33.33f)++Slow;
        const FString Line=FString::Printf(TEXT("%s cars=%d laps=%d place=%d contacts=%d race_s=%.3f max_wet=%.2f final_wet=%.2f samples=%d p50_ms=%.2f p95_ms=%.2f p99_ms=%.2f max_ms=%.2f over33=%d peak_process_MiB=%llu"),
            Ok?TEXT("PASS"):TEXT("FAIL"),Rivals.Num()+1,Race.lap,Race.position,Race.contacts,Race.elapsed,
            MaxRain,Drive.wetness,FrameTimes.Num(),Percent(.5),Percent(.95),Percent(.99),Percent(1.),Slow,
            static_cast<unsigned long long>(PeakProcess>>20));
        const FString Folder=FPaths::ProjectSavedDir()/TEXT("ShanghaiCapture");
        IFileManager::Get().MakeDirectory(*Folder,true);
        FString Opponents=TEXT("car,distance_m,finish_s,offset_m,speed_ms,wear,mean_temp_c,load_N\n");
        for(const auto& B:Race.bots)
        {
            double Wear=0.,Temp=0.,Load=0.;
            for(const auto& W:B.car.wheels){Wear+=.25*W.wear;Temp+=.25*W.tyreTemp;Load+=W.load;}
            Opponents+=FString::Printf(TEXT("%d,%.3f,%.3f,%.3f,%.3f,%.6f,%.2f,%.2f\n"),
                B.color,B.distance,B.finishTime,B.offset,B.speed,Wear,Temp,Load);
        }
        FFileHelper::SaveStringToFile(Opponents,*(Folder/TEXT("Opponents.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FFileHelper::SaveStringToFile(Line,*(Folder/TEXT("Endurance.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FPlatformMisc::RequestExit(false);
    }
}
