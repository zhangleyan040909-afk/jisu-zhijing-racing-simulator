    // Fixed photo stops and a separate readback-free, 40 second drive.
    static const bool bNature=FParse::Param(FCommandLine::Get(),TEXT("ShanghaiGarden"));
    static const bool bGardenTime=FParse::Param(FCommandLine::Get(),TEXT("ShanghaiGardenTiming"));
    // Render-only test fixture. Hold one camera still and move the tyre
    // probes alone to inspect the same blades, unobstructed by the chassis.
    static const bool bProbe=FParse::Param(FCommandLine::Get(),TEXT("ShanghaiVergeProbe"));
    if(bProbe){
        if(CaptureFrame==1){
            bFixedView=true;bCockpit=false;SelectSetup(0);StartDrive(0);SetInspection(INDEX_NONE);
            Drive.place(172.,0.,0.);Drive.running=true;Drive.wetness=WetTarget=0.;
            Raceway->SetDaylight(0);Raceway->SetWeather(0.);ApplyPose();
            bPhoto=true;PhotoSite=30;SetPhotoView(0.,120.,1.);
        }
        // Feed a 9 m/s sweep through the right-hand strip. Stop the vehicle
        // six metres beyond the observed root line so the final tail fades.
        const auto P=Drive.track.at(FMath::Clamp(665.55+(CaptureFrame-72)*.30,659.55,671.55));
        const double D=9.75;
        Raceway->StirVerge(P.x-FMath::Sin(P.yaw)*D,P.y+FMath::Cos(P.yaw)*D,P.yaw,
                           CaptureFrame>52 && CaptureFrame<92?9.:0.,CaptureFrame/30.);
        if(CaptureFrame==35)Shot(TEXT("Calm"));
        if(CaptureFrame==51)Shot(TEXT("Wind"));
        if(CaptureFrame==72)Shot(TEXT("Pressure"));
        if(CaptureFrame==82)Shot(TEXT("Trail"));
        if(CaptureFrame==171)Shot(TEXT("Return"));
        if(CaptureFrame>=180)FPlatformMisc::RequestExit(false);
        return;
    }
    static const bool bWalls=FParse::Param(FCommandLine::Get(),TEXT("ShanghaiBankCheck"));
    if(bWalls){
        if(CaptureFrame==1){
            bFixedView=true;bCockpit=false;SelectSetup(0);StartDrive(0);SetInspection(INDEX_NONE);
            Drive.place(172.,0.,0.);Drive.running=true;Drive.wetness=WetTarget=0.;
            Raceway->SetDaylight(0);Raceway->SetWeather(0.);ApplyPose();bPhoto=true;
        }
        const bool bExit=CaptureFrame>44;
        const double S=bExit?1038.:867.;
        const auto Spot=[&](double U,double D,double Height){
            const auto P=Drive.track.at(U);
            return FVector(P.x-FMath::Sin(P.yaw)*D,P.y+FMath::Cos(P.yaw)*D,shsim::surfaceAt(U,D).z+Height);
        };
        const FVector Eye=Spot(S,bExit?-16.:-17.,bExit?.77:.18);
        const FVector Target=Spot(S+2.,-19.,bExit?.72:.065);
        Camera->SetWorldLocationAndRotation(Eye*100.,(Target-Eye).Rotation());
        Camera->SetFieldOfView(80.f);
        if(CaptureFrame==37)Shot(TEXT("Lip"));
        if(CaptureFrame==81)Shot(TEXT("Bank"));
        if(CaptureFrame==88)FPlatformMisc::RequestExit(false);
        return;
    }
    static const bool bAtlas=FParse::Param(FCommandLine::Get(),TEXT("ShanghaiAtlas"));
    if(bAtlas){
        struct FView {const TCHAR* Name;FVector Eye,Target;float Fov;};
        static const FView V[]={
            {TEXT("Lawn"),{461.,64.,1.78},{505.,69.,.84},57.f},
            {TEXT("Island"),{61.,117.,2.1},{101.,203.,1.8},59.f},
            {TEXT("Runoff"),{372.,-39.,1.43},{413.,-15.,1.64},62.f},
            {TEXT("FarBank"),{210.,-225.,2.86},{140.,-152.,1.84},60.f},
            {TEXT("Park"),{74.,452.,2.45},{144.,497.,1.55},63.f},
            {TEXT("Stand"),{-63.,-4.5,6.},{-32.,-23.,9.},54.f},
            {TEXT("Boxes"),{-51.,6.4,5.3},{-8.,34.,7.7},55.f},
            {TEXT("Suite"),{-42.,14.8,9.9},{-37.,19.6,9.46},52.f},
            {TEXT("Friends"),{-31.52,-14.53,3.04},{-29.,-15.98,3.04},45.f},
            {TEXT("PitWalk"),{-36.55,17.05,1.57},{-35.75,25.3,1.67},72.f},
            {TEXT("GridSun"),{-58.,1.1,1.53},{24.,2.,2.62},76.f},
            {TEXT("Apron"),{-41.,13.,2.54},{-29.,24.,5.4},61.f},
            {TEXT("Marsh"),{514.,-76.,3.05},{460.,-130.,.82},66.f},
            {TEXT("Gallery"),{-29.,-10.,3.52},{-39.,-16.61,3.02},59.f}};
        const int32 Index=(CaptureFrame-1)/57,Frame=(CaptureFrame-1)%57;
        if(Index>=int32(UE_ARRAY_COUNT(V))){FPlatformMisc::RequestExit(false);return;}
        if(Frame==0){
            bFixedView=true;bCockpit=false;SelectSetup(0);StartDrive(0);SetInspection(INDEX_NONE);
            Drive.place(172.,0.,0.);Drive.running=true;Drive.wetness=WetTarget=Index==11?.72:0.;
            Raceway->SetDaylight(Index==10?2:0);Raceway->SetWeather(Drive.wetness);
            bPhoto=true;ApplyPose();
            const auto& ShotView=V[Index];
            Camera->SetWorldLocationAndRotation(ShotView.Eye*100.,(ShotView.Target-ShotView.Eye).Rotation());
            Camera->SetFieldOfView(ShotView.Fov);
        }
        if(Frame==53)Shot(V[Index].Name);
        return;
    }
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
