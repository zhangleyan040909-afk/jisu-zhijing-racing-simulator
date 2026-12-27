#include "../Source/Shanghai/Sim/Drive.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace shsim;
void check(bool pass, const char* message) {
    if (pass) return;
    std::fprintf(stderr,"FAIL: %s\n",message);
    std::exit(1);
}

double braking(double gradient) {
    GroundForces ground;
    ground.uphill = gradient;
    Vehicle car;
    car.speed = 40;
    for (int i=0; i<2000 && car.speed>.05; ++i) car.step({0,1,0},1.,ground);
    check(car.speed <= .05,"did not stop");
    return car.x;
}

void contactWidth() {
    const VehicleSetup chassis;
    check(std::abs(chassis.contactTrack(true)-1.61)<1.e-9 &&
          std::abs(chassis.contactTrack(false)-1.544)<1.e-9,"visual and contact track match");
    for(double half:{.1525,.2025}){
        double previous=0.;
        for(int step=-50;step<=270;++step){
            const TreadFootprint tread{8.+step*.005,half};
            const double coverage=tread.beyond(8.);
            check(coverage>=previous && coverage<=1. && coverage-previous<.025,
                  "continuous across road edge");
            previous=coverage;
            double integral=0.;
            for(int j=0;j<1000;++j){
                const double x=(j+.5)*.002-1.;
                const double t=std::clamp((tread.centre+tread.half*x-8.)/1.10,0.,1.);
                integral+=.002*.75*(1.-x*x)*4.*t*(1.-t);
            }
            check(std::abs(tread.kerbHeightFactor(8.,1.)-integral)<1.e-6,
                  "pressure-weighted relief agrees with numerical integration");
        }
        check(TreadFootprint{8.,half}.beyond(8.)==.5,"half on each surface");
    }
    Drive d;
    d.reset();
    double last=1.;
    for(int step=-25;step<=25;++step) {
        d.place(4200.,8.2-d.car.setup.track*.5+step*.01,30.);
        const auto contact=contactAt(d.track,d.car);
        const double mu=contact.forces.friction[1];
        check(mu<=last+1.e-9 && last-mu<.041 && contact.forces.friction[0]==1.,
              "shoulder to grass progressively loads one side");
        if(step==0){
            std::printf("shoulder edge FR %.4f RR %.4f rolling loss %.4f\n",
                mu,contact.forces.friction[3],contact.forces.resistance);
            check(std::abs(mu-.715)<.03 && contact.forces.resistance>.15 &&
                  contact.forces.resistance<.24,"split surface weight");
        }
        last=mu;
    }
    check(last==.47,"fully on grass");
}
}

int main() {
    using namespace shsim;
    contactWidth();
    Drive d;
    d.reset();
    double minZ=0, maxZ=0, minSlope=0, maxSlope=0;
    for (int i=0; i<54510; ++i) {
        const double s = i*.1;
        const auto p = surfaceAt(s);
        const auto a = surfaceAt(s-.01), b = surfaceAt(s+.01);
        check(std::abs((b.z-a.z)/.02-p.grade)<.00002,"gradient discontinuity");
        check(std::abs(p.z-surfaceAt(s-2*Circuit::Length).z)<1.e-10,"height wrap");
        check(std::abs(d.track.at(s+Circuit::Length).station-s)<1.e-8,"station wrap");
        check(p.halfWidth>=7.-1.e-10 && p.halfWidth<=8.2+1.e-10,"width");
        check(std::abs(p.bank)<=.066,"camber range");
        if(s<=240 || s>=5050)
            check(surfaceAt(s,14.).z==0 && p.bank==0 && p.halfWidth==8.,"pit must stay flat");
        minZ=(std::min)(minZ,p.z);
        maxZ=(std::max)(maxZ,p.z);
        minSlope=(std::min)(minSlope,p.grade);
        maxSlope=(std::max)(maxSlope,p.grade);
    }
    check(std::abs(maxZ-minZ-7.4)<1.e-8 && maxZ==surfaceAt(750).z && minZ==surfaceAt(4280).z,"elevation anchors");
    check(std::abs(minSlope+.08)<1.e-9 && std::abs(maxSlope-.03)<1.e-9,"peak gradients");
    check(surfaceAt(550).bank<0 && surfaceAt(902).bank>0 && surfaceAt(3438).bank<0,"bank direction");
    const auto apex = surfaceAt(560);
    const auto kerb = surfaceAt(560,apex.halfWidth+.55);
    check(std::abs(kerb.z-apex.z-apex.bank*(apex.halfWidth+.55)-.04)<1.e-9,"kerb height");
    d.place(560,apex.halfWidth-.25,20);
    const auto patch=contactAt(d.track,d.car);
    check(patch.onKerb>.8 && patch.loose==0.,"kerb sound signal");
    check(patch.forces.friction[0]==1. && patch.forces.friction[2]==1. &&
          patch.forces.friction[1]<.85 && patch.forces.friction[3]<.85,"kerb-side wheels only");
    d.place(4200,7.15); // Whole tread on the shoulder, clear of the grass edge.
    const auto shoulder = contactAt(d.track,d.car);
    check(shoulder.forces.friction[1]==.96 && shoulder.forces.friction[0]==1.,"flat paved shoulder");
    d.place(4200,10.);
    const auto grass = contactAt(d.track,d.car);
    check(grass.forces.resistance>.7 && grass.forces.friction[3]<.5,"grass");
    d.place(4730,-11.);
    const auto runoff = contactAt(d.track,d.car);
    check(runoff.forces.friction[0]==.78 && runoff.forces.resistance<.1,"painted runoff");
    d.place(4730,-16.);
    const auto gravel = contactAt(d.track,d.car);
    check(gravel.forces.resistance>1. && gravel.forces.friction[2]<.45 && gravel.loose==1.,"gravel");
    d.place(228.6,11.);
    check(contactAt(d.track,d.car).forces.resistance==0.,"pit exit pavement");
    d.place(690);
    const auto hill=contactAt(d.track,d.car);
    check(hill.pitch>0 && hill.roll>0 && hill.forces.uphill>.029,"support plane");
    d.car.yaw+=3.141592653589793;
    const auto reverse=contactAt(d.track,d.car);
    check(reverse.forces.uphill<-.029 && reverse.forces.riseRight>0.,"yaw transformation");
    // Move continuously to the narrow part so a jump can't invalidate the lap first.
    for (int i=1; i<=10620; ++i)
        d.run.step(.25*i,0.,60.,surfaceAt(.25*i).halfWidth);
    check(d.run.valid,"lap valid before narrow section");
    d.place(2655,7.35,15);
    d.tick({1.,0.,0.});
    check(!d.run.valid && d.road.offset<8.,"narrow section track limits");
    d.reset(2);
    const auto pit=contactAt(d.track,d.car);
    check(pit.z==0 && pit.roll==0 && pit.pitch==0 && pit.forces.resistance==0,"pit rolling surface");
    const double uphill=braking(maxSlope),flat=braking(0),downhill=braking(minSlope);
    check(uphill<flat && flat<downhill,"braking order");
    std::printf("PASS: 54,510 samples, relief %.2fm, grade %.1f..%.1f%%, 40 m/s brake uphill %.2f flat %.2f downhill %.2f m\n",
                maxZ-minZ,100*minSlope,100*maxSlope,uphill,flat,downhill);
}
