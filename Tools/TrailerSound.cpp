// Run from the project root. The generated track uses exactly the cockpit
// mixer and its packaged radio calls. No external recordings are needed.
#include "../Source/Shanghai/Sim/Drive.h"
#include "../Source/Shanghai/Sim/RaceSound.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <vector>
#include <string>

namespace {
using shsim::sound::Mixer;
using shsim::sound::rate;
using Bytes = std::vector<std::uint8_t>;

unsigned little(const Bytes& data, std::size_t start, unsigned count) {
    unsigned value = 0;
    for (unsigned i=0; i<count; ++i) value |= unsigned(data[start+i]) << (8*i);
    return value;
}

bool loadCall(Mixer& mixer, int cue) {
    std::ifstream file("Content/Radio/"+std::to_string(cue)+".wav",std::ios::binary);
    Bytes wav((std::istreambuf_iterator<char>(file)),{});
    if (wav.size()<44 || std::memcmp(wav.data(),"RIFF",4) ||
        std::memcmp(wav.data()+8,"WAVE",4)) return false;
    unsigned clock = 0;
    for (std::size_t i=12; i+8<=wav.size();) {
        const std::size_t size = little(wav,i+4,4);
        if (size>wav.size()-i-8) return false;
        if (!std::memcmp(wav.data()+i,"fmt ",4)) {
            if (size<16 || little(wav,i+8,2)!=1 || little(wav,i+10,2)!=1 ||
                little(wav,i+22,2)!=16) return false;
            clock = little(wav,i+12,4);
        } else if (!std::memcmp(wav.data()+i,"data",4)) {
            return mixer.setPcmVoice(cue,wav.data()+i+8,size,clock);
        }
        i+=8+size+(size&1u);
    }
    return false;
}
}

int main() {
    Mixer mixer;
    for (const int cue : {0,9}) {
        if (!loadCall(mixer,cue) || mixer.voice[cue].empty()) {
            std::fprintf(stderr,"Missing or invalid radio clip %d\n",cue);
            return 1;
        }
        std::printf("Cue %d  %.3f seconds\n",cue,double(mixer.voice[cue].size())/rate);
    }
    std::filesystem::create_directories("Builds");
    std::ofstream file("Builds/Trailer.wav",std::ios::binary);
    constexpr int count = 50*rate;
    constexpr int frame = rate/240;
    auto write = [&](unsigned value, int bytes) {
        for (int i=0;i<bytes;++i) file.put(static_cast<char>(value>>(i*8)));
    };
    file.write("RIFF",4); write(36+2*count,4);
    file.write("WAVEfmt ",8); write(16,4);
    write(1,2); write(1,2); write(rate,4); write(2*rate,4);
    write(2,2); write(16,2); file.write("data",4); write(2*count,4);

    shsim::Drive drive;
    drive.reset(3,0);
    std::array<float,frame> audio{};
    float peak=0.f;
    for (int position=0;position<count;position+=frame) {
        if (position<40*rate) {
            const float sec = static_cast<float>(position)/rate;
            mixer.renderIntro(audio.data(),frame,sec<22.f ? sec : (sec<24.f ? 22.f : sec-2.f));
        } else {
            if (position==40*rate) mixer.radio(0);
            if (position==44*rate) { drive.confirmRadio(); mixer.radio(9); }
            if (position>=44*rate+rate/2) drive.tick({1.,0.,0.});
            mixer.roadContact(drive.kerbSound,drive.looseSound);
            mixer.setGear(drive.car.gear);
            mixer.render(audio.data(),frame,static_cast<float>(drive.car.rpm),
                         static_cast<float>(drive.car.speed),static_cast<float>(drive.input.throttle),
                         static_cast<float>(drive.car.slip));
        }
        for (int i=0; i<frame; ++i) {
            const float fade=std::clamp((count-position-i-1)/(.22f*rate),0.f,1.f);
            const float sample = audio[i]*fade;
            peak = (std::max)(peak,std::abs(sample));
            const auto pcm=static_cast<std::int16_t>(std::round(sample*32767.f));
            write(static_cast<std::uint16_t>(pcm),2);
        }
    }
    file.close();
    std::printf("Trailer.wav: 50 s, mono 48 kHz PCM16, peak %.3f, final speed %.1f km/h\n",
        peak,drive.car.speed*3.6);
    return file && peak>.1f && peak<1.f ? 0 : 1;
}
