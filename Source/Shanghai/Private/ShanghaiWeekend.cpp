#include "ShanghaiRace.h"
#include "ShanghaiAudio.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

void AShanghaiCar::StopRumble()
{
    if(FeedbackHandle)
        if(auto* PC=Cast<APlayerController>(GetController()))
            PC->PlayDynamicForceFeedback(0.f,0.f,true,true,true,true,EDynamicForceFeedbackAction::Stop,FeedbackHandle);
    FeedbackHandle=0;
}

void AShanghaiCar::RunSession(double Delta,shsim::DriverInput Demand,bool Boost,bool Wing)
{
    using shsim::RacePhase;
    Drive.boost=Boost;
    Drive.drsRequest=Wing;
    if(Race.phase!=RacePhase::Idle)
    {
        Race.advance(Drive,Delta,Demand);
    }
    else
    {
        Drive.wetness=FMath::FInterpConstantTo(Drive.wetness,WetTarget,Delta,.09);
        Drive.advance(Delta,Demand);
        BestTimes[Drive.paint]=Drive.run.bestLap;
    }
    if(bTelemetry) WriteTelemetry();
    const float Vibration=static_cast<float>(FMath::Clamp(
        (.44*Drive.kerbSound+.30*Drive.looseSound+.18*Drive.car.slip)*Drive.car.speed/25.,0.,.55));
    if(Vibration>.025f && CaptureFrame==0 && Race.phase!=RacePhase::Finished)
    {
        if(auto* PC=Cast<APlayerController>(GetController()))
            FeedbackHandle=PC->PlayDynamicForceFeedback(Vibration,.18f,true,false,true,true,
                FeedbackHandle?EDynamicForceFeedbackAction::Update:EDynamicForceFeedbackAction::Start,FeedbackHandle);
    }
    else StopRumble();
    RaceAudio->UpdateDrive(Drive);
    ApplyPose();
}

void AShanghaiCar::WriteTelemetry()
{
    const double Time=GetWorld()->GetTimeSeconds();
    if(Time<TelemetryNext)return;
    TelemetryNext=Time+.095;
    if(TelemetryFile.IsEmpty())
    {
        const FString Folder=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Telemetry"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        TelemetryFile=FPaths::Combine(Folder,FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S-%s"))+TEXT(".csv"));
        FFileHelper::SaveStringToFile(TEXT("world_s,session_s,lap,position,station_m,offset_m,kph,gear,rpm,throttle,brake,steer,ers_fraction,ers_kw,drs,wetness,floor_mm,fl_C,fr_C,rl_C,rr_C,fl_brake_C,fr_brake_C,rl_brake_C,rr_brake_C,fl_psi,fr_psi,rl_psi,rr_psi,fl_wear,fr_wear,rl_wear,rr_wear\n"),
            *TelemetryFile,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
    const auto& C=Drive.car;
    FString Line=FString::Printf(TEXT("%.3f,%.3f,%d,%d,%.2f,%.2f,%.1f,%d,%.0f,%.3f,%.3f,%.3f,%.5f,%.1f,%d,%.3f,%.1f"),
        Time,Drive.run.clock,Race.showField()?Race.lap:Drive.run.lap,Race.showField()?Race.position:1,
        Drive.road.s,Drive.road.offset,C.speed*3.6,C.gear,C.rpm,Drive.input.throttle,
        Drive.input.brake,Drive.input.steer,C.ersCharge,C.ersPower,int32(C.drsOpen),Drive.wetness,C.floorHeight*1000.);
    for(int32 K=0;K<4;++K)
        for(const auto& W : C.wheels)
            Line+=FString::Printf(TEXT(",%.4f"),K==0?W.tyreTemp:K==1?W.brakeTemp:K==2?W.pressure:W.wear);
    Line+=TEXT("\n");
    FFileHelper::SaveStringToFile(Line,*TelemetryFile,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
        &IFileManager::Get(),FILEWRITE_Append);
}

void AShanghaiCar::UpdateField()
{
    if(!Raceway)return;
    Raceway->SetWeather(Drive.wetness);
    Raceway->SetLights(Race.lights);
    if(!Race.showField())
    {
        for (const auto& Rival : Rivals) if(Rival->IsVisible())Rival->SetVisibility(false);
        return;
    }
    // One component per opponent. Bake wheel offsets once. Opponents use a
    // lighter rigid mesh and do not allocate cameras or duplicate the simulation.
    if(Rivals.IsEmpty())
    {
        const FLinearColor Colours[]={{.97f,.23f,.008f},{.02f,.11f,.68f},{.018f,.28f,.17f},
                                      {.59f,.02f,.10f},{.70f,.77f,.87f}};
        for(int32 Index=0;Index<5;++Index)
        {
            auto* Part=NewObject<UProceduralMeshComponent>(Raceway);
            Part->SetupAttachment(Raceway->GetRootComponent());
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->RegisterComponent();
            Rivals.Add(Part);
            for(int32 J=0;J<8;++J)
            {
                if(const FProcMeshSection* Shell=Body->GetProcMeshSection(J))
                    Part->SetProcMeshSection(J,*Shell);
                Part->SetMeshSectionVisible(J,true);
                if(J==0 || J==2)
                {
                    auto* Tint=UMaterialInstanceDynamic::Create(CoachPaint,Part);
                    Tint->SetVectorParameterValue(TEXT("Color"),J==0?Colours[Index]:Colours[(Index+2)%5]);
                    Part->SetMaterial(J,Tint);
                }
                else Part->SetMaterial(J,Body->GetMaterial(J));
            }
            for(int32 W=0;W<4;++W)
            {
                auto* Wheel=Wheels[W].Get();
                for(int32 J=0;J<4;++J)
                {
                    if(!Wheel->GetProcMeshSection(J))continue;
                    FProcMeshSection Copy=*Wheel->GetProcMeshSection(J);
                    Copy.SectionLocalBox=FBox(ForceInit);
                    for(auto& V : Copy.ProcVertexBuffer)
                    {
                        V.Position+=Wheel->GetRelativeLocation();
                        Copy.SectionLocalBox+=V.Position;
                    }
                    const int32 Slot=8+W*4+J;
                    Part->SetProcMeshSection(Slot,Copy);
                    if(J==3)
                    {
                        auto* Sidewall=UMaterialInstanceDynamic::Create(Paint,Part);
                        const FLinearColor Band[]={FLinearColor(.8f,.02f,.02f),FLinearColor(.91f,.52f,.01f),
                                                   FLinearColor(.85f,.88f,.92f)};
                        Sidewall->SetVectorParameterValue(TEXT("Color"),Band[Index%3]);
                        Part->SetMaterial(Slot,Sidewall);
                    }
                    else Part->SetMaterial(Slot,Wheel->GetMaterial(J));
                }
            }
        }
    }
    for(int32 Index=0;Index<Rivals.Num();++Index)
    {
        const auto& Bot=Race.bots[Index];
        const auto Point=Drive.track.at(Bot.s);
        const auto Road=shsim::surfaceAt(Bot.s,Bot.offset);
        const FVector Pos(Point.x-FMath::Sin(Point.yaw)*Bot.offset,Point.y+FMath::Cos(Point.yaw)*Bot.offset,Road.z);
        auto* Rival=Rivals[Index].Get();
        Rival->SetWorldLocationAndRotation(Pos*100.,FRotator(FMath::RadiansToDegrees(FMath::Atan(Road.grade)),
            FMath::RadiansToDegrees(Point.yaw+Bot.yawOffset),-FMath::RadiansToDegrees(FMath::Atan(Road.bank))));
        if(!Rival->IsVisible())Rival->SetVisibility(true);
    }
}
