#pragma once

#include "CoreMinimal.h"
#include "Sim/Vehicle.h"

class APlayerController;
namespace shsim { struct Drive; }

struct FShanghaiKeys
{
    shsim::DriverInput Demand{};
    bool Confirm = false, Pit = false, Tyre = false, Limiter = false;
    bool Camera = false, Recover = false, Accept = false;
    bool Left = false, Right = false, Back = false;
    bool Up = false, Down = false, Pause = false;
};

// One instance per local pawn. DirectInput is isolated in the .cpp and only
// acquires a driving controller while the game owns the foreground window.
struct FShanghaiInput
{
    FShanghaiInput() = default;
    ~FShanghaiInput();
    FShanghaiInput(const FShanghaiInput&) = delete;
    FShanghaiInput& operator=(const FShanghaiInput&) = delete;
    FShanghaiKeys Poll(APlayerController* PC);
    void Feedback(APlayerController* PC, const shsim::Drive& Drive, float DeltaSeconds);
    void Stop(APlayerController* PC);
    bool HasWheel() const;
private:
    struct FWheel;
    FWheel* Wheel = nullptr;
    float FeedbackTime = 0.f;
    uint64 RumbleHandle = 0;
};
