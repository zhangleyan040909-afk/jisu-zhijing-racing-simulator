    // Fixed photo stops and a separate readback-free, 40 second drive.
    static const bool bNature=FParse::Param(FCommandLine::Get(),TEXT("ShanghaiGarden"));
    static const bool bGardenTime=FParse::Param(FCommandLine::Get(),TEXT("ShanghaiGardenTiming"));
    if(bNature){
        static constexpr const TCHAR* Names[]={TEXT("Blade"),TEXT("Rake"),TEXT("Bend"),TEXT("Inside"),
            TEXT("Outer"),TEXT("Exit"),TEXT("Verge"),TEXT("Canopy"),TEXT("Reeds"),TEXT("T11"),TEXT("Trees"),
            TEXT("River"),TEXT("Damp"),TEXT("Low"),TEXT("Cloud"),TEXT("Contact"),TEXT("Track")};
        const int32 Index=(CaptureFrame-1)/38,Frame=(CaptureFrame-1)%38;
        if(Index>=int32(UE_ARRAY_COUNT(Names))){FPlatformMisc::RequestExit(false);return;}
        if(Frame==0){
            bFixedView=true;bCockpit=false;SelectSetup(0);StartDrive(0);SetInspection(INDEX_NONE);
            Drive.place(Index==15?665.75:Index==16?462.:172.,Index==15?9.66:0.,0.);
            Drive.running=true;Drive.wetness=WetTarget=Index==12?.78:Index==14?.46:0.;
            Raceway->SetDaylight(Index==13?2:0);
            Raceway->SetWeather(Drive.wetness);bPhoto=true;ApplyPose();
            const int32 Site=Index<12?Index:Index==12?4:Index==13?2:Index==14?3:Index==15?1:2;
            PhotoSite=30+Site;
            SetPhotoView(0.,120.,1.);
        }
        if(Frame==34)Shot(Names[Index]);
        return;
    }
    if(bGardenTime){
        const int32 Length=shsim::garden::frames+shsim::garden::warmup+1;
        const int32 Pass=(CaptureFrame-1)/Length;
        if(Pass>=3){FPlatformMisc::RequestExit(false);return;}
        const int32 Position=(CaptureFrame-1)%Length-shsim::garden::warmup;
        if(Position==-shsim::garden::warmup){
            bFixedView=true;bCockpit=Pass==1;bTelemetry=false;
            SelectSetup(0);StartDrive(0);SetInspection(INDEX_NONE);
            Drive.place(shsim::garden::start,0.,shsim::garden::speed);
            Drive.running=true;Drive.wetness=WetTarget=Pass==2?.68:0.;
            Raceway->SetDaylight(0);Raceway->SetWeather(Drive.wetness);
            AdjustCamera();ApplyPose();FrameTimes.Reset();
        }else RunSession(1./shsim::garden::hz,shsim::garden::command(Drive),false,false);
        const double Now=FPlatformTime::Seconds();
        if(Position>=0 && Position<shsim::garden::frames)FrameTimes.Add(float(1000.*(Now-PerfStart)));
        PerfStart=Now;
        if(Position==shsim::garden::frames){
            FrameTimes.Sort();
            const int32 Samples=FrameTimes.Num();
            const FString Dir=FPaths::ProjectSavedDir()/TEXT("ShanghaiCapture");
            IFileManager::Get().MakeDirectory(*Dir,true);
            const FString Record=FString::Printf(TEXT("%d,%d,%.5f,%.3f,%.3f,%.3f,%.3f,%.2f\n"),
                Pass,Samples,Drive.road.s,FrameTimes[Samples/2],FrameTimes[Samples*95/100],
                FrameTimes[Samples*99/100],FrameTimes.Last(),FPlatformMemory::GetStats().UsedPhysical/1048576.);
            FFileHelper::SaveStringToFile(Record,*(Dir/TEXT("Garden.csv")),
                FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
        }
        return;
    }
