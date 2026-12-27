    // A superellipse section. Taper narrows the bottom of an undercut duct.
    struct FRing
    {
        double X,Y,Z,Width,Height;
        double Round=.72, Taper=0;
        bool bOpenCockpit=false,bFlatPanel=false;
        FVector Point(int32 Index) const
        {
            if (bOpenCockpit)
            {
                const int32 Arc=FMath::Min(Index,40-Index);
                if (Arc>=0 && Arc<static_cast<int32>(std::size(shsim::cockpit::well)))
                {
                    const auto& Cut=shsim::cockpit::well[Arc];
                    return {X,Index>20 ? -Cut.y : Cut.y,Cut.z};
                }
            }
            const double A = UE_DOUBLE_PI*Index/20.;
            const auto Shape = [this](double Value)
            {
                return std::copysign(std::pow(std::abs(Value),Round),Value);
            };
            const double V=Shape(FMath::Cos(A));
            if(bFlatPanel)
            {
                const double Span=shsim::coachwork::FrontWing::panelWidth(Width,Height,V);
                return {X,Y+std::copysign(Span,FMath::Sin(A)),Z+Height*V};
            }
            return {X,Y+Shape(FMath::Sin(A))*Width*(1+Taper*V),Z+Height*V};
        }
    };
