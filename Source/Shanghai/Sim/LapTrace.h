#pragma once
#include "Session.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include <array>

namespace shsim {
// Sample by metre marker, not by frame. Only a complete, forwards, valid lap
// can replace the reference. A ghost and its delta always use the same lap.
struct LapTrace {
    static constexpr int count=1818;
    static constexpr double spacing=3.;
    struct Point { float time=0,offset=0,heading=0; };
    using Line=std::vector<Point>;
    Line best,recording=Line(count);
    int next=0,lap=0;
    double previous=0,delta=0,lastTime=0,loss=0,topSpeed=0;
    int lossTurn=0,locks=0;
    bool known=false,clean=false,locked=false;
    Point last{};
    static Point mix(Point a,Point b,double u) {
        auto f=[u](float x,float y){return float(x+(y-x)*u);};
        return {f(a.time,b.time),f(a.offset,b.offset),f(a.heading,b.heading)};
    }
    void reset() {
        clean=known=locked=false; lap=next=locks=lossTurn=0; topSpeed=previous=delta=loss=lastTime=0; last={};
    }
    bool validRecord() const {
        if(best.size()!=count||best[0].time!=0||best.back().time<30||best.back().time>3600)return false;
        for(int i=0;i<count;++i) {
            const auto& p=best[i];
            if(!std::isfinite(p.time)||!(std::abs(p.offset)<24)||!(std::abs(p.heading)<=3.15))return false;
            if(i&&p.time<=best[i-1].time)return false;
        }
        return true;
    }
    double timeAt(double s) const {
        const double t=std::clamp(s/spacing,0.,double(count-1));
        const int i=(std::min)(count-2,int(t));
        return mix(best[i],best[i+1],t-i).time;
    }
    bool ghost(double t,double& s,Point& pose) const {
        if(best.empty()||t<0||t>=best.back().time)return false;
        auto end=std::upper_bound(best.begin(),best.end(),t,[](double v,const Point& p){return v<p.time;});
        const auto a=end[-1],b=*end;
        const double w=(t-a.time)/(b.time-a.time);
        pose=mix(a,b,w);
        s=(double(end-best.begin()-1)+w)*spacing;
        return true;
    }
    bool update(const Session& run,double s,double offset,double heading,double kph,bool lock) {
        known=false;
        topSpeed=(std::max)(topSpeed,kph);
        if(lock&&!locked)++locks;
        locked=lock;
        if(run.awaitingLine()){clean=false;lap=0;return false;}
        bool saved=false;
        if(lap!=run.lap) {
            if(lap>0&&run.lap==lap+1&&run.lastValid&&clean&&next>=count-10&&run.lastLap>last.time) {
                const Point finish{float(run.lastLap),float(offset),float(heading)};
                while(next<count){
                    recording[next]=mix(last,finish,(next*spacing-previous)/(Session::length-previous));
                    ++next;
                }
                lastTime=run.lastLap;loss=0;lossTurn=0;
                if(!best.empty()){
                    constexpr int gates[]={0,550,790,902,1010,1346,1580,2023,2354,2547,2655,3141,3216,3438,4796,4874,5163,5451};
                    int start=0;
                    for(int turn=1;turn<=16;++turn) {
                        int end=turn==16?count-1:(gates[turn]+gates[turn+1])/6;
                        const double gap=(recording[end].time-recording[start].time)-(best[end].time-best[start].time);
                        if(gap>loss){loss=gap;lossTurn=turn;}
                        start=end;
                    }
                }
                if(best.empty()||run.lastLap<best.back().time) {
                    best.swap(recording);
                    if(validRecord()){recording.resize(count);saved=true;}else best.swap(recording);
                }
            }
            lap=run.lap;clean=s<25.&&run.valid&&!run.outLap;
            next=1;previous=0.;last=recording[0]={0,float(offset),float(heading)};
        }
        if(!run.valid||run.outLap||s<previous-.005||s-previous>30.)clean=false;
        if(!clean)return saved;
        Point current{float(run.lapTime),float(offset),float(heading)};
        while(next<count&&next*spacing<=s&&s>previous){
            recording[next]=mix(last,current,(next*spacing-previous)/(s-previous));++next;
        }
        last=current;previous=s;
        known=!best.empty();
        if(known)delta=run.lapTime-timeAt(s);
        return saved;
    }
};

// Intervals at the most recent common 15 m timing gate. Never infer seconds
// by dividing by the current speed of a stopped or spinning car.
struct RaceGaps {
    struct Crossing {int gate=-999;double time=0;};
    struct Runner {
        std::vector<Crossing> history=std::vector<Crossing>(384);
        double distance=-200,clock=0;
        void push(double s,double t){
            // A long wrong-way run can leave the unwrapped station before the grid.
            int first=(std::max)(0,int(std::floor(distance/15.))+1),last=int(std::floor(s/15.));
            if(clock>0&&s>distance&&s-distance<40.)for(int i=first;i<=last;++i){
                history[i%384]={i,clock+(t-clock)*(i*15.-distance)/(s-distance)};
            }
            distance=s;clock=t;
        }
    };
    std::array<Runner,6> runners;
    double ahead=-1,behind=-1;
    void reset(){for(auto& r:runners){std::fill(r.history.begin(),r.history.end(),Crossing{});r.clock=0;r.distance=-200;}ahead=behind=-1;}
    void compare(){
        ahead=behind=-1;
        const auto& p=runners[0];
        double hi=1.e9,lo=1.e9;
        for(int i=1;i<6;i++) {
            const auto& b=runners[i];
            const double d=b.distance-p.distance;
            int gate=int(std::floor((std::min)(b.distance,p.distance)/15.));
            if(gate<0||std::abs(d)>=Session::length)continue;
            auto a=p.history[gate%384],c=b.history[gate%384];
            const double gap=a.gate==gate&&c.gate==gate?std::abs(a.time-c.time):-1.;
            if(d>=0&&d<hi){hi=d;ahead=gap;}
            if(d<0&&-d<lo){lo=-d;behind=gap;}
        }
    }
};
}
