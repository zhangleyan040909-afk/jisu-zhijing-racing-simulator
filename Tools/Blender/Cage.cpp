// The workshop starts at the same rolling rings as the runtime. Never
// reapply a previous workshop pass, even when re-exporting after a rebuild.
#include "Sim/BodyProfiles.h"
#include <iomanip>
#include <fstream>
int main() {
    using namespace shsim::coachwork;
    std::ofstream out(".local/v70/cage.csv");
    out<<std::setprecision(15);
    for (const BodyProfile& body:profiles) {
        const PodLoft pod(body);
        for(int i=0;i<int(pod.rings.size());++i)for(int j=0;j<PodLoft::around;++j){
            auto p=pod.cageVertex(i,j);
            out<<body.number<<','<<p.x<<','<<p.y<<','<<p.z<<'\n';
        }
    }
    return !out.good();
}
