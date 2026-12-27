#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "UObject/StrongObjectPtr.h"

// Each packet starts at a world-space footprint sampled at 240 Hz. Emitter
// components stay where they were spawned, so steering never drags old smoke.
// A shared budget includes the other five cars. Pool size is independent of
// the number of physics steps consumed by a display frame.
struct FShanghaiSprays
{
    enum EKind { Tyre,Metal,Kinds };
    struct FBurst
    {
        TWeakObjectPtr<UNiagaraComponent> Part;
        bool bLive=false;
    };
    struct FPool
    {
        TStrongObjectPtr<UNiagaraSystem> Asset;
        TArray<FBurst> Slots;
        int32 Starts=0,Finishes=0,Limit=0;
    } Pools[Kinds];
    TWeakObjectPtr<AActor> Circuit;
    double Charge[shsim::RaceControl::fieldSize][5]{};
    bool bFrozen=false;
    int32 Detail=1;
    void Init(AActor* Owner)
    {
        Circuit=Owner;
        if(FParse::Param(FCommandLine::Get(),TEXT("ShanghaiCoreOnly")))return;
        Pools[Tyre].Asset.Reset(LoadObject<UNiagaraSystem>(nullptr,TEXT("/Game/ContactFX/NS_TreadHaze.NS_TreadHaze")));
        Pools[Metal].Asset.Reset(LoadObject<UNiagaraSystem>(nullptr,TEXT("/Game/ContactFX/NS_SkidJet.NS_SkidJet")));
        Pools[Tyre].Limit=58;
        Pools[Metal].Limit=23;
    }
    bool Ready(EKind K)const{return Pools[K].Asset.IsValid() && Circuit.IsValid();}
    void Poll(int32 Quality)
    {
        Detail=Quality;
        for(auto& Pool:Pools)
        for(auto& Slot:Pool.Slots)if(Slot.bLive)
        {
            auto* C=Slot.Part.Get();
            if(!C || C->IsComplete())
            {
                Slot.bLive=false;
                ++Pool.Finishes;
            }
        }
    }
    void Freeze(bool Value)
    {
        if(bFrozen==Value)return;
        bFrozen=Value;
        for(auto& Pool:Pools)
        for(auto& Slot:Pool.Slots)
            if(auto* C=Slot.Part.Get();C && Slot.bLive)C->SetPaused(Value);
    }
    void Clear()
    {
        for(auto& Row:Charge)for(auto& V:Row)V=0.;
        for(auto& Pool:Pools)
        {
            for(auto& Slot:Pool.Slots)if(Slot.bLive)
            {
                if(auto* C=Slot.Part.Get()){C->SetPaused(false);C->DeactivateImmediate();}
                Slot.bLive=false;
            }
            Pool.Starts=Pool.Finishes=0;
        }
        bFrozen=false;
    }
    void Burst(EKind Kind,const FVector& Source,const FVector& Along,int32 Driver)
    {
        if(!Ready(Kind) || bFrozen)return;
        auto& Pool=Pools[Kind];
        const int32 Limit=Detail==0?Pool.Limit/2:Pool.Limit;
        // Leave the last slots for the player's front and rear contact events.
        const int32 Usable=Driver?Limit*2/3:Limit;
        int32 Index=0;
        while(Index<Pool.Slots.Num() && Pool.Slots[Index].bLive)++Index;
        if(Index>=Usable)return;
        if(Index==Pool.Slots.Num())Pool.Slots.AddDefaulted();
        auto& Slot=Pool.Slots[Index];
        auto* Part=Slot.Part.Get();
        if(!Part)
        {
            Part=NewObject<UNiagaraComponent>(Circuit.Get());
            Part->SetAutoActivate(false);
            Part->SetAutoDestroy(false);
            Part->SetCanEverAffectNavigation(false);
            Part->SetCastShadow(false);
            Part->SetAsset(Pool.Asset.Get());
            Part->RegisterComponent();
            Slot.Part=Part;
        }
        Part->SetWorldLocationAndRotation(Source*100.,Along.Rotation());
        Part->SetRandomSeedOffset(Pool.Starts*13+Driver*7+19);
        Part->Activate(true);
        Slot.bLive=Part->IsActive();
        if(Slot.bLive)++Pool.Starts;
    }
    void Feed(int32 Driver,int32 Channel,double Strength,double Seconds,
              const FVector& Location,const FVector& Direction)
    {
        auto& Budget=Charge[Driver][Channel];
        if(Strength<=0.){Budget=0.;return;}
        const bool Block=Channel==4;
        const double Rate=(Block?33.:17.)*(Driver?.48:1.)*(Detail==0?.56:1.);
        // Short, hard impulses should show in the very first physics step.
        if(Budget==0. && Strength>.18)Budget=.994;
        Budget+=Rate*Seconds*Strength;
        if(Budget>=1.)
        {
            Budget=FMath::Max(.000001,Budget-1.);
            Burst(Block?Metal:Tyre,Location,Direction,Driver);
        }
    }
    void Player(const shsim::RoadEvent& E)
    {
        const FVector Along(E.vx,E.vy,0.);
        for(int32 I=0;I<4;++I)
        {
            const auto& P=E.tyre[I];
            Feed(0,I,P.smoke,shsim::Vehicle::dt,FVector(P.x,P.y,P.z+.033),Along);
        }
        Feed(0,4,E.spark,shsim::Vehicle::dt,FVector(E.x,E.y,E.z+.012),FVector(E.vx,E.vy,E.slope*Along.Size()));
    }
    void Report(int32& Smoke,int32& Spark,int32& Finished,int32& Alive) const
    {
        Smoke=Pools[Tyre].Starts;Spark=Pools[Metal].Starts;Alive=Finished=0;
        for(const auto& P:Pools)
        {
            Finished+=P.Finishes;
            for(const auto& Slot:P.Slots)if(Slot.bLive)++Alive;
        }
    }
};
