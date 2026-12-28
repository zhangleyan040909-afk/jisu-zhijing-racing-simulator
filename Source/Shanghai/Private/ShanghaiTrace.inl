namespace ShanghaiTrace
{
    static FString File(int32 Paint)
    {
        return FPaths::ProjectSavedDir()/TEXT("Ghosts")/FString::Printf(TEXT("Shanghai-%d-v1.bin"),Paint);
    }
}

void AShanghaiCar::LoadRecord()
{
    Trace.reset();
    Trace.best.clear();
    if(GhostMesh)GhostMesh->SetVisibility(false);
    if(Practice!=0)return;
    using Point=shsim::LapTrace::Point;
    const FString Path=ShanghaiTrace::File(Drive.paint);
    TArray<uint8> Bytes;
    constexpr int32 Size=sizeof(Point)*shsim::LapTrace::count;
    if(IFileManager::Get().FileSize(*Path)==Size && FFileHelper::LoadFileToArray(Bytes,*Path)&&Bytes.Num()==Size){
        Trace.best.resize(shsim::LapTrace::count);
        FMemory::Memcpy(Trace.best.data(),Bytes.GetData(),Size);
        if(!Trace.validRecord())Trace.best.clear();
        else Drive.run.bestLap=BestTimes[Drive.paint]=Trace.best.back().time;
    }
}

void AShanghaiCar::StoreRecord()
{
    if(Practice!=0 || CaptureFrame || !Trace.validRecord())return;
    const FString Path=ShanghaiTrace::File(Drive.paint);
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);
    const auto Bytes=MakeArrayView(reinterpret_cast<const uint8*>(Trace.best.data()),
        int32(sizeof(shsim::LapTrace::Point)*Trace.best.size()));
    const FString Temp=Path+TEXT(".tmp");
    if(FFileHelper::SaveArrayToFile(Bytes,*Temp))IFileManager::Get().Move(*Path,*Temp,true);
}

void AShanghaiCar::UpdateTrace()
{
    const auto& V=Drive.car;
    if(Race.phase==shsim::RacePhase::Racing) {
        Nearby.runners[0].push(Race.raceMetres(),Race.elapsed);
        int32 Id=1;
        for(const auto& Bot:Race.bots)Nearby.runners[Id++].push(Bot.distance,Race.elapsed);
        Nearby.compare();
    }
    if(Race.phase==shsim::RacePhase::Grid){Trace.reset();Trace.best.clear();return;}
    const auto Axis=Drive.track.at(Drive.road.s);
    bool Locked=false;
    for(const auto& W:V.wheels) Locked|=W.brakeLock>.52;
    if(Trace.update(Drive.run,Drive.road.s,Drive.road.offset,FMath::UnwindRadians(V.yaw-Axis.yaw),V.speed*3.6,Locked))
        StoreRecord();
    double S=0;
    shsim::LapTrace::Point Pose;
    if(GhostMode && Practice==0 && Trace.known && Trace.ghost(Drive.run.lapTime,S,Pose) &&
       FMath::Abs(S-Drive.road.s)>3.4 && FMath::Abs(S-Drive.road.s)<220.) {
        if(!GhostMesh)BuildGhost();
        const auto P=Drive.track.at(S);
        const auto Road=shsim::surfaceAt(S,Pose.offset);
        GhostMesh->SetWorldLocationAndRotation(
            FVector(P.x-FMath::Sin(P.yaw)*Pose.offset,P.y+FMath::Cos(P.yaw)*Pose.offset,Road.z)*100.,
            FRotator(FMath::RadiansToDegrees(FMath::Atan(Road.grade)),FMath::RadiansToDegrees(P.yaw+Pose.heading),
                -FMath::RadiansToDegrees(FMath::Atan(Road.bank))));
        GhostMesh->SetVisibility(true);
    } else if(GhostMesh) GhostMesh->SetVisibility(false);
}
