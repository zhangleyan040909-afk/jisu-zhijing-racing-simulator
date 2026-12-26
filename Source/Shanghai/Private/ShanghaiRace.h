#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "Sim/Drive.h"
#include "ShanghaiRace.generated.h"

class UCameraComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UMaterialInterface;
class UProceduralMeshComponent;
class UShanghaiAudio;

UCLASS()
class SHANGHAI_API AShanghaiGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AShanghaiGameMode();
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
};

UCLASS()
class SHANGHAI_API AShanghaiCircuit : public AActor
{
    GENERATED_BODY()
public:
    AShanghaiCircuit();
    void BuildRoad(const shsim::Circuit& Circuit);
    void SetWeather(double Wetness);
private:
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> KeyLight;
    UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Mist;
    int32 Moisture = INDEX_NONE;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Pavement;
    UPROPERTY() TObjectPtr<UMaterialInterface> Paint;
};

UCLASS()
class SHANGHAI_API AShanghaiCar : public APawn
{
    GENERATED_BODY()
public:
    AShanghaiCar();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    const shsim::Drive& GetDrive() const { return Drive; }
    bool IsInGarage() const { return bGarage; }
    bool InCockpit() const { return bCockpit && !bGarage; }
    bool IsClay() const { return bClay; }
    int32 GetPractice() const { return Practice; }
    int32 GetRadioCue() const;
    bool IsRadioMuted() const;
private:
    UPROPERTY() TObjectPtr<UShanghaiAudio> RaceAudio;
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<USceneCaptureComponent2D> RearCamera;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> RearFeed;
    UPROPERTY() TObjectPtr<UMaterialInterface> MirrorPaint;
    UPROPERTY() TObjectPtr<UMaterialInterface> CoachPaint;
    double MirrorLast = -1.;
    void UpdateMirrors();
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Body;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> SteeringWheel;
    UPROPERTY() TObjectPtr<UMaterialInterface> DisplayPaint;
    UPROPERTY() TObjectPtr<UMaterialInterface> ClayPaint;
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> BodyMaterials;
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> RimMaterials;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Wheels;
    UPROPERTY() TObjectPtr<UMaterialInterface> Paint;
    UPROPERTY() TObjectPtr<AShanghaiCircuit> Raceway;

    shsim::Drive Drive;
    bool bCockpit = false;
    bool bGarage = true;
    bool bClay = false;
    double OrbitAngle = 42.;
    double OrbitHeight = 225.;
    int32 Practice = 0;
    int32 ShownCompound = INDEX_NONE;
    double BestTimes[3] = {};
    void SelectSetup(int32 NewSetup);
    void StartDrive(int32 Mode);
    void BuildCar();
    void BuildCockpit();
    void UpdateCockpit();
    void ShowClay(bool bEnabled);
    void AdjustCamera();
    void ApplyPose();
#if WITH_EDITOR
    int32 CaptureFrame = 0;
    int32 SurveyFrame = 0;
    void CaptureDrive();
#endif
};

UCLASS()
class SHANGHAI_API AShanghaiHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
