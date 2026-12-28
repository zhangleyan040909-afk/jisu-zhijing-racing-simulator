#include "CoachTrim.h"
#include "TyreProfile.h"
#include <cstdio>
#include <cstdlib>
using namespace shsim::coachwork;
static void check(bool ok,const char* message) {
    if(!ok){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}
}
int main() {
    int checks=0;
    for(const auto& style:profiles) {
        const auto mirror=trim::mirror(style.number);
        for(int i=-20;i<=20;++i) {
            const auto r=mirror.point(i/20.);
            check(r.x-r.chord>.183,"bridge outside mirror glass");
            check(r.y>.43 && r.y<.71 && r.z>.728 && r.z<.81,"mirror envelope");
            if(std::abs(i)<10)check(r.z-r.thickness>.771,"slotted mirror bridge");
            if(std::abs(i)==20)check(std::abs(r.y-.569)<.1 && r.z<.74,"curled shoulder lands in shell");
            ++checks;
        }
        const auto tyre=TyreProfile::fitted(true);
        double angle=-1.;
        for(int i=0;i<=trim::Shield::steps;++i) {
            const auto shield=trim::deflector(style.number,double(i)/trim::Shield::steps);
            check(shield.radius-.006>tyre.radius+.01,"radial guard clearance");
            check(.008+shield.inside+.006<0.,"skirt inboard of tyre");
            check(shield.angle>angle && shield.angle<.8,"monotone arch");
            angle=shield.angle;
            ++checks;
        }
        const auto edge=trim::edgeGuide(style.number);
        for(int i=0;i<=100;++i){
            const double t=i*.01,h=4.*t*(1.-t);
            const double x=edge.x+t*edge.leading-.017*h;
            const double y=style.front.flange(x)+.008+edge.span*(.13+.87*h);
            check(x>style.front.sample(1.,3,true).x && x<style.front.sample(1.,0,false).x &&
                y<=1.,"endplate vane stays inside wing envelope");
            const double radius=trim::radius(.511+.353*t);
            const double tip=trim::fairing(style.number,t);
            check(tip>=0. && radius+tip<.05,"halo fairing envelope");
            ++checks;
        }
    }
    std::printf("PASS: %d trim stations across three variants\n",checks);
}
