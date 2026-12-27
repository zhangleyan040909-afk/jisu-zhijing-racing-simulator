#include "Circuit.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <random>

namespace shsim {
struct CircuitProjectionAudit {
    static Projection linear(const Circuit& c,double x,double y) {
        const Circuit::V query{x,y};
        std::size_t index=0;
        double best=(c.points[0]-query).dot(c.points[0]-query);
        for(std::size_t i=1;i<c.points.size();++i) {
            const auto r=c.points[i]-query;
            if(r.dot(r)<best){index=i;best=r.dot(r);}
        }
        return c.refine(query,index,best);
    }
};
}
int main() {
    using namespace shsim;
    const Circuit track;
    std::vector<TrackPoint> query;
    std::mt19937 gen(130);
    std::uniform_real_distribution<double> broad(-2700.,2700.);
    for(int i=0;i<1817;++i) {
        const auto p=track.at(i*3.),q=track.at(i*3.+3.);
        query.push_back({(p.x+q.x)*.5,(p.y+q.y)*.5,0.});
        for(double off:{-35.,-12.,-5.5,0.,5.5,12.,35.}) {
            const auto t=track.at(3.*i+.001*broad(gen));
            query.push_back({t.x-off*std::sin(t.yaw),t.y+off*std::cos(t.yaw),0.});
        }
        query.push_back({broad(gen),broad(gen),0.});
    }
    std::vector<Projection> ref;
    const auto start=std::chrono::steady_clock::now();
    for(const auto& p:query)ref.push_back(CircuitProjectionAudit::linear(track,p.x,p.y));
    const auto mid=std::chrono::steady_clock::now();
    for(std::size_t i=0;i<ref.size();++i) {
        const auto fast=track.project(query[i].x,query[i].y);
        if(fast.s!=ref[i].s || fast.offset!=ref[i].offset){
            std::fprintf(stderr,"projection mismatch %zu at %f %f\n",i,query[i].x,query[i].y);
            return EXIT_FAILURE;
        }
    }
    const auto end=std::chrono::steady_clock::now();
    using Ms=std::chrono::duration<double,std::milli>;
    std::printf("PASS: %zu exact projections. Linear %.3f ms, indexed %.3f ms\n",
                query.size(),Ms(mid-start).count(),Ms(end-mid).count());
}
