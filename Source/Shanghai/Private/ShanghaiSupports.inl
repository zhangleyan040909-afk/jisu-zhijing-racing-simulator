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

// The lower cup is centred on the actual rail spline. A short cut-back
// at the top sinks the return inside the tube, hiding the end of the cup.
void RailSocket(FSurface& Halo,FSurface& Gasket,double Side)
{
    auto AxisAt=[&](double T){
        const auto P=shsim::coachwork::HaloPoint::at(T);
        return FVector(P.x,Side*P.y,P.z);
    };
    auto At=[&](int32 K,int32 J){
        constexpr double Span[]={.014,.021,.036,.046,.052,.059,.064,.067,.070,.077,.082,.084};
        constexpr double Radius[]={.053,.053,.052,.050,.048,.045,.044,.041,.041,.038,.034,.030};
        const double T=Span[K+1],Angle=J*UE_DOUBLE_PI/12.;
        const auto U=(AxisAt(T+.0001)-AxisAt(T-.0001)).GetSafeNormal(1.e-18);
        const auto X=FVector::CrossProduct({0.,1.,0.},U).GetSafeNormal(1.e-18);
        const auto Y=FVector::CrossProduct(U,X);
        return AxisAt(T)+(X*std::sin(Angle)+Y*std::cos(Angle))*Radius[K+1];
    };
    const auto Axis=(AxisAt(.085)-AxisAt(.081)).GetSafeNormal(1.e-18);
    ReturnSkin<11,24>(1.,Halo,Gasket,5,Halo,At,false,Axis);
}

// Flush central pillar. Keep the view past the centre narrower than the
// round post. The upper and lower fillets disappear into their mating parts.
void HaloPillar(FSurface& Halo,FSurface& Gasket)
{
    auto At=[](int32 K,int32 J){
        struct FRow {double X,Z,Chord,Width;};
        constexpr FRow Rows[]={{.202,.614,.048,.041},{.201,.634,.048,.040},
            {.199,.668,.046,.037},{.198,.674,.043,.036},{.198,.677,.040,.033},
            {.197,.680,.039,.032},{.197,.688,.035,.029},{.192,.712,.030,.024},
            {.183,.774,.027,.021},{.171,.848,.027,.020},{.167,.878,.028,.022},
            {.165,.892,.030,.026},{.163,.904,.031,.034},{.163,.919,.027,.039}};
        const auto& P=Rows[K+1];
        const double A=J*UE_DOUBLE_PI/12.;
        return FVector(P.X+P.Chord*std::sin(A),P.Width*std::cos(A)*(1.+.11*std::sin(A)),P.Z);
    };
    ReturnSkin<13,24>(1.,Gasket,Halo,4,Halo,At,true,{0.,0.,1.});
}
