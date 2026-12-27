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
    // Encode lateral distance from the paint's inside edge and local block
    // in centimetre-scale precision. Only the red and white shoulders use it.
    constexpr double shoulderTag=32.;
    inline double kerbWear(double station,int side)
    {
        const double line=shsim::paving::lineFraction(station)*side;
        return shsim::kerbZone(station,side)*(.28+.72*shsim::paving::smooth((line+.3)/.98));
    }
}
