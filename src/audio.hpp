#pragma once
#include "math.hpp"
#include <SDL.h>
namespace dl {
enum class Sfx {
    Move,
    Confirm,
    Launch,
    Step,
    Jump,
    Land,
    Slide,
    Auto,
    Scatter,
    Precision,
    Foe,
    Heavy,
    Flyby,
    Hit,
    Critical,
    Down,
    Crack,
    Drop,
    Insert,
    Ready,
    Empty,
    Switch,
    Toss,
    Bounce,
    Burst,
    Wound,
    Supply,
    Chime,
    Gate,
    Radio,
    Alert,
    Wave,
    Win,
    Lose,
    Streak,
    Count
};
struct SoundEvent {
    Sfx id;
    float gain = 1, pan = 0, speed = 1;
};
class Audio {
    static constexpr int hz = 48000;
    SDL_AudioDeviceID device = 0;
    bool offline = false;
    std::array<std::vector<float>, int(Sfx::Count)> clips;
    struct Voice {
        const std::vector<float>* pcm = nullptr;
        float index = 0, step = 1, l = 0, r = 0;
    };
    std::array<Voice, 56> voices{};
    float level = .5f, volume = .5f, menu = 1, targetMenu = 1, stress = 0, rotor = 0, action = 0;
    float rumble = 0, air = 0;
    uint32_t oldest = 0;
    uint64_t cursor = 0;
    Rand rng{9258756};
    void synth();
    void mixFrames(float* stereo, int count);
    static void callback(void* ptr, Uint8* out, int bytes);

  public:
    bool init();
    void initOffline() {
        if (!device) {
            synth();
            offline = true;
        }
    }
    void renderOffline(float* samples, int frames) {
        if (offline)
            mixFrames(samples, frames);
    }
    void close();
    void play(SoundEvent event);
    void control(float master, bool title, float danger, float aircraft, float fighting);
    bool active() const { return device != 0; }
    bool test();
};
} // namespace dl
