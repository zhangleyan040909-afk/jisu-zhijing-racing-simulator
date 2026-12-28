#pragma once

#include "../Sim/Pavement.h"

// Static visual history. These are estimates of accumulated running, not grip
// multipliers or telemetry. Current-session skid marks remain independent.
namespace ShanghaiRoadFinish
{
    struct BrakingArea { double start, peak, tail, end, strength; };
    inline constexpr BrakingArea Areas[] = {
        {380.,452.,488.,553.,.82}, {686.,729.,757.,803.,.51},
        {837.,883.,907.,966.,.42}, {1422.,1508.,1546.,1585.,.94},
        {1943.,1979.,2012.,2066.,.32}, {2440.,2489.,2516.,2554.,.53},
        {2972.,3044.,3097.,3149.,.84}, {4573.,4674.,4755.,4802.,1.},
        {5066.,5118.,5142.,5181.,.68}
    };
    inline double transfer(double station)
    {
        const double s=shsim::profile::station(station);
        for(const auto& a:Areas)
        {
            if(s<a.start) break;
            if(s<a.end)
                return a.strength*shsim::paving::smooth((s-a.start)/(a.peak-a.start))
                    *shsim::paving::smooth((a.end-s)/(a.end-a.tail));
        }
        return 0.;
    }

    // Half floats retain sixteenths throughout the 90 cycle indices.
    // Both endpoints of the quad use its starting index. The low bits
    // interpolate separately from the wrapped station in UV3.x.
    constexpr double cycle=shsim::Circuit::Length/90.;
    inline double localStation(double start,double delta)
    {
        // A rounded quotient can be exactly 30 or 60 at 1817/3634 m
        // while fmod still returns a full cycle. Use one common quotient.
        return start-std::floor(start/cycle)*cycle+delta;
    }
    inline double packedPeriod(double start,double delta)
    {
        return std::floor(start/cycle)+std::floor(15.*transfer(start+delta)+.5)/16.;
    }
    // Encode measured-in-metres variation at the actual asphalt vertices,
    // independently for each tyre. Never displace the drainage or grip UVs.
    // One wheel takes more of the initial brake deposit. The loaded wheel
    // then retains the darker line further into the corner. T14 has a second
    // short application as the track falls into the right-hand hairpin.
    inline double brakeDeposit(double station,double lateral)
    {
        const double s=shsim::profile::station(station);
        const double load=transfer(s);
        if(load<=0.)return 0.;
        const double u=std::clamp(lateral/.85,-1.,1.);
        const double sweep=shsim::paving::lineFraction(s+25.)-shsim::paving::lineFraction(s);
        const double outside=std::clamp(-sweep*1.69,-1.,1.)*u;
        const double chatter=.095*std::sin(.217*s+1.9*u)+.037*std::sin(.513*s-.8*u);
        const double release=1.-shsim::paving::smooth(std::abs(s-4719.)/14.);
        return std::clamp(load*(.843+.193*outside+chatter)-release*(.214+.128*u),0.,1.);
    }
    inline double tyrePeriod(double start,double delta,double lateral)
    {
        return std::floor(start/cycle)+std::floor(15.*brakeDeposit(start+delta,lateral)+.5)/16.;
    }
    // Encode lateral distance from the paint's inside edge and local block
    // in centimetre-scale precision. Only the red and white shoulders use it.
    constexpr double shoulderTag=32.;
    inline double kerbWear(double station,int side)
    {
        const double line=shsim::paving::lineFraction(station)*side;
        return shsim::kerbZone(station,side)*(.28+.72*shsim::paving::smooth((line+.3)/.98));
    }
}
