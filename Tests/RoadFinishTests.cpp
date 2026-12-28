#include "../Source/Shanghai/Private/ShanghaiRoadFinish.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>

namespace {
void check(bool condition,const char* reason)
{
    if(!condition) {
        std::fprintf(stderr,"Road finish check failed: %s\n",reason);
        std::exit(1);
    }
}
}
int main()
{
    using namespace ShanghaiRoadFinish;
    double previous=0.;
    int count=0;
    for(const auto& a:Areas)
    {
        check(previous<a.start && a.start<a.peak && a.peak<a.tail && a.tail<a.end,"ordered episodes");
        check(transfer(a.start)==0. && transfer(a.end)==0. && transfer(a.peak)==a.strength,"taper");
        check(transfer(a.tail)==a.strength && a.strength>0. && a.strength<=1.,"strength");
        previous=a.end;
        ++count;
    }
    check(count>=9 && transfer(460.)>.8 && transfer(4700.)>.97,"T1 and T14 braking");
    check(transfer(-148.)==0. && transfer(0.)==0. && transfer(3980.)==0.,"grid and back straight");
    double worst=0.;
    int samples=0;
    for(int step:{1,3}) {
        for(int s=0;s<shsim::Circuit::Length;s+=step) {
            const double a=packedPeriod(s,0.), b=packedPeriod(s,step);
            // Exact in binary16 through 90. No transport through the
            // fractional part of a linearly interpolated cycle index.
            check(a>=0. && b<90. && a*16.==std::floor(a*16.) &&
                  b*16.==std::floor(b*16.),"UV3 half precision range");
            for(int k=0;k<=16;++k)
            {
                const double t=k/16., y=a+(b-a)*t;
                const double period=std::floor(y+.015625);
                const double pressure=(y-period)*16./15.;
                const double x=localStation(s,step*t);
                const double station=x+period*cycle;
                check(std::abs(station-s-step*t)<1.e-8,"station wrap");
                check(pressure>=0. && pressure<=1.,"interpolation bounds");
                worst=(std::max)(worst,std::abs(transfer(station)-pressure));
                ++samples;
            }
        }
    }
    check(worst<.038,"braking envelope accuracy");
    int varied=0;
    for(int s=0;s<shsim::Circuit::Length;++s){
        const double left=tyrePeriod(s,0.,-.82),right=tyrePeriod(s,0.,.82);
        if(left!=right)++varied;
        for(double u:{-.82,.82,-3.,3.})for(double d:{0.,1.,3.}){
            const double packed=tyrePeriod(s,d,u),value=brakeDeposit(s+d,u);
            check(std::floor(packed)==std::floor(s/cycle) && packed*16.==std::floor(packed*16.),
                  "wheel deposit cycle or precision");
            check(std::abs((packed-std::floor(packed))*16./15.-value)<.034,
                  "wheel deposit quantization");
            check(value>=0. && value<=1. && (value==0. || transfer(s+d)>0.),"deposit outside zone");
        }
    }
    check(brakeDeposit(4719.,.82)<brakeDeposit(4700.,.82) && varied>250,"brake release and asymmetric sweep");
    std::printf("Brake release: %d m asymmetric wheel pressure\n",varied);
    int ribs=0;
    for(const auto& k:shsim::profile::kerbs)
    {
        check(kerbWear(k.start,k.side)==0. && kerbWear(k.end,k.side)==0.,"kerb ramps");
        for(double s=k.start+6.;s<k.end-6.;s+=.5)
        {
            const double wear=kerbWear(s,k.side);
            check(wear>=.28 && wear<=1.,"paint wear");
            ++ribs;
        }
    }
    check(kerbWear(4795.,1)>.94 && kerbWear(4795.,-1)==0.,"T14 inside kerb");
    check(shoulderTag>27. && shoulderTag+1.1<34.,"nonintersecting UV tag");
    std::printf("PASS road finish: %d braking zones, %d station checks, %.4f peak transfer error, %d rib samples\n",
                count,samples,worst,ribs);
}
