// A tapered carbon sleeve around a fixed line between two hard points.
// Keep the setup, kinematics and ends of the link untouched. Flare the
// socket into the end fitting through a short recessed sealing band.
void SculptLink(FSurface& Carbon,FSurface& Seal,FVector Root,FVector End,
                double Chord,double Height)
{
    const auto Axis=(End-Root).GetSafeNormal(1.e-18);
    const auto Z=FVector::CrossProduct(Axis,{1.,0.,0.}).GetSafeNormal(1.e-18);
    const auto X=FVector::CrossProduct(Z,Axis);
    auto At=[&](int32 K,int32 J)
    {
        struct FStation {double Span,Width,Depth;};
        constexpr FStation Stations[]={
            {-.01,1.19,1.26},{0.,1.19,1.26},{.16,1.13,1.18},{.43,1.,1.},
            {.77,.88,.91},{.867,.81,.94},{.914,.76,1.09},{.934,.715,1.11},
            {.942,.704,1.06},{.956,.727,1.14},{1.,.690,1.16}
        };
        const auto& V=Stations[K+1];
        const double Angle=J*UE_DOUBLE_PI/8.,C=std::sin(Angle);
        // Full leading edge, thin trailing edge. Reduce the asymmetry
        // at the knuckle to leave a thicker closed mounting section.
        const double Asymmetry=.48-.34*V.Span*V.Span;
        return Root+(End-Root)*V.Span+X*(Chord*V.Width*C)
            +Z*(Height*V.Depth*std::cos(Angle)*(1.+Asymmetry*C));
    };
    ReturnSkin<10,16>(1.,Carbon,Seal,6,Seal,At,true,Axis);
}

// The root ring is registered to the active lens gasket. Changing the
// housing does not alter the rear-view image plane or camera transform.
void SculptMirror(FSurface& Shell,FSurface& Accent,FSurface& Carbon,FSurface& Dark,
                  const FPod& Pod,double Side)
{
    const bool Blue=Pod.number==1,Silver=Pod.number==44;
    const double Length=Blue?.133:Silver?.118:.128;
    const double Sweep=Blue?-.006:Silver?.004:-.002;
    auto At=[&](int32 K,int32 J)
    {
        struct FStation { double T,Width,Height,Power; };
        constexpr FStation Stations[]={
            {-.025,.103,.043,1.},{0.,.103,.043,1.},{.060,.105,.044,.92},
            {.244,.106,.043,.73},{.412,.103,.040,.64},{.601,.095,.035,.64},
            {.775,.082,.028,.69},{.883,.067,.021,.73},{.950,.049,.014,.78},
            {.984,.031,.008,.88},{1.,.012,.003,1.}
        };
        const auto& V=Stations[K+1];
        auto Power=[&](double P){return std::copysign(std::pow(std::abs(P),V.Power),P);};
        const double Angle=UE_DOUBLE_PI*J/24.;
        return FVector(.191+Length*V.T,Side*(.569+Sweep*V.T+V.Width*Power(std::sin(Angle))),
                       .727-(Silver?.009:.005)*V.T+V.Height*Power(std::cos(Angle)));
    };
    ReturnSkin<10,48>(Side,Shell,Accent,7,Accent,At,false);
    // The upright enters the local pod by 9 mm, rather than hanging
    // at a fixed RB20 position after changing to a different chassis.
    const auto Foot=PodAt(Pod,6.88,.24,Side,-.009);
    SculptLink(Carbon,Dark,{.071,Side*.291,.600},{.238,Side*.505,.713},.023,.009);
    SculptLink(Carbon,Dark,Foot,{.240,Side*.596,.702},.016,.006);
}
