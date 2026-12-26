#pragma once

#include "raylib.h"
#include "../Source/Shanghai/Sim/RaceSound.h"
#include <string>

// The main thread owns all game state. Raylib consumes copied PCM buffers.
namespace soundfx {
namespace detail {
using shsim::sound::rate;
using shsim::sound::blockSize;
using shsim::sound::tau;

struct Mixer : shsim::sound::Mixer {
    // Preserve raylib's existing WAV conversion and the native preview API.
    void loadVoice() {
        const std::string base = std::string(GetApplicationDirectory()) + "/radio/";
        for (int i = 0; i < 9; ++i) {
            const auto path = base + std::to_string(i) + ".wav";
            if (!FileExists(path.c_str())) continue;
            Wave wav = LoadWave(path.c_str());
            if (!IsWaveValid(wav)) continue;
            WaveFormat(&wav, rate, 32, 1);
            if (IsWaveValid(wav) && wav.sampleSize == 32 && wav.channels == 1) {
                setVoice(i, static_cast<const float*>(wav.data), wav.frameCount);
            }
            UnloadWave(wav);
        }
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
    detail::mixer.radio(cue);
}

inline void update(float rpm, float speedMS, float throttle, float slip, int gear) {
    using namespace detail;
    if (!active) return;
    mixer.setGear(gear);
    std::array<float, blockSize> block;
    for (int n = 0; n < 2 && IsAudioStreamProcessed(stream); ++n) {
        mixer.render(block.data(), blockSize, rpm, speedMS, throttle, slip);
        UpdateAudioStream(stream, block.data(), blockSize);
    }
}
} // namespace soundfx
