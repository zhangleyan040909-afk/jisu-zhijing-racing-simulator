#include "AntingSky.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace shsim::exposure;

template<std::size_t N>
int check(const char* const (&grid)[N],int width){
    int occupied=0;
    for(auto row:grid){
        assert(int(std::strlen(row))==2*width);
        for(int x=0;x<width;++x){
            const int a=unpack(row[2*x]),b=unpack(row[2*x+1]);
            assert(a>=0 && a<=15 && b>=0 && b<=15);
            if(a>0)++occupied;
        }
    }
    return occupied;
}
int main(){
    const int green=check(park,313),seats=check(stand,417),lounges=check(pit,417);
    assert(green>5000 && seats>3000 && lounges>3000);
    const auto front=gallery(-30.,-16.1),suite=gallery(-38.,19.38);
    assert(front.gain()>.64 && front.gain()<.998 && suite.gain()<.98);
    assert(lawn(1300.,0.).gain()==1.f && gallery(-400.,9.).gain()==1.f);
    for(int i=-600;i<600;i+=4){
        const auto a=lawn(i-.00001,-34.),b=lawn(i+.00001,-34.);
        assert(std::abs(a.gain()-b.gain())<.0001f);
    }
    std::printf("PASS sky masks %d %d %d, diffuse factors %.3f %.3f\n",green,seats,lounges,front.gain(),suite.gain());
}
