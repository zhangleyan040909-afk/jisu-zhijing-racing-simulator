#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace shsim::exposure {
#include "AntingSkyData.inl"

// Values in authored linear space. Bake only diffuse visibility and
// a low-order reflection estimate, never the direct sun or a cast shadow.
struct Return {
    float shelter=0.f,reflected=0.f;
    float gain()const{return 1.f-.34f*shelter+.43f*reflected;}
};
inline int unpack(char c){return c<='9'?c-'0':c-'a'+10;}
template<int Width,std::size_t Height>
inline Return sample(const char* const (&table)[Height],double u,double v){
    if(u<0. || u>=Width-1 || v<0. || v>=double(Height-1))return {};
    const int i=int(u),j=int(v);
    Return r;
    for(int b=0;b<2;++b)for(int a=0;a<2;++a){
        const char* node=table[j+b]+2*(i+a);
        const float w=float((a?u-i:1.-u+i)*(b?v-j:1.-v+j));
        r.shelter+=w*float(unpack(node[0]))/15.f;
        r.reflected+=w*float(unpack(node[1]))/46.f;
    }
    return r;
}
inline Return lawn(double x,double y){return sample<313>(park,(624.+x)*.25,(496.+y)*.25);}
inline Return gallery(double x,double y){
    return y<0.?sample<417>(stand,x+208.,y+26.):sample<417>(pit,x+208.,y-14.);
}
}
