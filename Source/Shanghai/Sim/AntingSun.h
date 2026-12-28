#pragma once
#include <algorithm>
#include <cmath>

namespace shsim::anting {
// Apparent solar time and declination approximation from NOAA GML,
// https://gml.noaa.gov/grad/solcalc/solareqns.PDF . No atmospheric
// refraction or live weather. East-positive longitude, UTC+8, March 15.
// Longitude, latitude and rotation from the GroundSurvey.py track fit.
struct Ray {double pitch,yaw;};
inline Ray solar(double hours,int day=74){
    constexpr double rad=3.14159265358979323846/180.;
    constexpr double lat=31.3376329*rad,lon=121.22231941;
    constexpr double localX=166.707944667116*rad; // from east toward south
    const double a=360.*rad/365.*(day-1.+(hours-12.)/24.);
    const double eq=229.18*(.000075+.001868*std::cos(a)-.032077*std::sin(a)
                            -.014615*std::cos(2.*a)-.040849*std::sin(2.*a));
    const double dec=.006918-.399912*std::cos(a)+.070257*std::sin(a)
                    -.006758*std::cos(2.*a)+.000907*std::sin(2.*a)
                    -.002697*std::cos(3.*a)+.00148*std::sin(3.*a);
    const double ha=rad*((hours-12.)*15.+lon-120.+eq*.25);
    const double east=-std::cos(dec)*std::sin(ha);
    const double south=std::sin(lat)*std::cos(dec)*std::cos(ha)-std::cos(lat)*std::sin(dec);
    const double up=std::cos(lat)*std::cos(dec)*std::cos(ha)+std::sin(lat)*std::sin(dec);
    const double heading=std::atan2(-south,-east)-localX;
    return {-std::atan2(up,std::hypot(east,south))/rad,std::remainder(heading/rad,360.)};
}
inline Ray preset(int i){
    constexpr double hour[]={14.5,7.75,16.+55./60.};
    return solar(hour[std::clamp(i,0,2)]);
}
}
