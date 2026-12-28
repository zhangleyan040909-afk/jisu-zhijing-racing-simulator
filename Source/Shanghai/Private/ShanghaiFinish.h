#pragma once
#include "Sim/CoachFinish.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace ShanghaiFinish
{
    // One set of material instances per model, shared by both rival seats.
    // Update only on build or a quantized change in water film.
    inline void Apply(UProceduralMeshComponent* Part,int32 Team,float Water,bool bFlap=false)
    {
        using EFinish=shsim::coachwork::FinishKind;
        auto Set=[&](int32 Slot,EFinish Kind)
        {
            if (auto* Mat=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(Slot)))
            {
                const auto Layer=shsim::coachwork::Lacquer::sample(Team,Kind,Water);
                Mat->SetScalarParameterValue(TEXT("RainFilm"),Water);
                Mat->SetScalarParameterValue(TEXT("Coat"),Layer.coat);
                Mat->SetScalarParameterValue(TEXT("Polish"),Layer.roughness);
            }
        };
        Set(0,EFinish::paint);
        Set(1,EFinish::carbon);
        Set(2,EFinish::paint);
        if (bFlap) Set(3,EFinish::ink);
        else
        {
            Set(3,EFinish::alloy);
            Set(7,EFinish::carbon);
            Set(9,EFinish::paint);
            Set(10,EFinish::ink);
            Set(12,EFinish::ink);
            if(Part->GetNumSections()>19)
            {
                Set(18,EFinish::paint);
                Set(19,EFinish::ink);
            }
        }
    }
}
