#include "../Source/Shanghai/Sim/RaceSound.h"
#include <cstdio>
#include <cstdlib>

namespace {
using shsim::sound::Mixer;
using shsim::sound::rate;

void check(bool ok, const char* name) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", name);
        std::exit(EXIT_FAILURE);
    }
}

double energy(Mixer& m, float rpm, float speed, float throttle, float slip) {
    std::array<float, 480> block{};
    double power = 0;
    for (int i = 0; i < 100; ++i) {
        m.render(block.data(), static_cast<int>(block.size()), rpm, speed, throttle, slip);
        for (float sample : block) {
            check(std::isfinite(sample) && std::abs(sample) <= .85f, "PCM range");
            power += sample * sample;
        }
    }
    return std::sqrt(power / rate);
}
}

int main() {
    Mixer opening;
    double levels[4]={};
    const float marks[]={22.f,31.f,34.f,36.f};
    for (int m=0;m<4;++m) {
        std::array<float,4800> audio{};
        opening.renderIntro(audio.data(),static_cast<int>(audio.size()),marks[m]);
        for (float sample:audio) {
            check(std::isfinite(sample) && std::abs(sample)<=.93f,"intro range");
            levels[m]+=sample*sample;
        }
    }
    check(levels[0]>0. && levels[1]>levels[0] && levels[2]>levels[0] &&
          levels[3]>levels[0],"ambience, self-test, starter and idle");
    // Dwelling in the car selector must never start the ignition early.
    std::array<float, 512> held{};
    for (int i=0; i<1200; ++i)
        opening.renderIntro(held.data(),static_cast<int>(held.size()),22.f);
    check(opening.introTime>=22. && opening.introTime<22.02, "hold garage audio at selection");
    Mixer service, parked;
    service.serviceTime=0;
    check(energy(service,4100,0,0,0) > energy(parked,4100,0,0,0),"wheel guns");
    std::puts("PASS: introduction sound and tyre service");
    Mixer idle, power, fast, slide;
    const double a = energy(idle, 4100, 0, 0, 0);
    const double b = energy(power, 11700, 0, 1, 0);
    const double c = energy(fast, 11700, 80, 1, 0);
    const double d = energy(slide, 11700, 80, 1, 1);
    check(a > .01 && b > 1.5*a, "idle and load");
    check(c > b && d > c, "wind and tyre energy");

    Mixer smooth, curb, stones, parking;
    parking.roadContact(1.,1.);
    check(energy(parking,4100,0,0,0)==a,"no terrain sound when stationary");
    curb.roadContact(1.,0.);
    stones.roadContact(0.,1.);
    const double asphalt = energy(smooth,7800,36,.3f,0);
    const double ribs = energy(curb,7800,36,.3f,0);
    const double gravel = energy(stones,7800,36,.3f,0);
    check(ribs>asphalt*1.1 && gravel>asphalt*1.1 && std::abs(ribs-gravel)>.0001,
          "audible kerbs and gravel at speed");
    std::printf("PASS: surface sound RMS asphalt %.4f, kerb %.4f, gravel %.4f\n",asphalt,ribs,gravel);

    Mixer continuous, split;
    std::array<float, 2048> full{}, parts{};
    continuous.setGear(3);
    split.setGear(3);
    continuous.render(full.data(), 2048, 8200, 40, .8f, .3f);
    for (int offset=0; offset<2048; offset+=512)
        split.render(parts.data()+offset, 512, 8200, 40, .8f, .3f);
    check(full == parts && split.shift < .3f, "phase continuity across buffer sizes");

    Mixer radio;
    radio.radio(42);
    check(radio.cue == -1, "invalid cue ignored");
    radio.radio(1);
    float peak = 0;
    for (int i=0; i<rate/16; ++i)
        peak = (std::max)(peak, std::abs(radio.comms(0)));
    check(peak > .08f, "missing clip still has a transmit chirp");
    energy(radio, 5000, 0, 0, 0);
    check(radio.cue == -1 && radio.duck > .98f, "radio releases mix");

    // Simulate a 22050 Hz signed PCM WAV payload, deliberately unaligned.
    std::vector<std::uint8_t> bytes(1+2*22050);
    for (int i=0; i<22050; ++i) {
        const auto value = static_cast<std::uint16_t>(i%36 < 18 ? -12400 : 12400);
        bytes[2*i+1] = static_cast<std::uint8_t>(value);
        bytes[2*i+2] = static_cast<std::uint8_t>(value >> 8);
    }
    check(!radio.setPcmVoice(2, nullptr, 0, 22050), "missing payload");
    check(!radio.setPcmVoice(2, bytes.data(), bytes.size(), 22050), "odd payload");
    check(!radio.setPcmVoice(2, bytes.data(), 2, 0), "invalid clock");
    check(radio.setPcmVoice(2, bytes.data()+1, bytes.size()-1, 22050), "PCM conversion");
    check(radio.voice[2].size() > 47990 && radio.voice[2].size() <= 48000, "resampled duration");
    check(radio.setPcmVoice(9, bytes.data()+1, bytes.size()-1, 22050), "driver reply");
    radio.radio(9);
    energy(radio, 4100, 0, 0, 0);
    check(radio.cue == 9 && radio.duck < .33f, "driver reply ducks idling engine");
    energy(radio, 4100, 0, 0, 0);
    check(radio.cue == -1 && radio.duck > .98f, "driver reply releases");
    radio.radio(2);
    energy(radio, 10000, 60, .8f, .4f);
    check(radio.cue == 2 && radio.duck < .33f, "voice ducks engine");
    energy(radio, 10000, 60, .8f, .4f);
    check(radio.cue == -1 && radio.duck > .98f, "speech and release complete");
    std::printf("PASS: sound RMS idle %.4f, load %.4f, speed %.4f, skid %.4f; PCM and radio OK\n", a,b,c,d);
}
