// Offline listening example. Hold speed and engine state steady to isolate tyre noise.
// Run from the repo root after compiling with a C++17 compiler.
#include "../Source/Shanghai/Sim/Drive.h"
#include "../Source/Shanghai/Sim/RaceSound.h"
#include <cstdio>
#include <cstdint>

int main() {
    using namespace shsim;
    using namespace shsim::sound;
    Drive drive;
    Mixer mix;
    constexpr int seconds = 3, step = 480;
    constexpr std::uint32_t count = seconds*3*rate;
    std::FILE* file=std::fopen("Builds/Shanghai-Surfaces.wav","wb");
    if (!file) return 1;
    auto put = [&](std::uint32_t n, int bytes=4) {
        for (int b=0;b<bytes;++b) std::fputc(static_cast<int>((n>>(8*b))&255),file);
    };
    std::fputs("RIFF",file); put(36+count*2); std::fputs("WAVEfmt ",file);
    put(16); put(1,2); put(1,2); put(rate); put(rate*2); put(2,2); put(16,2);
    std::fputs("data",file); put(count*2);
    for (int section=0;section<3;++section) {
        if (section==0) drive.place(400);
        if (section==1) drive.place(560,surfaceAt(560).halfWidth-.25);
        if (section==2) drive.place(4730,-16.);
        const auto patch=contactAt(drive.track,drive.car);
        mix.roadContact(patch.onKerb,patch.loose);
        for (int i=0;i<rate*seconds;i+=step) {
            float samples[step];
            mix.render(samples,step,7800,36,.3f,0);
            for (int j=0;j<step;++j) {
                const int t=i+j;
                const double envelope=std::clamp((std::min)(t,rate*seconds-1-t)/(rate*.08),0.,1.);
                put(static_cast<std::uint16_t>(static_cast<std::int16_t>(samples[j]*envelope*32767)),2);
            }
        }
    }
    const bool failed = std::ferror(file)!=0;
    return (std::fclose(file)!=0 || failed) ? 1 : 0;
}
