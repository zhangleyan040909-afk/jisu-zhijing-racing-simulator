// Opt-in frozen positions, distinct from the continuous endurance run.
// All shots go through the actual camera, world mesh, tyre mesh and HUD.
void AShanghaiCar::ExperienceReview()
{
    struct FStop{const TCHAR* Title;int Team,Mount,Mode;double Station,Offset,Speed,Steer;};
    static constexpr FStop Stops[]={
        {TEXT("TcamRedBull"),0,2,1,687,1,37,.07},
        {TEXT("TcamSilver"),1,2,2,721,1,29,.14},
        {TEXT("TcamFerrari"),2,2,2,5320,0,64,0},
        {TEXT("Cockpit"),0,1,1,4720,0,23,.38},
        {TEXT("Helmet"),2,3,1,722,1,31,.10},
        {TEXT("Nose"),1,4,2,4280,1,74,0},
        {TEXT("Chase"),0,0,2,2610,-3,51,.07},
        {TEXT("Far"),2,5,2,3430,1,56,.04},
        {TEXT("Off"),0,2,0,4590,-1,85,0},
        {TEXT("Brake"),0,2,3,4590,-1,85,0},
        {TEXT("Apex"),0,2,4,4705,-1,29,.08},
        {TEXT("PitRoute"),0,2,2,5030,2,28,0},
        {TEXT("Worn"),2,2,2,708,1,26,.11},
        {TEXT("Failed"),2,2,2,708,1,26,.11},
        {TEXT("AfterRecovery"),2,0,2,708,1,26,.11},
        {TEXT("NewSet"),2,2,2,708,1,26,.11},
        {TEXT("Minimal"),0,2,0,5300,1.,60,0},
        {TEXT("TcamGrid"),0,2,1,5300,1.,0,0}
    };
    constexpr int32 Frames=24;
    int32 Index=(CaptureFrame-1)/Frames;
    int32 Frame=(CaptureFrame-1)%Frames;
    const auto Dir=FPaths::ProjectSavedDir()/TEXT("ShanghaiCapture");
    if(Index>=UE_ARRAY_COUNT(Stops)){
        IFileManager::Get().MakeDirectory(*Dir,true);
        FFileHelper::SaveStringToFile(TEXT("PASS 6 mounts, 5 line modes, 3 cars, FL wear, loss, recovery, refit"),
            *(Dir/TEXT("Experience.txt")));
        FPlatformMisc::RequestExit(false);return;
    }
    const auto& Shot=Stops[Index];
    if(!Frame){
        if(Index!=14 && Index!=15){
            SelectSetup(Shot.Team);
            StartDrive(Index==17?4:1);
            if(Index!=17){
                Drive.place(Shot.Station,Shot.Offset,Shot.Speed);
                Drive.car.steering=Shot.Steer;
                for(auto& T:Drive.car.wheels){T.tyreTemp=100.;T.brakeTemp=490.;}
                if(Index==11)Drive.run.requestPit();
                if(Index==12||Index==13)Drive.car.wheels[0].wear=Index==12?.96:1.;
                for(int32 Step=0;Step<(Index==13?180:1);++Step)Drive.tick({});
            }
        }
        if(Index==14)Drive.recover();
        if(Index==15)Drive.car.fitTyres(1);
        const auto& Tire=Drive.car.wheels[0];
        if((Index==12 && Tire.wearPercent()!=96) || ((Index==13 || Index==14) &&
            (!Tire.failed() || Tire.pressure>1.)) || (Index==15 && (Tire.failed()||Tire.wear!=0.))){
            IFileManager::Get().MakeDirectory(*Dir,true);
            FFileHelper::SaveStringToFile(FString::Printf(TEXT("FAIL case %d, psi %.3f wear %.3f"),Index,Tire.pressure,Tire.wear),
                *(Dir/TEXT("Experience.txt"))); FPlatformMisc::RequestExit(false);return;
        }
        GuideMode=Shot.Mode;HudStyle=Index==16?2:1;MapMode=Index==16?0:1;
        SetDriveCamera(Shot.Mount);
        ApplyPose();
        if(!CheckLinkage()){
            IFileManager::Get().MakeDirectory(*Dir,true);
            FFileHelper::SaveStringToFile(FString::Printf(TEXT("FAIL case %d, suspension endpoint"),Index),
                *(Dir/TEXT("Experience.txt"))); FPlatformMisc::RequestExit(false);return;
        }
    }
    if(Frame==Frames-2){
        IFileManager::Get().MakeDirectory(*Dir,true);
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(Dir/(FString(Shot.Title)+TEXT(".png"))),false,false);
    }
}
