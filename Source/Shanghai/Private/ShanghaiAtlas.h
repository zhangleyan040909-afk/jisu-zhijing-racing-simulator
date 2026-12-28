#pragma once
#include "CoreMinimal.h"
#include "Sim/BankViews.h"

namespace ShanghaiAtlas {
struct FView {const TCHAR* Name;FVector Eye,Target;float Fov;};
inline FVector point(shsim::views::Location P){return FVector(P.x,P.y,P.z);}
inline const FView Views[]={
    {TEXT("Lawn"),{461.,64.,1.78},{505.,69.,.84},57.f},
    {TEXT("Island"),{61.,117.,2.1},{101.,203.,1.8},59.f},
    {TEXT("Runoff"),point(shsim::views::bank),{413.,-15.,1.64},62.f},
    {TEXT("FarBank"),{210.,-225.,2.86},{140.,-152.,1.84},60.f},
    {TEXT("Park"),point(shsim::views::park),{144.,497.,1.55},63.f},
    {TEXT("Stand"),{-63.,-4.5,6.},{-32.,-23.,9.},54.f},
    {TEXT("Boxes"),{-51.,6.4,5.3},{-8.,34.,7.7},55.f},
    {TEXT("Suite"),{-42.,14.8,9.9},{-37.,19.6,9.46},52.f},
    {TEXT("Friends"),{-31.52,-14.53,3.04},{-29.,-15.98,3.04},45.f},
    {TEXT("PitWalk"),{-36.55,17.05,1.57},{-35.75,25.3,1.67},72.f},
    {TEXT("GridSun"),{-58.,1.1,1.53},{24.,2.,2.62},76.f},
    {TEXT("Apron"),{-41.,13.,2.54},{-29.,24.,5.4},61.f},
    {TEXT("Marsh"),{514.,-76.,3.05},{460.,-130.,.82},66.f},
    {TEXT("Gallery"),{-29.,-10.,3.52},{-39.,-16.61,3.02},59.f},
    {TEXT("ServiceRow"),{-36.,9.91,2.09},{-35.25,22.,2.39},87.f},
    {TEXT("TyreBench"),{-42.61,17.52,1.407},{-42.41,23.08,1.616},76.f},
    {TEXT("WingBench"),{-28.99,17.45,1.555},{-28.62,23.68,1.46},79.f}};

static_assert(UE_ARRAY_COUNT(Views)==17);
}
