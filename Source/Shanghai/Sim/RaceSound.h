#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

// Main-thread, mono 48 kHz synthesizer. No renderer, audio backend or asset paths.
namespace shsim::sound {
constexpr int rate = 48000;
constexpr int blockSize = 2048;
constexpr float tau = 6.28318530718f;

struct Mixer {
    // DSP state belongs to one car. Retain phase and envelopes across buffer fills.
    float engineRpm = 4100, throttle = 0, speed = 0, slide = 0;
    float crank = 0, whistle = 0, skid = 0, wind = 0, rumble = 0;
    int profile=0;
    float overrun=0, mesh=0, turbine=0, surge=0;
    float shift = 0, duck = 1, squelch = 0;
    float kerbTarget = 0, looseTarget = 0, kerb = 0, loose = 0, ribPhase = 0, stone = 0;
    int lastGear = 1, cue = -1, cursor = 0;
    std::uint32_t random = 0xf412fa67u;
    std::array<std::vector<float>, 18> voice{};
    float fan = 0, air = 0, tools = 0, room = 0, electronics = 0;
    double introTime = 0;
    float serviceTime = -1;

    // Local ambience, electrical test, starter motor and engine catch.
    // The picture supplies the absolute time, so a menu hold never retriggers
    // a one-shot sound. Keep oscillator phases running while the picture waits.
    void renderIntro(float* pcm, int count, float seconds) {
        const float t0 = std::clamp(seconds,0.f,38.f);
        if (std::abs(introTime-t0) > .12f || t0 == 22.f) introTime = t0;
        for (int n=0; n<count; ++n) {
            const float t = static_cast<float>(introTime);
            introTime += 1./rate;
            const float white = noise();
            air += .14f*(white-air);
            room += .012f*(white-room);
            const float bay = std::clamp((t-8.f)/10.f,0.f,1.f);
            const float level = std::clamp(t*.45f,0.f,1.f);
            advance(fan, 48.f+2.f*air);
            float ambience = (.092f-.045f*bay)*air + .143f*room
                + bay*(.011f*std::sin(fan) + .008f*std::sin(fan*4.f));
            const float relay = t - 31.f;
            if (relay >= 0.f && relay < .44f) {
                advance(electronics, relay < .2f ? 1260.f : 1580.f);
                const float edge = std::fmod(relay,.22f);
                const float chirp = std::clamp((.14f-edge)*36.f,0.f,1.f);
                ambience += .045f*chirp*std::sin(electronics)
                          + .17f*white*std::exp(-edge*145.f);
            }
            const float start = t - 34.f;
            if (start >= 0.f) {
                const float starter = std::clamp(1.f-(start-.37f)*6.f,0.f,1.f);
                advance(tools, 382.f+210.f*std::clamp(start,0.f,1.f)+38.f*air);
                ambience += starter*(.06f*std::sin(tools)+.048f*white+.12f*room);
                const float ignition = std::clamp((start-.32f)*10.f,0.f,1.f);
                const float blip = ignition * std::exp(-4.f*(start-.32f));
                ambience += ignition*sample(4100.f+5400.f*blip,0.f,.75f*blip,0.f);
            }
            pcm[n] = std::clamp(ambience*level,-.93f,.93f);
        }
    }

    float noise() {
        random ^= random << 13;
        random ^= random >> 17;
        random ^= random << 5;
        return static_cast<float>(random >> 8) / 8388608.0f - 1.0f;
    }

    static void advance(float& phase, float frequency) {
        phase += frequency * (tau / rate);
        if (phase >= tau) phase -= tau;
    }

    void setVoice(int index, const float* samples, std::size_t frames) {
        if (index < 0 || index >= static_cast<int>(voice.size()) || !samples) return;
        auto& clip = voice[index];
        clip.resize(frames);
        float low = 0, high = 0, peak = 0.02f;
        for (std::size_t n = 0; n < frames; ++n) {
            low += 0.036f * (samples[n] - low);
            high += 0.35f * (samples[n] - low - high);
            clip[n] = high;
            peak = (std::max)(peak, std::abs(high));
        }
        for (auto& v : clip) v = 0.46f * std::tanh(v * 3.4f / peak);
        while (!clip.empty() && std::abs(clip.back()) < 0.001f) clip.pop_back();
    }

    // SAPI writes short mono PCM16 streams, commonly at 22050 Hz. Do this
    // conversion only at startup. Do not assume the WAV payload is aligned.
    bool setPcmVoice(int index, const std::uint8_t* bytes, std::size_t byteCount,
                     std::uint32_t sampleRate) {
        if (index < 0 || index >= static_cast<int>(voice.size()) || !bytes ||
            sampleRate < 8000 || sampleRate > 96000 || byteCount < 2 ||
            byteCount % 2 != 0 || byteCount > 2 * sampleRate * 12) return false;
        const std::size_t frames = byteCount / 2;
        const auto count = static_cast<std::size_t>(
            static_cast<std::uint64_t>(frames) * rate / sampleRate);
        if (count == 0) return false;
        std::vector<float> mono(count);
        auto read = [bytes](std::size_t k) {
            const int pcm = bytes[2*k] | (int(bytes[2*k+1]) << 8);
            return static_cast<float>(pcm < 32768 ? pcm : pcm - 65536) / 32768.0f;
        };
        for (std::size_t n = 0; n < count; ++n) {
            const std::uint64_t position = static_cast<std::uint64_t>(n) * sampleRate;
            const std::size_t left = static_cast<std::size_t>(position / rate);
            const float mix = static_cast<float>(position % rate) / rate;
            const float a = read(left), b = read((std::min)(left + 1, frames - 1));
            mono[n] = a + (b - a) * mix;
        }
        setVoice(index, mono.data(), count);
        return true;
    }

    void radio(int index) {
        if (index < 0 || index >= static_cast<int>(voice.size())) return;
        cue = index;
        cursor = 0;
    }

    void setGear(int gear) {
        if (gear != lastGear) shift = 1;
        if(gear<lastGear && speed>6.f) overrun=1.f;
        lastGear = gear;
    }

    void render(float* pcm, int count, float rpm, float speedMS, float gas, float slip) {
        rpm = std::clamp(rpm, 0.0f, 16000.0f);
        speedMS = std::clamp(speedMS, 0.0f, 125.0f);
        gas = std::clamp(gas, 0.0f, 1.0f);
        slip = std::clamp(slip, 0.0f, 1.0f);
        for (int n = 0; n < count; ++n) pcm[n] = sample(rpm, speedMS, gas, slip);
    }

    float comms(float white) {
        if (cue < 0) return 0;
        constexpr int chirp = rate / 16;
        const auto& clip = voice[cue];
        const int startSpeech = chirp + rate / 45;
        const int release = startSpeech + static_cast<int>(clip.size()) + rate / 14;
        const int t = cursor++;
        float out = 0.011f * (white - squelch);
        squelch += 0.24f * (white - squelch);
        if (t >= startSpeech && t < startSpeech + static_cast<int>(clip.size())) {
            out += clip[t - startSpeech];
        } else if (t < chirp || t >= release) {
            const float n = static_cast<float>(t < chirp ? t : t - release);
            const float frequency = t < chirp ? 1310.0f : 910.0f;
            const float env = std::sin(0.5f * tau * n / chirp);
            out += 0.092f * env * env * std::sin(tau * frequency * n / rate);
        }
        if (cursor >= release + chirp) cue = -1;
        return out;
    }

    void roadContact(double kerbLevel, double looseLevel) {
        kerbTarget = static_cast<float>(std::clamp(kerbLevel,0.,1.));
        looseTarget = static_cast<float>(std::clamp(looseLevel,0.,1.));
    }

    float sample(float targetRpm, float speedMS, float gas, float slip, float* headset=nullptr) {
        engineRpm += (targetRpm - engineRpm) * 0.0012f;
        throttle += (gas - throttle) * 0.0009f;
        speed += (speedMS - speed) * 0.0006f;
        slide += (slip - slide) * 0.0013f;
        const float white = noise();
        wind += 0.065f * (white - wind);
        rumble += 0.013f * (white - rumble);

        // A four-stroke V6 fires three times per revolution. Keep the crank
        // phase continuous during shifts and mask the torque cut with a burst.
        advance(crank, (engineRpm / 60.0f) * (1.0f + 0.015f * rumble));
        advance(whistle, 825.0f + 0.202f * engineRpm + 90.0f * throttle);
        advance(skid, 1130.0f + 2.5f * speed + 210.0f * wind);
        // Original family of engine voices. Vary the harmonic balance and
        // transients without detuning the firing order or physics tachometer.
        const float response=profile==1?.00032f:(profile==2?.00011f:.00022f);
        surge+=response*(throttle-surge);
        advance(turbine,1550.f+surge*2200.f+.075f*engineRpm);
        advance(mesh,engineRpm*(.115f+.006f*lastGear));
        const float edge=profile==1?.31f:(profile==2?.86f:.61f);
        const float combustion=(.18f-edge*.12f)*std::sin(crank)+
            edge*(.19f*std::sin(12.f*crank+.7f)+.134f*std::sin(15.f*crank));
        const float lift=overrun*(.19f*std::sin(3.f*crank)+.43f*rumble+
            (white>.88f?.36f:0.f)*(profile==2?1.f:.65f));
        overrun*=.99953f;
        const float spool=(.017f+.017f*(1.f-edge))*surge*std::sin(turbine)
            +.013f*std::clamp(speed*.028f,0.f,1.f)*std::sin(mesh);
        const float motor = combustion + 0.36f * std::sin(crank) + 0.52f * std::sin(3 * crank)
                          + 0.27f * std::sin(6 * crank + 0.8f)
                          + 0.15f * std::sin(9 * crank + 0.4f) + 0.12f * white;
        const float exhaust = motor * (0.102f + 0.142f * throttle) * (1 - 0.88f * shift);
        const float drivetrain = 0.019f * throttle * std::sin(whistle)
                               + shift * (0.105f * white + 0.45f * rumble);
        shift *= 0.9992f;
        const float road = speed * (0.0019f * wind + 0.0034f * rumble);
        // Authoring value: 36 cm between ribs. A short filtered transient
        // adds grit to the loose surface, without restarting engine phase.
        kerb += (kerbTarget-kerb)*.003f;
        loose += (looseTarget-loose)*.002f;
        advance(ribPhase,speed/.36f);
        stone = white > .989f ? white : stone*.974f;
        const float rattle = std::clamp(speed/15.f,0.f,1.f) * (
            kerb*(.113f*std::sin(ribPhase)+.043f*std::sin(2*ribPhase)+.18f*rumble)
            + loose*(.42f*wind + .14f*stone*(white-wind)));
        const float tyres = slide * std::clamp(speed / 7.0f, 0.0f, 1.0f)
                          * (0.094f * std::sin(skid) + 0.083f * white + 0.19f * wind);
        duck += ((cue >= 0 ? 0.31f : 1.0f) - duck) * (cue >= 0 ? 0.0022f : 0.00015f);
        float impact = 0;
        if (serviceTime >= 0.f && serviceTime < 2.5f) {
            // Four pneumatic wheel guns loosen, then tighten in a second burst.
            for (float at : {.12f,.19f,.30f,.36f,1.50f,1.62f,1.70f,1.79f}) {
                const float elapsed = serviceTime-at;
                if (elapsed>=0.f && elapsed<.23f) {
                    const float pulse = std::fmod(elapsed,.026f);
                    impact += (.118f*white+.09f*std::sin(elapsed*4900.f))*
                              (.28f+.72f*std::exp(-pulse*220.f));
                }
            }
            serviceTime += 1.f/rate;
        }
        const float mixed = (exhaust + drivetrain + road + tyres + rattle + lift + spool) * duck + impact;
        const float call=comms(white);
        if(headset){*headset=call;return mixed;}
        return 0.85f * std::tanh(mixed+call);
    }
};

} // namespace shsim::sound
