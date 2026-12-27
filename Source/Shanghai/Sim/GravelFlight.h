#pragma once
#include "GravelBed.h"
#include <vector>

namespace shsim {

// Bounded ballistic population. All motion runs at Vehicle::dt, including
// collisions against course grades, moving tyre cylinders and the floor.
// The bed's aggregate resistance is solved separately in GravelBed.
struct GravelFlight {
    struct Grain {
        double x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.,radius=0.;
        double s=0.,d=0.,angle=0.,spin=0.,age=0.,life=0.;
        int tone=0,rebounds=0;
        bool resting=false;
    };
    static constexpr unsigned capacity=224;
    std::vector<Grain> grains;
    std::uint64_t emitted=0,groundHits=0,bodyHits=0,wallHits=0;
    double impact=0.;
private:
    double pending[4]{};
    std::uint32_t seed=951721u;
    unsigned next=0;
    double randUnit(){
        seed=seed*196314165u+907633515u;
        return double(seed>>9)/8388608.;
    }
    static double unit(double x){return std::clamp(x,0.,1.);}
    static void bounce(Grain& p,double nx,double ny,double nz,double restitution,double friction){
        const double vn=p.vx*nx+p.vy*ny+p.vz*nz;
        if(vn>=0.)return;
        const double tx=p.vx-vn*nx,ty=p.vy-vn*ny,tz=p.vz-vn*nz;
        const double vt=std::sqrt(tx*tx+ty*ty+tz*tz);
        const double stick=unit(-friction*(1.+restitution)*vn/(vt+.0001));
        p.vx=tx*(1.-stick)-vn*restitution*nx;
        p.vy=ty*(1.-stick)-vn*restitution*ny;
        p.vz=tz*(1.-stick)-vn*restitution*nz;
        p.spin=p.spin*.62+std::clamp(stick*vt*.23/p.radius,0.,65.);
    }
    void body(Grain& p,const Contact& contact,const Vehicle& car,double x,double y,double c,double sn) {
        const double arm=(p.x-x)*c+(p.y-y)*sn;
        const double side=(p.y-y)*c-(p.x-x)*sn;
        if(std::abs(side)>1.12 || std::abs(arm)>2.31)return;
        const double base=contact.z+arm*contact.forces.uphill+side*contact.forces.riseRight;
        const double floor=base+car.setup.staticFloor-car.body.dive*arm-car.body.lean*side;
        if(arm> -1.51 && arm<1.28 && std::abs(side)<.71 &&
           p.z>floor-p.radius && p.z<floor+.024 && p.vz>0.) {
            p.z=floor-p.radius;
            p.vz*=-.26;
            ++bodyHits;
            impact=(std::max)(impact,unit(std::abs(p.vz)*p.radius*42.));
            return;
        }
        const int i=(arm>0.?0:2)+(side>0.?1:0);
        const double rel=arm-(i<2?car.setup.frontArm:-car.setup.rearArm);
        const double rem=side-car.setup.contactTrack(i<2)*(i%2==0?-.5:.5);
        const double height=p.z-contact.wheelZ[i]-WheelState::radius;
        const double extent=coachwork::TyreProfile::fitted(i<2).halfWidth+p.radius;
        const double outer=WheelState::radius+p.radius;
        if(std::abs(rem)>=extent || rel*rel+height*height>=outer*outer)return;
        const double hyp=(std::max)(.00001,std::hypot(rel,height));
        const bool flank=extent-std::abs(rem)<outer-hyp;
        const double local=flank?0.:rel/hyp,out=flank?std::copysign(1.,rem):0.;
        const double nx=c*local-sn*out,ny=sn*local+c*out,nz=flank?0.:height/hyp;
        const double separation=flank?extent-std::abs(rem):outer-hyp;
        p.x+=nx*separation;p.y+=ny*separation;p.z+=nz*separation;
        const double vx=(car.speed-car.yawRate*side)*c-(car.lateralSpeed+car.yawRate*arm)*sn;
        const double vy=(car.speed-car.yawRate*side)*sn+(car.lateralSpeed+car.yawRate*arm)*c;
        const double relative=(p.vx-vx)*nx+(p.vy-vy)*ny+p.vz*nz;
        if(relative>=0.)return;
        // Restitution against the translating tyre, then a limited tangential
        // belt correction. Rotation only affects the tangent to the crown.
        const double impulse=-1.17*relative;
        p.vx+=nx*impulse;p.vy+=ny*impulse;p.vz+=nz*impulse;
        if(!flank){
            const double slip=(vx-p.vx)*c*nz+(vy-p.vy)*sn*nz+p.vz*local+
                              car.wheels[i].angularSpeed*WheelState::radius;
            const double traction=std::clamp(slip,-.21*impulse,.21*impulse);
            p.vx+=traction*c*nz;p.vy+=traction*sn*nz;p.vz-=traction*local;
        }
        ++bodyHits;
        impact=(std::max)(impact,unit(impulse*p.radius*5.));
    }
    void terrain(Grain& p,const Circuit& track,const GravelBed& bed,double water) {
        // Correct a short tangent extrapolation rather than globally
        // reprojecting hundreds of grains onto the entire course.
        auto line=track.at(p.s);
        double c=std::cos(line.yaw),sn=std::sin(line.yaw);
        const double ds=(p.x-line.x)*c+(p.y-line.y)*sn;
        p.s=profile::station(p.s+ds);
        line=track.at(p.s);c=std::cos(line.yaw);sn=std::sin(line.yaw);
        p.d=(p.y-line.y)*c-(p.x-line.x)*sn;
        const int side=p.d<0.?-1:1;
        const bool trap=hasRunoff(p.s,side);
        if(trap && std::abs(p.d)>19.-p.radius){
            const double dx=std::abs(p.d)-19.+p.radius;
            p.x+=sn*dx*side;p.y-=c*dx*side;p.d=(19.-p.radius)*side;
            if((p.vy*c-p.vx*sn)*side>0.){
                bounce(p,sn*side,-c*side,0.,.38,.31);
                ++wallHits;
            }
        }
        const auto surface=surfaceAt(p.s,p.d);
        const bool loose=trap && std::abs(p.d)>=14.;
        const double floor=surface.z+(loose?bed.height(p.s,p.d):
            std::abs(p.d)<surface.halfWidth?paving::ripple(p.s,p.d):0.);
        if(p.z>floor+p.radius)return;
        p.z=floor+p.radius;
        const double a=surface.grade,b=surface.bank;
        const double inv=1./std::sqrt(1.+a*a+b*b);
        const double nx=(sn*b-c*a)*inv,ny=(-c*b-sn*a)*inv;
        const double into=p.vx*nx+p.vy*ny+p.vz*inv;
        if(into>=0.)return;
        const bool grass=!trap && std::abs(p.d)>10.;
        const double packing=loose?bed.sample(p.s,p.d).packing:0.;
        const double e=(loose?.18+.17*packing:grass?.14:.47)*(1.-.37*water);
        bounce(p,nx,ny,inv,e,loose?.87:grass?.76:.42);
        if(into<-.22){
            ++groundHits;
            ++p.rebounds;
        }
        const double planar=std::hypot(p.vx,p.vy);
        if(planar<.42 && std::abs(into)<.74){
            p.resting=true;
            p.vx=p.vy=p.vz=p.spin=0.;
        }
    }
public:
    void disconnect(){
        grains.clear();next=0;impact=0.;
        for(double& d:pending)d=0.;
    }
    void reset(){
        disconnect();emitted=groundHits=bodyHits=wallHits=0;seed=951721u;
    }
    void release(int wheel,const Contact& contact,const Vehicle& car,double x,double y,
                 double heading,double loose,double shed) {
        if(loose+shed<=0.)return;
        const double wet=car.wheels[wheel].waterFilm;
        const double shear=unit(std::abs(car.wheels[wheel].slipRatio));
        const double speed=std::hypot(car.speed,car.lateralSpeed);
        const double roll=unit(std::abs(car.wheels[wheel].angularSpeed)*WheelState::radius/24.);
        pending[wheel]+=Vehicle::dt*(loose*(63.+41.*shear+22.*roll)+shed*15.)*(1.-.41*wet);
        if(pending[wheel]<1.)return;
        --pending[wheel];
        if(grains.empty())grains.resize(capacity);
        auto& p=grains[next];
        p=Grain{};next=(next+1)%capacity;++emitted;
        const double r=randUnit();
        p.radius=.0045+.014*r*r;
        p.angle=randUnit()*6.283;p.spin=(randUnit()-.5)*72.;
        p.tone=int(randUnit()*3.);
        p.life=1.25+.77*randUnit();
        const double side=wheel%2==0?-1.:1.;
        const double cross=(randUnit()-.5)*.295;
        const double c=std::cos(heading),sn=std::sin(heading);
        p.x=x-sn*cross-c*.075;p.y=y+c*cross-sn*.075;
        p.z=contact.wheelZ[wheel]+p.radius+.004;
        p.s=contact.wheelS[wheel];p.d=contact.wheelOffset[wheel];
        const double impulse=unit(speed/26.)*(1.-.26*r)*(1.-.27*wet);
        const double lateral=(side*(.42+.77*shear)+(randUnit()-.5)*5.3)*impulse;
        const double forward=(.04+randUnit()*(.22+.24*shear))*speed;
        p.vx=c*forward-sn*lateral;p.vy=sn*forward+c*lateral;
        p.vz=(.57+(2.95+1.7*roll)*randUnit())*impulse;
    }
    void advance(const Circuit& track,const GravelBed& bed,const Contact& contact,const Vehicle& car,
                 double x,double y,double yaw,bool moving){
        impact*=.86;
        if(grains.empty())return;
        constexpr double dt=Vehicle::dt;
        const double c=std::cos(yaw),sn=std::sin(yaw);
        bool active=false;
        for(auto& p:grains){
            if(p.age>=p.life)continue;
            p.age+=dt;active=true;
            if(p.resting)continue;
            p.vz-=9.81*dt;
            // Quadratic drag: the mass grows as radius cubed and frontal
            // area as radius squared. Finer chips slow down more quickly.
            const double v=std::sqrt(p.vx*p.vx+p.vy*p.vy+p.vz*p.vz);
            const double decay=1./(1.+dt*.00016*v/p.radius);
            p.vx*=decay;p.vy*=decay;p.vz*=decay;
            p.x+=p.vx*dt;p.y+=p.vy*dt;p.z+=p.vz*dt;
            p.angle+=p.spin*dt;
            if(moving)body(p,contact,car,x,y,c,sn);
            terrain(p,track,bed,contact.forces.wetness);
        }
        if(!active)grains.clear();
    }
};
} // namespace shsim
