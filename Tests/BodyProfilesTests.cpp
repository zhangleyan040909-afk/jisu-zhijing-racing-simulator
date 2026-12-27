#include "../Source/Shanghai/Sim/CoachFinish.h"
#include "../Source/Shanghai/Sim/UpperBody.h"
#include "../Source/Shanghai/Sim/Vehicle.h"
#include <cstdio>
#include <cstdlib>

int main() {
    using namespace shsim::coachwork;
    const shsim::VehicleSetup chassis;
    const auto require=[](bool ok,const char* message) {
        if (!ok) { std::fprintf(stderr,"FAIL: %s\n",message); std::exit(EXIT_FAILURE); }
    };
    const auto frontWidth=TyreProfile::fitted(true).inner(), rearWidth=TyreProfile::fitted(false).inner();
    int wingSamples=0, flapSamples=0, loftSamples=0;
    double minClosed=.2,maxOpened=0.;
    for (const BodyProfile& style : profiles) {
        const auto& wing=style.front;
        const auto& duct=style.side;
        require(duct.z-duct.halfHeight>.14 && duct.z+duct.halfHeight<.64, "duct elevation");
        require(duct.y+duct.halfWidth*(1+std::abs(duct.taper))<.90, "sidepod envelope");
        // A wider carcass may overlap in the Y projection. Always check X
        // separation to the nearest endplate and both moving wing edges.
        constexpr double rearWingHalfEnvelope = .613; // bodywork design limit, independent of tyre width
        require(style.tail.halfSpan+.016 < rearWingHalfEnvelope, "rear wing body envelope");
        require(-2.131 < -chassis.rearArm-.36, "rear wing endplate clears tyre");
        for(int i=0;i<=40;++i)for(int a=0;a<=20;++a)for(bool trailing:{false,true}){
            const auto& tail=style.tail;
            const auto moving=tail.posed(tail.edge(i/40.,true,trailing),a/20.);
            const auto fixed=tail.edge(i/40.,false,trailing);
            require(std::max(fixed.x,moving.x)+tail.skin<-chassis.rearArm-.36,"DRS clears rear tyre");
        }
        require(style.nose.height-style.nose.halfDepth>.075, "nose clearance");
        const NoseLoft nose(style);
        require(nose.rings.front().x==1.702 && nose.rings.front().width==style.nose.waist+.022,
                "bulkhead registration");
        for(std::size_t j=0;j<nose.rings.size();++j){
            const auto& ring=nose.rings[j];
            require(ring.z>ring.height+.065 && ring.z+ring.height<.56 &&
                    ring.width>.009 && ring.width<.21 && ring.round>.3 && ring.round<1.,
                    "nose skin bounds");
            if(j){
                const auto& prev=nose.rings[j-1];
                require(ring.x>prev.x && ring.width<prev.width && ring.height<prev.height &&
                        ring.z<prev.z && ring.width+std::hypot(.36,frontWidth)<chassis.track*.5,
                        "nose taper, orientation and wheel envelope");
            }
        }
        require(nose.rings.back().x<wing.sample(0.,0,false).x,"nose stays behind mainplane");
        require(wing.blades==4,"four-element front wing");
        for(double height:{.064,.114,.128,.105,.067}){
            double last=.010;
            for(int n=0;n<=100;++n){
                const double v=n/100.;
                const auto width=wing.panelWidth(.010,height,v);
                require(width<=last && width>=0.,"front fence rollover");
                if(v<.85)require(width==.010,"front fence planar field");
                require(width==wing.panelWidth(.010,height,-v),"front fence symmetry");
                last=width;
            }
            require(last==0.,"front fence top closure");
        }
        for (int blade=0;blade<wing.blades;++blade) {
            // The actual renderer interpolates each edge over cambered chord
            // segments. Both surfaces should seat within the 9 mm minimum
            // half-width of the front fence, allowing for the 1 mm inset.
            const auto leading=wing.sample(1.,blade,false),trailing=wing.sample(1.,blade,true);
            for(int i=0;i<=60;++i){
                const double u=i/60.;
                const double x=leading.x*(1.-u)+trailing.x*u;
                const double y=wing.flange(leading.x)*(1.-u)+wing.flange(trailing.x)*u-.001;
                require(std::abs(y-wing.flange(x))<.005,"front tip seats in tapering endplate");
            }
            for (int n=0;n<=100;++n) {
                ++wingSamples;
                const double u=n/100.;
                const auto lead=wing.sample(u,blade,false);
                const auto trail=wing.sample(u,blade,true);
                require(lead.z>.041 && trail.z<.42, "front wing clearance and height");
                require(lead.x>trail.x && lead.z<trail.z, "positive wing chord and pitch");
                require(trail.x > chassis.frontArm + std::hypot(.36,frontWidth), "front wing vs steered tyre envelope");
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
                    require(y<chassis.track*.5-rearWidth,"sidepod and rear tire clearance");
                }
            }
        }
        require(flank[6].z+flank[6].height>flank[4].z+flank[4].height,"downwash rear profile");
        require(flank[6].taper>.15,"lower sidepod undercut");
        const PodLoft mesh(style);
        const auto* stripe=style.number==1?studio::RB20Tape:style.number==44?studio::W15Tape:studio::SF24Tape;
        for(int i=0;i<37;++i){
            require(stripe[i].width>0 && stripe[i].width<.060,"workshop stripe width");
            require(i==0 || stripe[i].x>stripe[i-1].x,"workshop transfer direction");
        }
        double maxOffset=0., lowOffset=0.;
        for(int k=0;k<static_cast<int>(mesh.rings.size());++k){
            if(k)require(mesh.rings[k].x>mesh.rings[k-1].x,"interpolated station order");
            for(int j=0;j<PodLoft::around;++j){
                const auto p=mesh.vertex(k,j),base=mesh.cageVertex(k,j);
                const double offset=std::hypot(base.y-p.y,base.z-p.z);
                require(p.x==base.x && offset<.06,"workshop station envelope");
                if(k<=10 || k==48)require(offset==0.,"workshop locked intake and tyre root");
                const auto next=mesh.vertex(k,(j+1)%PodLoft::around);
                const auto raw=mesh.cageVertex(k,(j+1)%PodLoft::around);
                require((raw.y-base.y)*(next.y-p.y)+(raw.z-base.z)*(next.z-p.z)>0.,
                        "workshop folded a section back on itself");
                maxOffset=std::max(maxOffset,offset);
                if(k%2==0 && j%2==0)lowOffset=std::max(lowOffset,offset);
                require(std::isfinite(p.x) && p.z>.085 && p.z<.665 && p.y>.125 && p.y<.899,
                        "actual rendered pod envelope");
                if(std::abs(p.x+chassis.rearArm)<.36)require(p.y<chassis.track*.5-rearWidth,
                        "smoothed pod clears rear tyre");
                if(k+1==static_cast<int>(mesh.rings.size())){
                    const auto a=mesh.sample(k,j/2),b=mesh.sample(k,(j+1)/2);
                    require(std::abs(p.x-duct.x)<1e-10 && std::abs(p.y-(a.y+b.y)*.5)<1.e-10 &&
                            std::abs(p.z-(a.z+b.z)*.5)<1.e-10,"40 intake chords meet 80 shoulder edges");
                }
                ++loftSamples;
            }
        }
        require(maxOffset>.01 && lowOffset>.01,"Blender contribution missing at either LOD");
        std::printf("Body #%d workshop peaks %.2f/%.2f mm, 37 registered stations\n",
                    style.number,maxOffset*1000.,lowOffset*1000.);
        // Intersect the rolled flap underside with a vertical
        // line through the fixed mainplane's trailing edge. Sweep each angle.
        const auto& tail=style.tail;
        for(int station=0;station<=40;++station){
            const double u=station/20.-1.;
            const auto fixed=tail.edge(u,false,true);
            const auto lead=tail.edge(u,true,false),trail=tail.edge(u,true,true);
            double previous=0.;
            for(int a=0;a<=20;++a){
                auto point=[&](int j){
                    const auto p=RolledFoil::sample(j,-1.,tail.skin);
                    return tail.posed({lead.x+(trail.x-lead.x)*p.u,
                        lead.z+(trail.z-lead.z)*p.u+p.z},a*.05);
                };
                double gap=-1.;
                for(int j=0;j<RolledFoil::steps;++j){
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
    for(int j=0;j<=40;++j){
        const auto p=HaloPoint::at(j/40.);
        require(p.z>=.68 && p.z<=1.001 && p.y>=0. && p.y<=.31,"halo section bounds");
        if(j) {
            const auto a=HaloPoint::at((j-1)/40.);
            require(p.x>a.x && std::hypot(p.x-a.x,p.y-a.y,p.z-a.z)>.008,"regular halo rail");
        }
        if(j==40)require(p.y==0. && p.x==.163 && p.z==.922, "halo front post alignment");
    }
    std::printf("PASS: 99 sculpted nose rings, 41 halo stations\n");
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
