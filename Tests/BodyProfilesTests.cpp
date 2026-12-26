#include "../Source/Shanghai/Sim/BodyProfiles.h"
#include "../Source/Shanghai/Sim/Vehicle.h"
#include <cstdio>
#include <cstdlib>

int main() {
    using namespace shsim::coachwork;
    const shsim::VehicleSetup chassis;
    const auto require=[](bool ok,const char* message) {
        if (!ok) { std::fprintf(stderr,"FAIL: %s\n",message); std::exit(EXIT_FAILURE); }
    };
    int wingSamples=0, flapSamples=0, loftSamples=0;
    double minClosed=.2,maxOpened=0.;
    for (const BodyProfile& style : profiles) {
        const auto& wing=style.front;
        const auto& duct=style.side;
        require(duct.z-duct.halfHeight>.14 && duct.z+duct.halfHeight<.64, "duct elevation");
        require(duct.y+duct.halfWidth*(1+std::abs(duct.taper))<.90, "sidepod envelope");
        require(style.tail.halfSpan+.016 < chassis.track*.5-.192, "rear wing vs rear tyre");
        require(style.nose.height-style.nose.halfDepth>.075, "nose clearance");
        require(wing.blades==4,"four-element front wing");
        for (int blade=0;blade<wing.blades;++blade) {
            for (int n=0;n<=100;++n) {
                ++wingSamples;
                const double u=n/100.;
                const auto lead=wing.sample(u,blade,false);
                const auto trail=wing.sample(u,blade,true);
                require(lead.z>.041 && trail.z<.42, "front wing clearance and height");
                require(lead.x>trail.x && lead.z<trail.z, "positive wing chord and pitch");
                require(trail.x > chassis.frontArm + std::hypot(.36,.153), "front wing vs steered tyre envelope");
                if (blade) require(lead.z>wing.sample(u,blade-1,true).z, "blade separation");
            }
        }
        const auto flank=pod(style);
        require(flank.back().x==duct.x && flank.back().width==duct.halfWidth,"intake closes the flank");
        for (std::size_t i=0;i<flank.size();++i) {
            const auto& ring=flank[i];
            if (i) require(ring.x>flank[i-1].x,"ordered sidepod loft");
            require(ring.height>.02 && ring.width>.05 && ring.roundness>.35,"nonzero smooth ring");
            require(ring.z-ring.height>.085 && ring.z+ring.height<.665,"sidepod height bounds");
            for (int j=0;j<40;++j) {
                const double theta=j*3.141592653589793/20.;
                const auto power=[&](double a) { return std::copysign(std::pow(std::abs(a),ring.roundness),a); };
                const double y=ring.y+power(std::sin(theta))*ring.width*(1+ring.taper*power(std::cos(theta)));
                require(y>.125 && y<.881,"radiator envelope");
                if (std::abs(ring.x+chassis.rearArm)<.36) {
                    require(y<chassis.track*.5-.192,"sidepod and rear tire clearance");
                }
            }
        }
        require(flank[6].z+flank[6].height>flank[4].z+flank[4].height,"downwash rear profile");
        require(flank[6].taper>.15,"lower sidepod undercut");
        const PodLoft mesh(style);
        for(int k=0;k<static_cast<int>(mesh.rings.size());++k){
            if(k)require(mesh.rings[k].x>mesh.rings[k-1].x,"interpolated station order");
            for(int j=0;j<40;++j){
                const auto p=mesh.sample(k,j);
                require(std::isfinite(p.x) && p.z>.085 && p.z<.665 && p.y>.125 && p.y<.899,
                        "actual rendered pod envelope");
                if(std::abs(p.x+chassis.rearArm)<.36)require(p.y<chassis.track*.5-.192,
                        "smoothed pod clears rear tyre");
                if(k==24)require(std::abs(p.x-duct.x)<1e-10,"intake registration");
                ++loftSamples;
            }
        }
        // Intersect the actual six-segment flap underside with a vertical
        // line through the fixed mainplane's trailing edge. Sweep each angle.
        const auto& tail=style.tail;
        for(int station=0;station<=40;++station){
            const double u=station/20.-1.;
            const auto fixed=tail.edge(u,false,true);
            const auto lead=tail.edge(u,true,false),trail=tail.edge(u,true,true);
            double previous=0.;
            for(int a=0;a<=20;++a){
                auto point=[&](int j){
                    const double t=double(j)/tail.chordSteps;
                    return tail.posed({lead.x+(trail.x-lead.x)*t,
                        lead.z+(trail.z-lead.z)*t+tail.loft(t,-1.,tail.skin)},a*.05);
                };
                double gap=-1.;
                for(int j=0;j<tail.chordSteps;++j){
                    const auto p=point(j),q=point(j+1);
                    require(p.x>q.x,"flap chord after rotation");
                    if(p.x>=fixed.x && q.x<=fixed.x)
                        gap=q.z+(p.z-q.z)*(fixed.x-q.x)/(p.x-q.x)-fixed.z-tail.skin*.15;
                }
                require(gap>previous && gap>.009 && gap<=.085,"monotonic flap clearance");
                if(a==0)minClosed=std::min(gap,minClosed);
                if(a==20){
                    require(gap>.070,"open slot");
                    maxOpened=std::max(gap,maxOpened);
                }
                previous=gap;
                ++flapSamples;
            }
        }
    }
    for(bool front:{true,false}){
        const auto pack=brakes(front);
        require(pack.discRadius+pack.caliperExtra<pack.barrel,"radial caliper clearance");
        require(std::abs(pack.center)+pack.shoeDepth<pack.outer-.022,"axial caliper clearance");
        require(pack.bore<pack.discRadius && pack.halfDepth<pack.shoeDepth,"rotor bounds");
    }
    for(int hz:{30,60,120,240}){
        double a=0.;
        for(int i=0;i<hz/10;++i)a=flapTravel(a,1./hz,true);
        require(std::abs(a-5./9.)<1.e-9,"frame rate invariant flap animation");
        require(flapTravel(a,.1,true)==1. && flapTravel(1.,.07,false)==0. &&
                flapTravel(a,-.5,true)==0.,"actuator limits and restart");
    }
    for (int i=0;i<3;++i) {
        const auto& a=profiles[i];
        const auto& b=profiles[(i+1)%3];
        require(a.vents!=b.vents && a.number!=b.number,"wheel disc ports and numbers");
        require(std::abs(a.side.x-b.side.x)>.04 && std::abs(a.tail.bowl-b.tail.bowl)>.01,
                "distinct sidepod and rear silhouette");
    }
    require(profiles[0].frontPickup<.4 && profiles[0].rearPickup>.4,"RB pull front push rear");
    require(profiles[1].frontPickup>.4 && profiles[1].rearPickup>.4,"W15 push front and rear");
    require(profiles[2].frontPickup>.4 && profiles[2].rearPickup<.4,"SF push front pull rear");
    require(profiles[0].side.halfHeight<profiles[1].side.halfHeight &&
            profiles[2].nose.halfWidth>profiles[1].nose.halfWidth*2,"profiles follow visual references");
    std::printf("PASS: 3 bodies, %d wing checks, 1080 flank samples, inlet, wheel and rod layouts\n",wingSamples);
    std::printf("PASS: %d loft samples and %d DRS samples; vertical gaps %.2f to %.2f mm, brake envelopes\n",
                loftSamples,flapSamples,minClosed*1000.,maxOpened*1000.);
}
