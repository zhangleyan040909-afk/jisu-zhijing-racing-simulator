    static const bool bReviewContact=FParse::Param(FCommandLine::Get(),TEXT("ShanghaiContactReview"));
    if(bReviewContact)
    {
        // Keep the tread comparison at the same physical hub, load and pose.
        static const TCHAR* Labels[]={TEXT("Fresh"),TEXT("Aged"),TEXT("Lock"),TEXT("Skid"),
            TEXT("Gravel1"),TEXT("Gravel2"),TEXT("Gravel3"),TEXT("Pack")};
        int32 Frame=CaptureFrame-1,Index=0;
        for(;Index<8;++Index)
        {
            const int32 Duration=Index<2?40:Index<4?171:78;
            if(Frame<Duration)break;
            Frame-=Duration;
        }
        if(Index>=8){FPlatformMisc::RequestExit(false);return;}
        if(Frame==0)
        {
            bFixedView=true;bCockpit=false;
            if(Index!=5 && Index!=6)
            {
                SelectSetup(0);StartDrive(Index==7?4:0);
            }
            bPhoto=true;
            SetInspection(INDEX_NONE);
            if(Index<2)
            {
                Drive.run.compound=0;
                Drive.place(4520.,-2.,0.);
                auto& Wheel=Drive.car.wheels[0];
                Wheel.load=3400.;
                if(Index==1)shsim::conditioning::run(Wheel,0,-1.);
            }
            else if(Index==2)
            {
                Drive.place(4570.,-2.,46.);
            }
            else if(Index==3)
            {
                Drive.place(4090.,1.,87.);Drive.car.setup.staticFloor=.029;
            }
            else if(Index<7)
            {
                Drive.place(4727.,-15.13,27.);
            }
            else
            {
                for(int32 I=0;I<453;++I)Race.advance(Drive,1./60.,ShanghaiEndurance::pilot(Drive));
                Camera->SetFieldOfView(57.f);
            }
            if(Index<7)
            {
                Drive.running=true;WetTarget=Drive.wetness=0.;Raceway->SetWeather(0.);
            }
            ApplyPose();
            if(Index<7)
            {
                PhotoSite=Index<2?-4:Index==2?-5:Index==3?-6:-7;
                SetPhotoView(0.,120.,1.);
            }
        }
        if(Index==7)
        {
            RunSession(1./60.,ShanghaiEndurance::pilot(Drive),false,false);
            const auto& B=Race.bots[4];
            const FVector Aim=FVector(B.car.x,B.car.y,B.contact.z+.43)*100.;
            const FVector Eye=Aim+FRotator(0.,FMath::RadiansToDegrees(B.car.yaw),0.).RotateVector({-781.,-343.,132.});
            Camera->SetWorldLocationAndRotation(Eye,(Aim-Eye).Rotation());
        }
        else if(Index>=2 && Frame>=10 && Frame<(Index<4?46:70))
        {
            shsim::DriverInput Demand{};
            if(Index==2){Demand.brake=1.;Demand.steer=.19;}
            if(Index==3)Demand.throttle=.9;
            Demand.axisBrake=true;
            RunSession(1./60.,Demand,false,false);
        }
        const bool bDecay=Frame==169;
        if(Frame==(Index<2?36:Index<4?42:69) || bDecay)
        {
            const auto& W=Drive.car.wheels[0];
            const auto& Debris=Drive.history.fragments;
            const auto Bed=Drive.history.gravel.sample(4735.,-15.94);
            int32 Smoke,Jet,Finished,Alive,Loaded=0;
            SprayReport(Smoke,Jet,Finished,Alive);
            if(Race.showField())for(const auto& B:Race.bots)
                for(const auto& Tyre:B.car.wheels)if(Tyre.load>1.)++Loaded;
            const FString Row=FString::Printf(TEXT("%s,%.6f,%.6f,%.6f,%.6f,%d,%d,%d,%.4f,%.6f,%llu,%llu,%llu,%d,%.5f,%d,%d\n"),
                Labels[Index],W.wear,W.wearBand[0],W.wearBand[1],W.wearBand[2],W.heatCycles,Smoke,Jet,
                Bed.depth*1000.,Bed.packing,static_cast<unsigned long long>(Debris.emitted),
                static_cast<unsigned long long>(Debris.groundHits),static_cast<unsigned long long>(Debris.bodyHits),
                Loaded,Drive.car.speed,Finished,Alive);
            const FString Dir=FPaths::ProjectSavedDir()/TEXT("ShanghaiCapture");
            IFileManager::Get().MakeDirectory(*Dir,true);
            FFileHelper::SaveStringToFile(Row,*(Dir/(bDecay?TEXT("Decay.csv"):TEXT("Review.csv"))),
                FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
            if(!bDecay)Shot(Labels[Index]);
        }
        return;
    }
