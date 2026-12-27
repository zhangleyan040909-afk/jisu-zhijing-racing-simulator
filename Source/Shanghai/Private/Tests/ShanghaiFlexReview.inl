    // A controlled load stand, followed by three production-car views and
    // a wet finish. This path is available only in the capture harness.
    if(FParse::Param(FCommandLine::Get(),TEXT("ShanghaiFlexReview")))
    {
        static const TCHAR* Labels[]={TEXT("Light"),TEXT("Static"),TEXT("Loaded"),TEXT("Shear"),
            TEXT("RB20"),TEXT("W15"),TEXT("SF24"),TEXT("Rain"),TEXT("Straight")};
        const int32 Index=(CaptureFrame-1)/42,Frame=(CaptureFrame-1)%42;
        if(Index>=UE_ARRAY_COUNT(Labels)){FPlatformMisc::RequestExit(false);return;}
        if(Frame==0)
        {
            bFixedView=true;bCockpit=false;
            SelectSetup(Index>=4 && Index<=6?Index-4:0);
            StartDrive(0);bPhoto=true;
            SetInspection(INDEX_NONE);
            Drive.place(Index<4?4520.:108.,-2.,0.);
            Drive.running=true;
            Drive.wetness=WetTarget=Index==7?.7:0.;
            Raceway->SetWeather(Drive.wetness);
            for(auto& Tyre:Drive.car.wheels)
            {
                Tyre.load=Index==0?1700.:Index==1?3400.:Index<=3?8500.:2000.;
                Tyre.lateralForce=Index==3?8000.:0.;
                Tyre.longitudinalForce=Index==3?-3200.:0.;
                Tyre.waterFilm=Drive.wetness;
            }
            ApplyPose();
            PhotoSite=Index<4?-8:Index==7?-1:0;
            SetPhotoView(Index<4 || Index==7?0.:Index==8?166.:-48.,Index<4?120.:Index==8?260.:136.,
                         Index<4?1.07:Index==8?.63:1.04);
        }
        if(Frame==38)
        {
            if(Index<4)
            {
                // Measure actual post-deformation section positions in the
                // road frame, including the wheel-centre placement in UE.
                const auto Contact=shsim::contactAt(Drive.track,Drive.car,Drive.wetness);
                const auto& Tyre=Drive.car.wheels[0];
                const auto* Section=Wheels[0]->GetProcMeshSection(4);
                const FTransform Hub=Calipers[0]->GetComponentTransform();
                const double Y=-.5*Drive.car.setup.contactTrack(true);
                const double X=Drive.car.setup.frontArm;
                const double C=FMath::Cos(Drive.car.yaw),S=FMath::Sin(Drive.car.yaw);
                const FVector Patch=FVector(Drive.car.x+C*X-S*Y,Drive.car.y+S*X+C*Y,Contact.wheelZ[0])*100.;
                const double Support=-Hub.InverseTransformPosition(Patch).Z;
                double MinZ=1.e6,MaxY=0.,First=1.e6,Last=-1.e6;
                int32 Down=0;
                if(Section)for(const auto& Vertex:Section->ProcVertexBuffer)
                {
                    const FVector V=Hub.InverseTransformPosition(
                        Wheels[0]->GetComponentTransform().TransformPosition(Vertex.Position));
                    MinZ=FMath::Min(MinZ,V.Z+Support);
                    MaxY=FMath::Max(MaxY,FMath::Abs(V.Y));
                    if(FMath::Abs(V.Y)<6. && FMath::Abs(V.Z+Support)<.025)
                    {
                        First=FMath::Min(First,V.X);Last=FMath::Max(Last,V.X);++Down;
                    }
                }
                const FString Row=FString::Printf(TEXT("%s,%.1f,%.2f,%.4f,%.4f,%.4f,%.4f,%.4f,%d\n"),
                    Labels[Index],Tyre.load,Tyre.pressure,(36.-Support)*10.,
                    Tyre.patchHalfLength(.1525)*2000.,Down?(Last-First)*10.:0.,
                    (MaxY-17.5)*10.,MinZ*10.,Down);
                const FString Dir=FPaths::ProjectSavedDir()/TEXT("ShanghaiCapture");
                IFileManager::Get().MakeDirectory(*Dir,true);
                FFileHelper::SaveStringToFile(Row,*(Dir/TEXT("Flex.csv")),
                    FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
            }
            Shot(Labels[Index]);
        }
        return;
    }
