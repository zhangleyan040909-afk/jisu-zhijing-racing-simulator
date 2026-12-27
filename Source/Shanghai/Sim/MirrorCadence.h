#pragma once
namespace shsim {
struct MirrorCadence {
    double left=-1.,right=-1.;
    struct Due {bool left,right;};
    Due next(double now,int quality) {
        const double period=1./(quality==0?20.:quality==1?30.:45.);
        if(left<0. || now<left || now-left>3.*period) {
            left=now;
            right=now-.5*period;
            return {true,true};
        }
        // When frames are too slow to alternate, refresh both immediately.
        // Restart the phase on a tie, so faster rendering can recover it.
        const bool a=now-left+1.e-6>=period;
        const bool b=now-right+1.e-6>=period;
        if(a)left=now;
        if(b)right=now-(a?.5*period:0.);
        return {a,b};
    }
};
}
