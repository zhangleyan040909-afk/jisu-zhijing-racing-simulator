#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "Sim/Drive.h"
#include "ShanghaiRace.generated.h"

class UCameraComponent;
class UMaterialInterface;
class UProceduralMeshComponent;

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
private:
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
private:
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Body;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Wheels;
    UPROPERTY() TObjectPtr<UMaterialInterface> Paint;
    UPROPERTY() TObjectPtr<AShanghaiCircuit> Raceway;

    shsim::Drive Drive;
    bool bCockpit = false;
    void BuildCar();
    void AdjustCamera();
    void ApplyPose();
};

UCLASS()
class SHANGHAI_API AShanghaiHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
