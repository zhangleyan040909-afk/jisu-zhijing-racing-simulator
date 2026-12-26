#include "Misc/AutomationTest.h"
#include "Sim/Drive.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShanghaiDriveTest, "Shanghai.Simulation.FixedStepAndPit",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShanghaiDriveTest::RunTest(const FString& Parameters)
{
    shsim::Drive Slow, Fast;
    Slow.reset();
    Fast.reset();
    for (int32 I=0; I<150; ++I) Slow.advance(1./30.,{1.,0.,0.});
    for (int32 I=0; I<600; ++I) Fast.advance(1./120.,{1.,0.,0.});
    TestTrue(TEXT("Standing start advances"), Slow.road.s>70 && Slow.run.valid);
    TestTrue(TEXT("Physics is independent of render rate"),
        Slow.car.x==Fast.car.x && Slow.run.clock==5 && Fast.run.clock==5);

    Slow.reset(2);
    TestTrue(TEXT("Pit practice primes service"), Slow.run.inPit() && Slow.run.requested && Slow.limiter);
    for (int32 I=0; I<3600 && Slow.road.s<5334; ++I) Slow.tick({1.,0.,0.});
    for (int32 I=0; I<1500; ++I) Slow.tick({0.,1.,0.});
    TestEqual(TEXT("A single stop"), Slow.run.stops, 1);
    TestEqual(TEXT("Softs fitted"), Slow.run.compound, 0);
    TestFalse(TEXT("Respected the speed limit"), Slow.run.speeding);
    Slow.place(690);
    const auto Grade = shsim::contactAt(Slow.track,Slow.car);
    TestTrue(TEXT("Climb and right bank into Turn 2"), Grade.pitch>0 && Grade.roll>0);
    TestTrue(TEXT("T2 to back straight elevation change"),
        FMath::IsNearlyEqual(shsim::surfaceAt(790).z-shsim::surfaceAt(4280).z,7.4,1.e-7));
    return !HasAnyErrors();
}
#endif
