#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>
#include "VehicleAcoustics.h"

// Main-thread 48 kHz synthesizer. No renderer, audio backend or asset paths.
namespace shsim::sound {
constexpr int rate = 48000;
constexpr int blockSize = 2048;
constexpr float tau = 6.28318530718f;

struct Mixer {
    // DSP state belongs to one car. Retain phase and envelopes across buffer fills.
    float engineRpm = 4100, throttle = 0, speed = 0, slide = 0;
    float crank = 0, whistle = 0, skid = 0, wind = 0, rumble = 0;
    int profile=0;
    GasPath gasPath;
    float overrun=0, mesh=0, turbine=0, surge=0;
    float shift = 0, duck = 1, squelch = 0;
    float kerbTarget = 0, looseTarget = 0, kerb = 0, loose = 0, ribPhase = 0, stone = 0;
    int lastGear = 1, cue = -1, cursor = 0;
    std::uint32_t random = 0xf412fa67u;
    std::array<std::vector<float>, 18> voice{};
    float fan=0, air=0, room=0, width=0, lining=0, tools=0, electronics=0;
    float voiceLevel=0, serviceTime=-1;
    float idleCycle=0, idleWander=0, port=0, collector=0;
    int showroomCar=-1;
    float lockAge=1;
    double introTime=0;
    std::array<float,2048> garageReturn{};
    unsigned garageHead=0;

    // Envelopes in seconds. Two short modes carry the sound of the material
    // after contact. A noise transient supplies the edge of a latch, heel, etc.
    static float ramp(float x) {
        x=std::clamp(x,0.f,1.f);
        return x*x*(3.f-2.f*x);
    }
    static float impactAt(float age,float pitch,float damp,float white) {
        if(age<0.f || age>.38f) return 0.f;
        const float a=age*pitch*tau;
        return std::exp(-damp*age)*(.77f*std::sin(a)+.23f*std::sin(2.71f*a))
              +.60f*white*std::exp(-135.f*age);
    }
    static float brush(float age,float length) {
        const float u=age/length;
        return ramp(u*4.f)*ramp((1.f-u)*2.f);
    }

    // Wind above the straight, shelter behind the pit wall, work in the bay.
    // Stereo is mid/side until the final summation. Positive pan is camera right.
    void openingRoom(float t,float white,float sideNoise,float& mid,float& side) {
        air+=.092f*(white-air);
        width+=.054f*(sideNoise-width);
        room+=.011f*(white-room);
        advance(fan,48.f+2.f*air);
        const float bay=ramp((t-7.7f)/1.3f);
        const float passing=brush(t-4.21f,4.4f);
        const float approach=brush(t-7.98f,.89f);
        mid=(.116f+.086f*passing+.28f*approach-.081f*bay)*air+.171f*room
            +bay*(.011f*std::sin(fan)+.007f*std::sin(4.f*fan));
        side=(.063f+.082f*passing-.039f*bay)*width
            +(.075f*passing+.26f*approach)*air*(2.f*ramp((t-5.f)/3.5f)-1.f);

        if(t<22.f) {
            mid+=.216f*impactAt(t-1.76f,107.f,22.f,white);
            const float coupler=.155f*impactAt(t-8.5f,742.f,58.f,white)
                              +.097f*impactAt(t-8.56f,246.f,33.f,sideNoise)
                              +.073f*brush(t-8.58f,.49f)*(white-air);
            mid+=coupler+.085f*impactAt(t-15.5f,172.f,30.f,white);
            side+=coupler*.38f;
        }
        if(lockAge<.48f) {
            mid+=.104f*impactAt(lockAge,958.f,90.f,white)
                +.138f*impactAt(lockAge-.052f,202.f,41.f,white);
            lockAge+=1.f/rate;
        }
        if(t>22.7f && t<27.4f) {
            // Four latches open in the same order as the wheel blankets.
            // A short rasp gives way to wider fabric and receding caster noise.
            for(int i=0;i<4;++i) {
                const float elapsed=t-22.f-.23f*i;
                const float grain=(i&1)?sideNoise:white;
                const float rasp=brush(elapsed-.99f,.42f)*(.076f+.034f*std::sin(479.f*elapsed));
                const float cloth=.210f*brush(elapsed-1.f,1.50f)+.138f*brush(elapsed-3.2f,1.4f);
                const float roll=brush(elapsed-2.4f,1.15f)*(.25f+.075f*std::sin(118.f*elapsed));
                const float action=(.148f*impactAt(elapsed-.72f,857.f+63.f*i,63.f,grain)
                                   +rasp*grain+cloth*((i&1)?width:air)+roll*room)
                                   *(i==0?1.f:i==1?.58f:.31f);
                mid+=action;
                side+=action*((i&1)?.52f:-.52f);
            }
        }
        if(t>24.7f && t<30.6f) {
            constexpr float heel[]={24.72f,25.29f,25.86f,26.46f,27.03f};
            for(int i=0;i<5;++i) {
                const float age=t-heel[i];
                if(age<0.f||age>.36f)continue;
                const float sole=.154f*impactAt(age,92.f+i*4.f,29.f,air)
                                +.086f*impactAt(age-.073f,213.f-i*9.f,63.f,white)
                                +.076f*brush(age-.033f,.19f)*(air-room);
                mid+=sole;
                side+=sole*((i&1)?.21f:-.21f);
            }
            mid+=.103f*impactAt(t-27.65f,177.f,47.f,air)+.19f*brush(t-27.55f,.44f)*air
                +.31f*brush(t-28.45f,.61f)*room+.193f*impactAt(t-28.84f,64.f,21.f,air)
                +.187f*brush(t-28.99f,.44f)*air+.19f*impactAt(t-29.45f,1162.f,63.f,white)
                +.128f*impactAt(t-29.516f,329.f,43.f,white)
                +.29f*brush(t-29.58f,.36f)*width+.167f*impactAt(t-29.9f,157.f,42.f,white);
        }
        // Each sole lands on the insert half a step apart. Pan is relative
        // to the seated driver. The short muted creak is fabric on carbon.
        if(t>27.87f && t<30.f) {
            const float plant=t-28.84f;
            for(int i=0;i<2;++i) {
                const float age=plant-.48f*i;
                const float scrape=.075f*brush(age+.49f,.39f)*(air-room)+
                    .089f*impactAt(age,121.f+21.f*i,36.f,air)+
                    .042f*impactAt(age-.042f,361.f,57.f,sideNoise);
                mid+=scrape;
                side+=scrape*(i==0?.44f:-.44f);
            }
        }
        // Asymmetric early reflections at 12 and 29 ms. Apply the helmet
        // after the room so the external returns close down with the visor.
        const float first=garageReturn[(garageHead-576u)&2047u];
        const float second=garageReturn[(garageHead-1392u)&2047u];
        garageReturn[garageHead]=mid+.12f*second;
        garageHead=(garageHead+1u)&2047u;
        mid+=bay*(.125f*first+.094f*second);
        side+=bay*(.088f*second-.103f*first);
        lining+=.052f*(mid-lining);
        const float helmet=ramp((t-29.84f)/.43f);
        mid+=helmet*(.67f*lining-.89f*mid);
        side*=1.f-.86f*helmet;
        if(t>30.f)mid+=.118f*brush(t-30.f,1.45f)*(air-room);
    }

    float powerUp(float t,float white) {
        float out=0;
        const float relay=t-31.f;
        if (relay>=0.f && relay<.44f) {
            advance(electronics,relay<.22f?1260.f:1580.f);
            const float edge=std::fmod(relay,.22f);
            out+=.058f*brush(edge,.15f)*std::sin(electronics)
                +.153f*impactAt(edge,331.f,81.f,white);
        }
        // The wheel slides onto the splines and clicks into the hub.
        // These are structure-borne through the driver's hands, not the room.
        const float hub=t-31.72f;
        if(hub>-.46f && hub<.44f) {
            out+=.074f*brush(hub+.45f,.43f)*(air-room)
                +.136f*impactAt(hub,486.f,69.f,white)
                +.104f*impactAt(hub-.038f,167.f,44.f,room);
        }
        // Electric fuel pump primes between the LED check and the starter.
        if(t>32.3f && t<34.f) {
            const float prime=t-32.3f;
            advance(electronics,590.f+322.f*ramp(prime/.38f)+16.f*air);
            out+=.083f*impactAt(prime,277.f,38.f,air)
                +brush(prime,1.68f)*(.011f*std::sin(electronics)+.026f*air);
        }
        const float start=t-34.f;
        if(start>=0.f) {
            const float starter=1.f-ramp((start-.37f)*6.f);
            advance(tools,382.f+210.f*std::clamp(start,0.f,1.f)+38.f*air);
            out+=starter*(.072f*std::sin(tools)+.044f*white+.13f*room);
            const float ignition=ramp((start-.32f)*10.f);
            const float blip=ignition*std::exp(-4.f*(start-.32f));
            out+=ignition*sample(4100.f+5400.f*blip,0.f,.75f*blip,0.f);
        }
        return out;
    }

    // Advance a continuous PCM clock through multiple buffer fills per tick.
    // Never rewind a transient when the renderer stalls. A replay uses a new
    // Mixer. Exactly 22 is the car menu, where only ambience and car changes run.
    void renderIntroBlock(float* pcm,int count,float seconds,float effects,float ambience,bool stereo) {
        const float picture=std::clamp(seconds,0.f,38.f);
        const bool selection=picture==22.f;
        if(selection && showroomCar>=0 && showroomCar!=profile)lockAge=0;
        showroomCar=profile;
        if(selection || picture>introTime+.12)introTime=picture;
        for(int n=0;n<count;++n) {
            const float t=selection?22.f:static_cast<float>(introTime);
            if(!selection && introTime<picture+.12)introTime+=1./rate;
            const float white=noise(), other=noise();
            float mid=0.f, side=0.f;
            openingRoom(t,white,other,mid,side);
            const float track=1.27f*ambience;
            mid=mid*track+powerUp(t,white)*effects;
            side*=track;
            // Fade if a non-menu transport completely stalls. At normal
            // playback the FIFO is only 64 ms ahead of the image.
            const float gain=.87f*ramp(t/.84f)*ramp((picture+.12f-t)/.032f);
            if(stereo) {
                pcm[2*n]=gain*std::tanh(mid-side);
                pcm[2*n+1]=gain*std::tanh(mid+side);
            } else pcm[n]=gain*std::tanh(mid);
        }
    }
    void renderIntroStereo(float* pcm,int count,float seconds,float effects,float ambience) {
        renderIntroBlock(pcm,count,seconds,effects,ambience,true);
    }
    void renderIntro(float* pcm,int count,float seconds) {
        renderIntroBlock(pcm,count,seconds,1.f,1.f,false);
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

    float sample(float targetRpm, float speedMS, float gas, float slip, float* headset=nullptr, float voiceGain=1.f) {
        engineRpm += (targetRpm - engineRpm) * 0.0012f;
        throttle += (gas - throttle) * 0.0009f;
        speed += (speedMS - speed) * 0.0006f;
        slide += (slip - slide) * 0.0013f;
        const float white = noise();
        wind += 0.065f * (white - wind);
        rumble += 0.013f * (white - rumble);

        // A four-stroke V6 fires three times per revolution. Keep the crank
        // phase continuous during shifts and mask the torque cut with a burst.
        // Small cycle-to-cycle deviations at idle die away off the marks.
        // Modulate only the acoustic phase, never physics or RPM telemetry.
        const float idle=(1.f-ramp(speed/7.f))*(1.f-ramp(throttle/.24f))
                        *(1.f-ramp((engineRpm-4200.f)/2300.f));
        const float prior=crank;
        advance(crank,(engineRpm/60.f)*(1.f+.015f*rumble+.044f*idle*idleWander));
        if(crank<prior)idleCycle=white;
        idleWander+=.00088f*(idleCycle-idleWander);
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
        // Band-limited turbulent exhaust follows the three firing pulses
        // per revolution. The same acoustic state survives entry into driving.
        port+=.087f*(white-port);
        collector+=.018f*(port-collector);
        const float pressure=.86f+.53f*std::sin(3.f*crank+.7f)+.19f*idleCycle;
        const float rough=(port-collector)*pressure*.28f;
        const float exhaust = (motor*(.102f+.142f*throttle)*(1.f-.21f*idle)+idle*rough)
                            * (1.f-.88f*shift);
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
        // A disabled radio channel must not dip the engine. The release is
        // longer than the attack so the motor returns between transmissions.
        const bool speaking=cue>=0 && voiceGain>0.f;
        duck+=((speaking?.31f:1.f)-duck)*(speaking?.0022f:.00015f);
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
        const float pipes=gasPath.tick(profile,exhaust,throttle,engineRpm,white,shift);
        const float mixed = (pipes + drivetrain + road + tyres + rattle + lift + spool) * duck + impact;
        const float call=comms(white)*voiceGain;
        const float level=std::clamp(std::abs(call)*3.2f,0.f,1.f);
        voiceLevel+=(level-voiceLevel)*(level>voiceLevel?.0032f:.00042f);
        if(headset){*headset=call;return mixed;}
        return 0.85f * std::tanh(mixed+call);
    }
};

} // namespace shsim::sound
