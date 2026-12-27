    // A controlled load stand, followed by three production-car views and
    // a wet finish. This path is available only in the capture harness.
    const bool bTransientRun=FParse::Param(FCommandLine::Get(),TEXT("ShanghaiTransient"));
    if(bTransientRun || FParse::Param(FCommandLine::Get(),TEXT("ShanghaiFlexReview")))
    {
        static const TCHAR* StaticViews[]={TEXT("Light"),TEXT("Static"),TEXT("Loaded"),TEXT("Shear"),
            TEXT("RB20"),TEXT("W15"),TEXT("SF24"),TEXT("Rain"),TEXT("Straight")};
        const int32 Index=(CaptureFrame-1)/42,Frame=(CaptureFrame-1)%42;
        static const TCHAR* Steps[]={TEXT("Rest"),TEXT("Load1"),TEXT("Load4"),TEXT("Load12"),TEXT("Load48"),
            TEXT("Lift1"),TEXT("Lift4"),TEXT("Lift12"),TEXT("Lift48"),TEXT("Speed"),
            TEXT("Blue"),TEXT("Silver"),TEXT("Red"),TEXT("Gantry"),TEXT("Sun"),TEXT("Cloud"),
            TEXT("Terrace"),TEXT("Crowd"),TEXT("Grove"),TEXT("Bank"),TEXT("Detail"),TEXT("Grid")};
        if(Index>=int32(bTransientRun?UE_ARRAY_COUNT(Steps):UE_ARRAY_COUNT(StaticViews)))
        { FPlatformMisc::RequestExit(false);return; }
        const TCHAR* Label=bTransientRun?Steps[Index]:StaticViews[Index];
        const bool bStand=bTransientRun?Index<10:Index<4;
        if(Frame==0)
        {
            bFixedView=true;bCockpit=false;
            const int32 CarView=Index-(bTransientRun?10:4);
            SelectSetup(CarView>=0 && CarView<=2?CarView:0);
            StartDrive(0);bPhoto=true;
            SetInspection(INDEX_NONE);
            Drive.place(bStand?4520.:108.,-2.,0.);
            Drive.running=true;
            if(bTransientRun)Raceway->SetDaylight(Index==14?2:Index==16?1:0);
            Drive.wetness=WetTarget=(bTransientRun?Index==15:Index==7)?.7:0.;
            Raceway->SetWeather(Drive.wetness);
            int32 WheelNumber=0;
            for(auto& Tyre:Drive.car.wheels)
            {
                const bool bFront=WheelNumber++<2;
                if(bTransientRun && bStand)
                {
                    // Repeat the same fixed-step history up to each requested
                    // sample. Render time and GPU speed cannot affect the load.
                    Tyre.casing={};
                    Tyre.pressure=22.;
                    Tyre.angularSpeed=Tyre.longitudinalForce=Tyre.lateralForce=0.;
                    Tyre.load=1700.;
                    Tyre.advanceCasing(shsim::Vehicle::dt,bFront);
                    if(Index==0)continue;
                    constexpr int32 Counts[]={1,4,12,48};
                    const int32 Ticks=Counts[(Index-1)%4];
                    Tyre.load=8500.;
                    Tyre.lateralForce=-8000.;
                    for(int32 I=0;I<(Index<=4?Ticks:48);++I)Tyre.advanceCasing(shsim::Vehicle::dt,bFront);
                    if(Index>4)
                    {
                        Tyre.lateralForce=0.;
                        Tyre.load=1700.;
                        for(int32 I=0;I<(Index<=8?Ticks:48);++I)Tyre.advanceCasing(shsim::Vehicle::dt,bFront);
                    }
                    if(Index==9)
                    {
                        Tyre.load=8500.;
                        Tyre.angularSpeed=240.;
                        for(int32 I=0;I<48;++I)Tyre.advanceCasing(shsim::Vehicle::dt,bFront);
                    }
                    continue;
                }
                if(bStand)Tyre.load=Index==0?1700.:Index==1?3400.:8500.;
                Tyre.lateralForce=Index==3?8000.:0.;
                Tyre.longitudinalForce=Index==3?-3200.:0.;
                Tyre.waterFilm=Drive.wetness;
            }
            ApplyPose();
            if(bTransientRun && !bStand)
            {
                constexpr int32 Sites[]={-1,-1,-1,0,0,0,22,19,15,23,-1,20};
                PhotoSite=Sites[Index-10];
                if(Index==18){
                    // Look across the first outer planting row from the open end.
                    const FVector Eye(396.,-61.6,5.2),Focus(414.,-73.1,5.5);
                    Camera->SetWorldLocationAndRotation(Eye*100.,(Focus-Eye).Rotation());
                    Camera->SetFieldOfView(64.f);
                }
                else if(PhotoSite==-1)SetPhotoView(Index==20?20.:-8.,Index==20?79.:115.,Index==20?1.66:1.07);
                else if(PhotoSite==0)SetPhotoView(166.,260.,.63);
                else SetPhotoView(0.,120.,1.);
                return;
            }
            PhotoSite=bStand?-8:Index==7?-1:0;
            SetPhotoView(bStand || Index==7?0.:Index==8?166.:-48.,bStand?120.:Index==8?260.:136.,
                         bStand?1.07:Index==8?.63:1.04);
        }
        if(Frame==38)
        {
            if(bStand)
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
                FString Row=FString::Printf(TEXT("%s,%.1f,%.2f,%.4f,%.4f,%.4f,%.4f,%.4f,%d\n"),
                    Label,Tyre.load,Tyre.pressure,(36.-Support)*10.,
                    Tyre.patchHalfLength(.1525)*2000.,Down?(Last-First)*10.:0.,
                    (MaxY-17.5)*10.,MinZ*10.,Down);
                if(bTransientRun)
                {
                    Row.RemoveFromEnd(TEXT("\n"));
                    Row+=FString::Printf(TEXT(",%.5f,%.5f,%.2f\n"),Tyre.casing.shearY*1000.,
                        Tyre.radialDeflectionM(true)*1000.,Tyre.angularSpeed);
                }
                const FString Dir=FPaths::ProjectSavedDir()/TEXT("ShanghaiCapture");
                IFileManager::Get().MakeDirectory(*Dir,true);
                FFileHelper::SaveStringToFile(Row,*(Dir/TEXT("Flex.csv")),
                    FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
            }
            Shot(Label);
        }
        return;
    }
