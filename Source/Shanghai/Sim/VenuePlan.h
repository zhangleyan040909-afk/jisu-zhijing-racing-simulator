#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace shsim {
// Blender site export. Explicit little-endian fields, no packed ABI structs.
// The signed millimetre conversion keeps kerb paint and paving courses apart.
class VenuePlan {
    struct Footprint {
        float x,y,ux,uy,a,b;
        bool blocks(double X,double Y,double radius) const {
            const double dx=X-x,dy=Y-y;
            if(b<0.)return dx*dx+dy*dy<(a+radius)*(a+radius);
            return std::abs(dx*ux+dy*uy)<a+radius && std::abs(dy*ux-dx*uy)<b+radius;
        }
    };
    std::vector<Footprint> zones;
    static std::uint32_t word(const std::uint8_t* p) {
        return p[0] | (std::uint32_t(p[1])<<8) | (std::uint32_t(p[2])<<16) | (std::uint32_t(p[3])<<24);
    }
    static float readFloat(const std::uint8_t* p) {
        float v;
        auto bits=word(p);
        std::memcpy(&v,&bits,sizeof(v));
        return v;
    }
public:
    struct Corner { double x,y,z; };
    bool reserved(double x,double y,double radius) const {
        for(const auto& item:zones)if(item.blocks(x,y,radius))return true;
        return false;
    }
    // b == -1 describes a circular courtyard. A -2 circle reserves the
    // crown of a street tree and supplies its planting centre as well.
    template<class Emit> int forTrees(Emit emit) const {
        int count=0;
        for(const auto& z:zones)if(z.b==-2.f)emit(double(z.x),double(z.y),double(z.a),count++);
        return count;
    }
    std::size_t zoneCount() const {return zones.size();}
    template<class Emit> bool read(const std::uint8_t* data,std::size_t bytes,Emit emit){
        zones.clear();
        if(bytes<12 || !data || std::memcmp(data,"SIC9",4))return false;
        const auto facets=word(data+4),count=word(data+8);
        if(!facets || !count || count>2700 || facets>105000 || bytes!=12+count*24+facets*31)return false;
        auto p=data+12;
        std::vector<Footprint> next;
        next.reserve(count);
        for(std::uint32_t i=0;i<count;++i,p+=24){
            const Footprint rect{readFloat(p),readFloat(p+4),readFloat(p+8),readFloat(p+12),readFloat(p+16),readFloat(p+20)};
            if(!(std::abs(rect.x)<2500 && std::abs(rect.y)<2500 && rect.a>0. && rect.a<300.
                && (rect.b==-1. || (rect.b==-2. && rect.a>=1. && rect.a<=8.) || (rect.b>0. && rect.b<300.))
                && std::abs(rect.ux*rect.ux+rect.uy*rect.uy-1.)<.0001))return false;
            next.push_back(rect);
        }
        // Validate the entire stream before any render batch receives a face.
        for(std::uint32_t i=0;i<facets;++i){
            const auto face=p+i*31;
            if(face[0]>=12)return false;
            for(int j=0;j<3;++j){
                const auto v=face+1+j*10;
                if(std::abs(double(std::int32_t(word(v))))>2500000. ||
                   std::abs(double(std::int32_t(word(v+4))))>2500000.)return false;
            }
        }
        next.swap(zones);
        for(std::uint32_t i=0;i<facets;++i){
            const auto slot=*p++;
            Corner corners[3];
            for(auto& c:corners){
                c={std::int32_t(word(p))*.001,std::int32_t(word(p+4))*.001,
                   std::int16_t(p[8] | (p[9]<<8))*.002};
                p+=10;
            }
            emit(slot,corners);
        }
        return true;
    }
};
}
