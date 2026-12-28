#include "ShanghaiRace.h"
#include "ShanghaiAudio.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Camera/CameraComponent.h"

void AShanghaiCar::UpdateDriverView()
{
    if (Screen!=EDriveScreen::Racing || bGarage || bPhoto) return;
    const shsim::DriverFeedback Still{};
    const auto& Eye=bFixedView?Still:DriverView;
    const int32 Mount=bCockpit?(CameraMode==3?3:1):CameraMode;
    FVector Pos;
    FRotator Aim;
    double Fov=78.;
    if(Mount==2) {
        // Mount above the roll hoop. All offsets in chassis centimetres.
        constexpr double MountX[]={-108.,-106.,-110.};
        constexpr double MountZ[]={151.,150.,152.};
        Pos=FVector(MountX[Drive.paint]+Eye.surge*.32,4.+Eye.sway*.18,MountZ[Drive.paint]+Eye.lift*.45);
        Aim=FRotator(-12.5+Eye.pitch*.34,Eye.glance*.16,Eye.bank*.32);
        Fov=FMath::Clamp(CockpitFov-6.,75.,102.)+Eye.lens*1.4;
    } else if(Mount==4) {
        Pos=FVector(267.,0.,35.+Eye.lift*.32);
        Aim=FRotator(-3.+Eye.pitch*.22,0.,Eye.bank*.28);
        Fov=89.+Eye.lens*2.;
    } else if(Mount==5) {
        Pos=FVector(-982.+Eye.surge*3.,-Eye.glance*7.,374.+Eye.lift*.3);
        Aim=FRotator(-14.+Eye.pitch*.2,Eye.glance*.58,Eye.bank*.15);
        Fov=76.+Eye.lens*3.;
    } else if(bCockpit) {
        const bool Helmet=Mount==3;
        Pos=FVector(-51.+Eye.surge,Eye.sway*(Helmet?1.22:.52),103.5+Eye.lift-(Helmet?3.:0.));
        Aim=FRotator(-7.+Eye.pitch,Eye.glance*(Helmet?1.2:.64),Eye.bank*(Helmet?1.:.43));
        Fov=CockpitFov-(Helmet?5.:0.);
    } else {
        Pos=FVector(-734.+Eye.surge*4.,-Eye.glance*6.,266.+Eye.lift*.42);
        Aim=FRotator(-12.+Eye.pitch*.27,Eye.glance*.66,Eye.bank*.23);
        Fov=78.+Eye.lens*5.2;
    }
    if(Mount==1 || Mount==2 || Mount==3){
        Pos.Z+=(SeatHeight-2)*2.;
        Aim.Pitch+=(SeatPitch-2)*2.;
    }
    Camera->SetRelativeLocationAndRotation(Pos,Aim);
    Camera->SetFieldOfView(static_cast<float>(Fov));
}

#include "ShanghaiTrace.inl"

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
        const auto Before=Race.phase;
        Race.advance(Drive,Delta,Demand);
        RainNow=Race.rainfall;
        if (Before!=Race.phase && (Race.phase==RacePhase::Grid || Race.phase==RacePhase::Finished))
        {
            WheelController.Suspend();
            DriverView={};
            StopRumble();
        }
    }
    else
    {
        Drive.advance(Delta,Demand,WetTarget);
        RainNow+=FMath::Clamp(WetTarget-RainNow,-Delta*.17,Delta*.13);
        BestTimes[Drive.paint]=Drive.run.bestLap;
    }
    UpdateTrace();
    if(bTelemetry) WriteTelemetry();
    const auto& Vehicle=Drive.car;
    const double FrontLock=FMath::Max(Vehicle.wheels[0].brakeLock,Vehicle.wheels[1].brakeLock);
    DriverView.contact(Vehicle);
    DriverView.advance(Delta,Vehicle.speed,Vehicle.longitudinalAccel,Vehicle.lateralAccel,
        Vehicle.yawRate,Drive.kerbSound,Drive.looseSound,Vehicle.slip,FrontLock,Vehicle.frontTrailTorque());
    const float Vibration=static_cast<float>(FMath::Min(.55,DriverView.buzz));
    if(Vibration>.025f && CaptureFrame==0 && Race.phase!=RacePhase::Finished)
    {
        if(auto* PC=Cast<APlayerController>(GetController()))
            FeedbackHandle=PC->PlayDynamicForceFeedback(Vibration,.18f,true,false,true,true,
                FeedbackHandle?EDynamicForceFeedbackAction::Update:EDynamicForceFeedbackAction::Start,FeedbackHandle);
    }
    else StopRumble();
    RaceAudio->SetScene(InCockpit(),Drive.paint,EngineLevel*.1f,AmbientLevel*.1f,RadioLevel*.1f);
    if(Race.showField())
    {
        int32 Id=0;
        for(const auto& Bot:Race.bots)
        {
            const double Ahead=FMath::UnwindDegrees((Bot.s-Drive.road.s)*360./shsim::Circuit::Length)*shsim::Circuit::Length/360.;
            RaceAudio->SetRival(Id++,Ahead,Bot.offset-Drive.road.offset,Bot.speed-Vehicle.speed,Bot.speed);
        }
    }
    RaceAudio->UpdateDrive(Drive);
    ApplyPose();
    RecordReview(Delta);
    UpdateDriverView();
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
        FFileHelper::SaveStringToFile(TEXT("world_s,session_s,lap,position,station_m,offset_m,kph,gear,rpm,throttle,brake,steer,ers_fraction,ers_kw,drs,wetness,floor_mm,fl_C,fr_C,rl_C,rr_C,fl_brake_C,fr_brake_C,rl_brake_C,rr_brake_C,fl_psi,fr_psi,rl_psi,rr_psi,fl_wear,fr_wear,rl_wear,rr_wear,compound,fl_slip,fr_slip,rl_slip,rr_slip,floor_contact,key_hold_ms,rack_deg,key_profile,diff_nm,rear_delta_rad_s,fl_load_n,fr_load_n,rl_load_n,rr_load_n,heave_mm,dive_deg,lean_deg,aero_front_n,aero_rear_n,fl_road_grip,fr_road_grip,rl_road_grip,rr_road_grip,fl_limit_n,fr_limit_n,rl_limit_n,rr_limit_n,fl_usage,fr_usage,rl_usage,rr_usage,fl_scrub_w,fr_scrub_w,rl_scrub_w,rr_scrub_w,fl_inner,fl_mid,fl_outer,fl_blister,fl_heat_age,fl_cycles,fl_rut_mm,fl_packing,fr_inner,fr_mid,fr_outer,fr_blister,fr_heat_age,fr_cycles,fr_rut_mm,fr_packing,rl_inner,rl_mid,rl_outer,rl_blister,rl_heat_age,rl_cycles,rl_rut_mm,rl_packing,rr_inner,rr_mid,rr_outer,rr_blister,rr_heat_age,rr_cycles,rr_rut_mm,rr_packing,skid_w,grains,ground_hits,body_hits\n"),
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
    Line+=FString::Printf(TEXT(",%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.2f,%.5f,%d"),Drive.run.compound,
        C.wheels[0].slipRatio,C.wheels[1].slipRatio,C.wheels[2].slipRatio,C.wheels[3].slipRatio,C.floorContact,
        Drive.keyHoldSeconds()*1000.,FMath::RadiansToDegrees(C.steering),Drive.keyResponse);
    Line+=FString::Printf(TEXT(",%.4f,%.4f,%.2f,%.2f,%.2f,%.2f"),
        C.diffTorque,C.wheels[3].angularSpeed-C.wheels[2].angularSpeed,
        C.wheels[0].load,C.wheels[1].load,C.wheels[2].load,C.wheels[3].load);
    Line+=FString::Printf(TEXT(",%.4f,%.5f,%.5f,%.2f,%.2f"),
        C.body.heave*1000., FMath::RadiansToDegrees(C.body.dive), FMath::RadiansToDegrees(C.body.lean),
        C.frontDownforce,C.downforce-C.frontDownforce);
    for (int32 K=0;K<4;++K)
        for (const auto& W:C.wheels)
            Line+=FString::Printf(TEXT(",%.5f"),K==0?W.roadGrip:K==1?W.capacity:K==2?W.utilization:W.scrubWatts);
    // Keep the first 69 columns stable. The remaining channels are grouped by wheel.
    const auto Contact=shsim::contactAt(Drive.track,C,Drive.wetness);
    for(int32 I=0;I<4;++I)
    {
        const auto& W=C.wheels[I];
        const auto Bed=Drive.history.gravel.sample(Contact.wheelS[I],Contact.wheelOffset[I]);
        Line+=FString::Printf(TEXT(",%.6f,%.6f,%.6f,%.6f,%.6f,%d,%.4f,%.6f"),
            W.wearBand[0],W.wearBand[1],W.wearBand[2],
            FMath::Max3(W.blisterBand[0],W.blisterBand[1],W.blisterBand[2]),
            W.heatAge,W.heatCycles,Bed.depth*1000.,Bed.packing);
    }
    const auto& G=Drive.history.fragments;
    Line+=FString::Printf(TEXT(",%.2f,%llu,%llu,%llu\n"),C.skidWatts,static_cast<unsigned long long>(G.emitted),
        static_cast<unsigned long long>(G.groundHits),static_cast<unsigned long long>(G.bodyHits));
    FFileHelper::SaveStringToFile(Line,*TelemetryFile,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
        &IFileManager::Get(),FILEWRITE_Append);
}

void AShanghaiCar::UpdateField()
{
    if(!Raceway)return;
    Raceway->SetWeather(Drive.wetness,Screen==EDriveScreen::Racing && !bPhoto?.76*RainNow+.24*Drive.wetness:-1.);
    Raceway->SetLights(Race.lights);
    if(!Race.showField())
    {
        for (const auto& Rival : Rivals) if(Rival->IsVisible())Rival->SetVisibility(false,true);
        return;
    }
    // One sprung body plus four independently posed lightweight wheel meshes
    // per opponent. Only a puncture triggers a rebuild of the rubber.
    if (RivalPaint!=Drive.paint)
    {
        for(auto& Old : RivalWheels) if(Old) Old->DestroyComponent();
        RivalWheels.Reset();
        for(auto& Old : Rivals) if(Old) Old->DestroyComponent();
        Rivals.Reset();
        RivalPaint=Drive.paint;
    }
    if(Rivals.IsEmpty())
    {
        // Bake each of the three real profile meshes once, twice per team on
        // the grid including the player. Never alter the live car components.
        TGuardValue<int32> SavePaint(Drive.paint,Drive.paint);
        TGuardValue<int32> SaveMark(ShownCompound,ShownCompound);
        TGuardValue<TObjectPtr<UProceduralMeshComponent>> SaveBody(Body,
            TObjectPtr<UProceduralMeshComponent>(NewObject<UProceduralMeshComponent>(this)));
        TGuardValue<TArray<TObjectPtr<UProceduralMeshComponent>>> SaveWheels(Wheels,
            TArray<TObjectPtr<UProceduralMeshComponent>>{});
        for(int32 Wheel=0;Wheel<4;++Wheel)
            Wheels.Add(NewObject<UProceduralMeshComponent>(this));
        for(int32 Team=0;Team<3;++Team)
        {
            Drive.paint=Team;
            BuildCar(true);
            for(int32 Seat=0;Seat<2;++Seat)
            {
                if(Team==RivalPaint && Seat==0) continue;
                const int32 Index=Rivals.Num();
                RivalTyres[Index]=INDEX_NONE;
                auto* Part=NewObject<UProceduralMeshComponent>(Raceway);
                Part->SetupAttachment(Raceway->GetRootComponent());
                Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Part->RegisterComponent();
                Rivals.Add(Part);
                for(int32 J=0;J<Body->GetNumSections();++J)
                {
                    // Skip the live mirror texture and hide the shared race number on the second car.
                    if(J==8 || J==32 || (J==10 && Seat==1)) continue;
                    if(const FProcMeshSection* Shell=Body->GetProcMeshSection(J))
                    {
                        Part->SetProcMeshSection(J,*Shell);
                        Part->SetMeshSectionVisible(J,true);
                        Part->SetMaterial(J,Body->GetMaterial(J));
                    }
                }
                for(int32 W=0;W<4;++W)
                {
                    auto* Wheel=Wheels[W].Get();
                    auto* Rolling=NewObject<UProceduralMeshComponent>(Raceway);
                    Rolling->SetupAttachment(Part);
                    Rolling->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Rolling->SetCanEverAffectNavigation(false);
                    Rolling->RegisterComponent();
                    RivalWheels.Add(Rolling);
                    RivalSag[Index*4+W]=0.f;
                    for(int32 J=0;J<4;++J)
                    {
                        const FProcMeshSection* Section=Wheel->GetProcMeshSection(J);
                        if(!Section)continue;
                        Rolling->SetProcMeshSection(J,*Section);
                        if(J==3) Rolling->SetMaterial(J,UMaterialInstanceDynamic::Create(Paint,Rolling));
                        else if(J==0){
                            auto* Tread=UMaterialInstanceDynamic::Create(Paint,Rolling);
                            Tread->SetVectorParameterValue(TEXT("Color"),FLinearColor(.012f,.013f,.016f));
                            Tread->SetScalarParameterValue(TEXT("Roughness"),.78f);
                            Tread->SetScalarParameterValue(TEXT("Specular"),.155f);
                            Rolling->SetMaterial(J,Tread);
                        }
                        else Rolling->SetMaterial(J,Wheel->GetMaterial(J));
                    }
                }
            }
        }
    }
    for(int32 Index=0;Index<Rivals.Num();++Index)
    {
        const auto& Bot=Race.bots[Index];
        const auto& Car=Bot.car;
        const auto& Ground=Bot.contact;
        if(RivalTyres[Index]!=Car.compound){
            RivalTyres[Index]=Car.compound;
            const FLinearColor Band[]={{.87f,.018f,.014f},{.957f,.488f,.013f},{.88f,.90f,.93f},{.017f,.77f,.21f},{.026f,.27f,1.f}};
            for(int32 J=Index*4;J<Index*4+4;++J){
                auto* Rolling=RivalWheels[J].Get();
                if(auto* Label=Cast<UMaterialInstanceDynamic>(Rolling->GetMaterial(3)))
                    Label->SetVectorParameterValue(TEXT("Color"),Band[Car.compound]);
                if(auto* Tread=Cast<UMaterialInstanceDynamic>(Rolling->GetMaterial(0)))
                    Tread->SetScalarParameterValue(TEXT("Layer"),Car.compound==4?3.34f:Car.compound==3?3.18f:3.f);
            }
        }
        auto* Rival=Rivals[Index].Get();
        Rival->SetWorldLocationAndRotation(FVector(Car.x,Car.y,Ground.z)*100.,
            FRotator(FMath::RadiansToDegrees(Ground.pitch),FMath::RadiansToDegrees(Car.yaw),
                     FMath::RadiansToDegrees(Ground.roll)));
        const double Pitch=FMath::Tan(Ground.pitch),Bank=FMath::Tan(Ground.roll);
        for(int32 W=0;W<4;++W)
        {
            const bool Front=W<2;
            const double Side=W%2==0?-.5:.5;
            const double X=Front?Car.setup.frontArm:-Car.setup.rearArm;
            const double Plane=Ground.z+X*Pitch-Side*Car.setup.contactTrack(Front)*Bank;
            const double Drop=Car.wheels[W].collapse;
            const double Height=.36-Drop+Ground.wheelZ[W]-Plane;
            float& Old=RivalSag[Index*4+W];
            if(FMath::Abs(Drop-Old)>.002 || (Drop==0. && Old!=0.f)){
                // Squeeze tread and paint relative to the bead. Never scale the hub.
                auto* Rolling=RivalWheels[Index*4+W].Get();
                const double K=FMath::Max(.01,.36-Drop-.224)/FMath::Max(.01,.36-Old-.224);
                for(int32 Layer:{0,3}){
                    auto* Mesh=Rolling->GetProcMeshSection(Layer);
                    if(!Mesh)continue;
                    TArray<FVector> Verts;
                    Verts.Reserve(Mesh->ProcVertexBuffer.Num());
                    for(const auto& Vertex:Mesh->ProcVertexBuffer){
                        FVector Point=Vertex.Position;
                        const double Radius=FMath::Sqrt(Point.X*Point.X+Point.Z*Point.Z);
                        if(Radius>22.4){
                            const double Scale=(22.4+K*(Radius-22.4))/Radius;
                            Point.X*=Scale;Point.Z*=Scale;
                        }
                        Verts.Add(Point);
                    }
                    Rolling->UpdateMeshSection_LinearColor(Layer,Verts,{},{},{},{});
                }
                Old=Drop;
            }
            RivalWheels[Index*4+W]->SetRelativeLocationAndRotation(
                FVector(X,Side*Car.setup.track,Height)*100.,
                FRotator(-FMath::RadiansToDegrees(Car.wheels[W].rollingAngle),
                         FMath::RadiansToDegrees(Car.roadWheelAngle(W)),0.));
        }
        if(!Rival->IsVisible())Rival->SetVisibility(true,true);
    }
}
