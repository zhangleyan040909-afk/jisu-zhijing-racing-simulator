#pragma once

#include "raylib.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

// All controls, file I/O and synthesis run on the preview's main thread.
// Raylib consumes copied PCM buffers. No game state crosses an audio callback.
namespace soundfx {
namespace detail {
constexpr int rate = 48000;
constexpr int blockSize = 2048;
constexpr float tau = 6.28318530718f;

struct Mixer {
    float engineRpm = 4100, throttle = 0, speed = 0, slide = 0;
    float crank = 0, whistle = 0, skid = 0, wind = 0, rumble = 0;
    float shift = 0, duck = 1, squelch = 0;
    int lastGear = 1, cue = -1, cursor = 0;
    std::uint32_t random = 0xf412fa67u;
    std::array<std::vector<float>, 9> voice{};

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

    // Preload/convert SAPI WAVs before the stream starts. Missing calls retain
    // their press/release chirps. Band-limit and compress the speech for radio.
    void loadVoice() {
        const std::string base = std::string(GetApplicationDirectory()) + "/radio/";
        for (int i = 0; i < 9; ++i) {
            const auto path = base + std::to_string(i) + ".wav";
            if (!FileExists(path.c_str())) continue;
            Wave wav = LoadWave(path.c_str());
            if (!IsWaveValid(wav)) continue;
            WaveFormat(&wav, rate, 32, 1);
            if (IsWaveValid(wav) && wav.sampleSize == 32 && wav.channels == 1) {
                float low = 0, high = 0, peak = 0.02f;
                const auto* samples = static_cast<const float*>(wav.data);
                auto& clip = voice[i];
                clip.resize(wav.frameCount);
                for (unsigned int n = 0; n < wav.frameCount; ++n) {
                    low += 0.036f * (samples[n] - low);
                    high += 0.35f * (samples[n] - low - high);
                    clip[n] = high;
                    peak = (std::max)(peak, std::abs(high));
                }
                for (auto& v : clip) v = 0.46f * std::tanh(v * 3.4f / peak);
                while (!clip.empty() && std::abs(clip.back()) < 0.001f) clip.pop_back();
            }
            UnloadWave(wav);
        }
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
            const int n = t < chirp ? t : t - release;
            const float frequency = t < chirp ? 1310.0f : 910.0f;
            const float env = std::sin(0.5f * tau * n / chirp);
            out += 0.092f * env * env * std::sin(tau * frequency * n / rate);
        }
        if (cursor >= release + chirp) cue = -1;
        return out;
    }

    float sample(float targetRpm, float speedMS, float gas, float slip) {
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
        const float motor = 0.36f * std::sin(crank) + 0.52f * std::sin(3 * crank)
                          + 0.27f * std::sin(6 * crank + 0.8f)
                          + 0.15f * std::sin(9 * crank + 0.4f) + 0.12f * white;
        const float exhaust = motor * (0.102f + 0.142f * throttle) * (1 - 0.88f * shift);
        const float drivetrain = 0.019f * throttle * std::sin(whistle)
                               + shift * (0.105f * white + 0.45f * rumble);
        shift *= 0.9992f;
        const float road = speed * (0.0019f * wind + 0.0034f * rumble);
        const float tyres = slide * std::clamp(speed / 7.0f, 0.0f, 1.0f)
                          * (0.094f * std::sin(skid) + 0.083f * white + 0.19f * wind);
        duck += ((cue >= 0 ? 0.31f : 1.0f) - duck) * (cue >= 0 ? 0.0022f : 0.00015f);
        const float mixed = (exhaust + drivetrain + road + tyres) * duck + comms(white);
        return 0.85f * std::tanh(mixed);
    }
};

inline Mixer mixer{};
inline AudioStream stream{};
inline bool active = false, ownsDevice = false, muted = false;
} // namespace detail

inline void stop() {
    using namespace detail;
    if (active) {
        StopAudioStream(stream);
        UnloadAudioStream(stream);
        active = false;
    }
    if (ownsDevice) CloseAudioDevice();
    ownsDevice = false;
    stream = {};
    mixer = Mixer{};
}

inline bool start() {
    using namespace detail;
    if (active) return true;
    if (!IsAudioDeviceReady()) {
        InitAudioDevice();
        if (!IsAudioDeviceReady()) return false;
        ownsDevice = true;
    }
    SetAudioStreamBufferSizeDefault(blockSize);
    stream = LoadAudioStream(rate, 32, 1);
    if (!IsAudioStreamValid(stream)) {
        stop();
        return false;
    }
    mixer.loadVoice();
    active = true;
    SetAudioStreamVolume(stream, muted ? 0.0f : 1.0f);
    PlayAudioStream(stream);
    return true;
}

inline void setMuted(bool value) {
    detail::muted = value;
    if (detail::active) SetAudioStreamVolume(detail::stream, value ? 0.0f : 1.0f);
}

inline void radio(int cue) {
    if (!detail::active || cue < 0 || cue >= 9) return;
    detail::mixer.cue = cue;
    detail::mixer.cursor = 0;
}

inline void update(float rpm, float speedMS, float throttle, float slip, int gear) {
    using namespace detail;
    if (!active) return;
    if (gear != mixer.lastGear) mixer.shift = 1;
    mixer.lastGear = gear;
    rpm = std::clamp(rpm, 0.0f, 16000.0f);
    speedMS = std::clamp(speedMS, 0.0f, 125.0f);
    throttle = std::clamp(throttle, 0.0f, 1.0f);
    slip = std::clamp(slip, 0.0f, 1.0f);
    std::array<float, blockSize> block;
    for (int n = 0; n < 2 && IsAudioStreamProcessed(stream); ++n) {
        for (auto& pcm : block) pcm = mixer.sample(rpm, speedMS, throttle, slip);
        UpdateAudioStream(stream, block.data(), blockSize);
    }
}
} // namespace soundfx
