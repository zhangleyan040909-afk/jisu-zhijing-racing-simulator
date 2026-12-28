#pragma once
#include "Sim/Vehicle.h"

// Optional Win64 wheel. Device ownership is scoped to a single local pawn.
class FShanghaiWheel
{
public:
    FShanghaiWheel() = default;
    FShanghaiWheel(const FShanghaiWheel&) = delete;
    FShanghaiWheel& operator=(const FShanghaiWheel&) = delete;
    ~FShanghaiWheel();
    void Open(bool bForce, int GasAxis, int BrakeAxis);
    shsim::DriverInput Poll(double Trail);
    int Inversion=0;
    double DeadZone=0.;
    bool bPreview=false;
    void Suspend();
    void Close();
    bool Ready() const { return State!=nullptr; }
private:
    struct FState;
    FState* State=nullptr;
};
