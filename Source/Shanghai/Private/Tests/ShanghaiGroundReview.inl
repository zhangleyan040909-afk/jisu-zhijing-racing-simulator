    static const bool bGround=FParse::Param(FCommandLine::Get(),TEXT("ShanghaiGroundReview"));
    if(bGround)
    {
        // Initial pose, weather, driver demand and (case 4) ride height.
        // All FX must come from live contact samples.
        struct FCase {const TCHAR* Name;int32 Car;double S,D,V,Film,Brake,Steer;FVector Eye,Aim;float Fov;};
        static const FCase Cases[]={
            {TEXT("01-Roll"),0,4510.,-.7,39.,0.,.18,0.,{312.,-284.,61.},{152.,-65.,29.},39.f},
            {TEXT("02-Lock"),0,4570.,-2.,46.,0.,1.,.19,{415.,-565.,115.},{-25.,0.,33.},53.f},
            {TEXT("03-Runoff"),0,4727.,-15.13,27.,0.,.16,0.,{-498.,-293.,95.},{-109.,5.,27.},58.f},
            {TEXT("04-Skid"),0,4090.,1.,87.,0.,0.,0.,{-832.,-225.,78.},{-246.,0.,33.},49.f},
            {TEXT("05-Spray"),1,5330.,2.,55.,.82,0.,0.,{-759.,297.,169.},{-200.,0.,49.},58.f},
            {TEXT("06-Split"),2,4733.,-14.05,19.,0.,.06,0.,{-550.,192.,144.},{-135.,0.,22.},58.f},
            {TEXT("07-Stock"),0,4300.,0.,96.,0.,0.,0.,{-865.,270.,66.},{-253.,0.,31.},51.f},
            {TEXT("08-Flat"),2,4560.,-2.,39.,0.,1.,-.2,{308.,-286.,45.},{173.,-78.,30.},37.f}
        };
        constexpr int32 Period=46;
        const int32 Index=(CaptureFrame-1)/Period,Frame=(CaptureFrame-1)%Period;
        if(Index>=int32(UE_ARRAY_COUNT(Cases))) { FPlatformMisc::RequestExit(false);return; }
        const auto& C=Cases[Index];
        if(Frame==0)
        {
            bFixedView=true;bCockpit=false;
            SelectSetup(C.Car);
            StartDrive(0);
            bPhoto=true;
            Drive.place(C.S,C.D,C.V);
            if(Index==3) Drive.car.setup.staticFloor=.029;
            Drive.running=true;
            WetTarget=Drive.wetness=C.Film;
            Raceway->SetWeather(WetTarget);
            ApplyPose();
            Camera->SetRelativeLocationAndRotation(C.Eye,(C.Aim-C.Eye).Rotation());
            Camera->SetFieldOfView(C.Fov);
        }
        if(Frame>=10)
        {
            shsim::DriverInput Demand{C.Brake>0.?0.:.90,C.Brake,C.Steer};
            Demand.axisBrake=true;
            RunSession(1./60.,Demand,false,false);
            const auto& E=Drive.history.event(Drive.history.serial);
            const auto& W=Drive.car.wheels[0];
            const FString Line=FString::Printf(TEXT("%s,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n"),
                C.Name,Frame,Drive.road.s,Drive.road.offset,Drive.car.speed,W.slipRatio,W.scrubWatts,
                E.tyre[0].smoke,E.tyre[1].smoke,E.tyre[0].stones,E.tyre[1].stones,E.tyre[0].spray,Drive.car.skidWatts);
            const FString Dir=FPaths::ProjectSavedDir()/TEXT("ShanghaiCapture");
            IFileManager::Get().MakeDirectory(*Dir,true);
            FFileHelper::SaveStringToFile(Line,*(Dir/TEXT("Ground.csv")),
                FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
        }
        if(Frame==42)Shot(C.Name);
        return;
    }
