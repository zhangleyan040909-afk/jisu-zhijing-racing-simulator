    // Opt-in only. Film a continuous drive, re-run without I/O for timing,
    // or use the same photo stops available via F3 and K.
    static const bool bStudy=FParse::Param(FCommandLine::Get(),TEXT("ShanghaiStudy"));
    static const bool bClips=FParse::Param(FCommandLine::Get(),TEXT("ShanghaiPass"));
    static const bool bMeasurePass=FParse::Param(FCommandLine::Get(),TEXT("ShanghaiPassPerf"));
    if(bStudy)
    {
        static const TCHAR* Names[]={TEXT("Pair"),TEXT("Garage"),TEXT("Work"),TEXT("Canopy"),
            TEXT("Bridge"),TEXT("Portrait"),TEXT("Avenue"),TEXT("Bank"),TEXT("Surface"),
            TEXT("Blue"),TEXT("Sunlight"),TEXT("Mist"),TEXT("Nose"),TEXT("Belt"),TEXT("Roof")};
        const int32 Index=(CaptureFrame-1)/38,Frame=(CaptureFrame-1)%38;
        if(Index>=int32(UE_ARRAY_COUNT(Names))){FPlatformMisc::RequestExit(false);return;}
        if(Frame==0)
        {
            bFixedView=true;bCockpit=false;SelectSetup(0);StartDrive(0);
            SetInspection(INDEX_NONE);
            Drive.place(Index==13?4520.:Index>=9?-15.:108.,-1.,0.);
            Drive.running=true;
            Drive.wetness=WetTarget=Index==11?.7:0.;
            Raceway->SetDaylight(Index==10?2:0);
            Raceway->SetWeather(Drive.wetness);
            bPhoto=true;ApplyPose();
            static constexpr int32 Sites[]={25,26,27,28,29,19,15,23,20,-1,0,0,0,-8,21};
            PhotoSite=Sites[Index];
            if(Index==12)SetPhotoView(-38.,99.,1.08);
            else if(Index==9)SetPhotoView(14.,85.,1.38);
            else if(Index==10 || Index==11)SetPhotoView(163.,195.,.71);
            else SetPhotoView(0.,120.,1.);
        }
        if(Frame==34)Shot(Names[Index]);
        return;
    }
    if(bClips || bMeasurePass)
    {
        using namespace shsim::controlLine;
        constexpr int32 Duration=lead+frames+1;
        const int32 Pass=(CaptureFrame-1)/Duration;
        const int32 Position=(CaptureFrame-1)%Duration-lead;
        if(Pass>=9){FPlatformMisc::RequestExit(false);return;}
        const int32 WeatherIndex=Pass/3,View=Pass%3;
        const double Now=FPlatformTime::Seconds();
        if(Position==-lead)
        {
            bFixedView=true;bCockpit=View==0;bTelemetry=false;
            SelectSetup(0);StartDrive(0);SetInspection(INDEX_NONE);
            Drive.place(-140.,0.,50.);
            Drive.wetness=WetTarget=WeatherIndex==2?.7:0.;
            Drive.running=true;
            Raceway->SetDaylight(WeatherIndex==1?2:0);
            Raceway->SetWeather(Drive.wetness);
            AdjustCamera();ApplyPose();
            FrameTimes.Reset();
        }
        else RunSession(1./rate,command(Drive),false,false);
        if(View==2)
        {
            const FVector Eye(-4.,-11.9,2.06);
            const FVector Target(Drive.car.x,Drive.car.y,.52);
            Camera->SetWorldLocationAndRotation(Eye*100.,(Target-Eye).Rotation());
            Camera->SetFieldOfView(float(51.-24.*FMath::SmoothStep(9.,86.,FMath::Abs(Drive.car.x+4.))));
        }
        if(Position>=0 && Position<frames)
        {
            if(bClips)Shot(*FString::Printf(TEXT("Pass%d-%03d"),Pass,Position));
            if(bMeasurePass)FrameTimes.Add(float(1000.*(Now-PerfStart)));
        }
        PerfStart=Now;
        if(Position==0 || Position==frames/2 || Position==frames)
        {
            const FString Dir=FPaths::ProjectSavedDir()/TEXT("ShanghaiCapture");
            IFileManager::Get().MakeDirectory(*Dir,true);
            const bool bFinal=Position==frames && FrameTimes.Num()>0;
            if(bFinal)FrameTimes.Sort();
            const FString Row=FString::Printf(TEXT("%d,%d,%.5f,%.5f,%.5f,%.4f,%.3f,%.3f\n"),
                Pass,Position,station(Drive),Drive.car.speed*3.6,Drive.road.offset,Drive.wetness,
                bFinal?FrameTimes[frames/2]:0.f,bFinal?FrameTimes[frames*95/100]:0.f);
            FFileHelper::SaveStringToFile(Row,*(Dir/TEXT("Pass.csv")),
                FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
        }
        return;
    }
