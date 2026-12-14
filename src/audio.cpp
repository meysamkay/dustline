#include "audio.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>

namespace dl {
// Sounds are rendered once. The callback only mixes existing samples and ambience.
void Audio::synth() {
    Rand noise{82713};
    for (int k = 0; k < int(Sfx::Count); k++) {
        Sfx effect = static_cast<Sfx>(k);
        auto& clip = clips[k];
        auto layer = [&](float start, float length, float gain, float f0, float f1, float fall, float attack,
                         bool hiss = false, float highpass = 0) {
            int offset = int(start * hz), n = int(length * hz);
            clip.resize(std::max(clip.size(), size_t(offset + n)), 0);
            float phase = 0, filter = 0, low = 0;
            float hp = 1 - expf(-tau * highpass / hz);
            for (int i = 0; i < n; i++) {
                float t = float(i) / n, seconds = float(i) / hz;
                float env =
                    expf(-t * fall) * std::min(1.f, seconds / std::max(.00001f, attack)) * sat((1 - t) * 19);
                float freq = mix(f1, f0, sq(1 - t)), s;
                if (hiss) {
                    float input = noise.span(-1, 1);
                    filter += (input - filter) * std::min(.98f, freq * .000125f);
                    low += (filter - low) * hp;
                    s = (filter - low) * std::min(6.f, sqrtf(17500 / std::max(50.f, freq)));
                } else {
                    phase += freq / hz;
                    phase -= floorf(phase);
                    s = sinf(phase * tau);
                }
                clip[offset + i] += env * gain * s;
            }
        };
        auto tone = [&](float t, float len, float gain, float freq, float end, float fall = 6,
                        float attack = .0015f) { layer(t, len, gain, freq, end, fall, attack); };
        auto airBurst = [&](float t, float len, float gain, float cutoff, float end, float hp = 0,
                            float fall = 5, float attack = .0007f) {
            layer(t, len, gain, cutoff, end, fall, attack, true, hp);
        };
        auto tap = [&](float t, float gain, float pitch = 1.f) {
            airBurst(t, .067f, gain, 8637 * pitch, 2400, 1090, 7);
            tone(t, .055f, gain * .39f, 1601 * pitch, 424 * pitch);
            tone(t + .003f, .05f, gain * .156f, 3510 * pitch, 3150 * pitch);
        };
        auto boom = [&](float t, float gain, float pitch, float length) {
            tone(t, .164f / pitch, gain * .847f, 174 * pitch, 34 * pitch, 6.5f);
            tone(t + .006f, .326f / pitch, gain * .51f, 80 * pitch, 24 * pitch, 7.3f, .005f);
            airBurst(t, .081f * length, gain * 1.31f, 13250, 1720, 306, 8.7f, .00024f);
            airBurst(t, .162f * length, gain * .976f, 2711 * pitch, 240, 30, 7);
            airBurst(t + .017f, .36f * length, gain * .66f, 957 * pitch, 162, 60, 5.85f, .005f);
            airBurst(t + .069f, .635f * length, gain * .32f, 1119 * pitch, 247, 72, 6.65f, .019f);
            airBurst(t + .152f, .38f * length, gain * .19f, 1730, 366, 194, 7, .006f);
        };
        auto ping = [&](float t, float f, float vol) {
            tone(t, .269f, vol, f, f, 5.1f);
            tone(t + .012f, .433f, vol * .21f, 2.01f * f, 2 * f, 5.1f);
        };
        switch (effect) {
            case Sfx::Move:
                tap(0, .062f, 1.5f);
                tone(0, .046f, .085f, 542, 467);
                break;
            case Sfx::Confirm:
                tap(0, .149f);
                tone(0, .167f, .18f, 714, 760);
                ping(.066f, 938, .11f);
                break;
            case Sfx::Launch:
                airBurst(0, 1.01f, .61f, 1760, 187, 0, 6, .019f);
                tone(0, .87f, .39f, 118, 37);
                tone(.045f, 1.54f, .136f, 72, 56, 3.65f, .067f);
                tap(.286f, .163f);
                tap(.437f, .256f, .815f);
                break;
            case Sfx::Step:
                airBurst(.003f, .157f, .38f, 880, 171);
                airBurst(.008f, .106f, .18f, 5130, 990, 682);
                airBurst(.067f, .159f, .147f, 8170, 2700, 800, 8, .006f);
                tone(0, .13f, .217f, 137, 58);
                break;
            case Sfx::Jump:
                airBurst(0, .244f, .209f, 2310, 286);
                airBurst(.041f, .29f, .14f, 4790, 1040, 500, 6, .029f);
                break;
            case Sfx::Land:
                airBurst(0, .33f, .51f, 891, 172);
                tone(0, .262f, .34f, 146, 38);
                airBurst(.032f, .28f, .27f, 4397, 761, 149);
                tap(.071f, .152f, .45f);
                break;
            case Sfx::Slide:
                airBurst(0, .711f, .27f, 1613, 614, 61, 2.4f, .02f);
                airBurst(.091f, .619f, .187f, 5340, 927, 250, 2.9f, .032f);
                break;
            case Sfx::Auto:
                boom(0, .838f, 1.08f, .866f);
                tap(.061f, .147f, .91f);
                break;
            case Sfx::Scatter:
                boom(0, 1.053f, .75f, 1.22f);
                boom(.011f, .64f, 1.12f, .92f);
                tap(.292f, .351f, .617f);
                tap(.397f, .52f, .98f);
                airBurst(.277f, .152f, .266f, 3400, 622);
                break;
            case Sfx::Precision:
                boom(0, 1.23f, .94f, 1.61f);
                airBurst(.026f, .466f, .639f, 5610, 412, 300);
                tone(.021f, .314f, .24f, 981, 216);
                tap(.48f, .332f, .63f);
                tap(.61f, .359f, .95f);
                break;
            case Sfx::Foe: boom(0, .552f, 1.45f, .75f); break;
            case Sfx::Heavy: boom(0, .795f, .806f, 1.12f); break;
            case Sfx::Flyby:
                airBurst(0, .255f, .24f, 5281, 468, 339, 3, .021f);
                tone(.009f, .113f, .179f, 2145, 746);
                break;
            case Sfx::Hit:
                tone(0, .096f, .36f, 1281, 834);
                airBurst(0, .083f, .4f, 15862, 4488, 3112);
                tone(0, .058f, .231f, 2620, 2451);
                break;
            case Sfx::Critical:
                tap(0, .28f, 2.2f);
                ping(.005f, 2076, .29f);
                ping(.026f, 2794, .19f);
                break;
            case Sfx::Down:
                tone(0, .22f, .25f, 621, 109);
                tap(.016f, .343f, 1.3f);
                tone(.049f, .12f, .212f, 1023, 1317);
                break;
            case Sfx::Crack:
                airBurst(0, .177f, .59f, 9460, 2140, 1111);
                tone(.008f, .167f, .212f, 2231, 3248);
                break;
            case Sfx::Drop:
                tap(0, .33f, .89f);
                tap(.086f, .19f);
                airBurst(0, .428f, .223f, 3201, 381, 250, 5, .032f);
                break;
            case Sfx::Insert:
                tap(0, .55f, .67f);
                tone(0, .105f, .344f, 221, 87);
                tap(.071f, .249f, 1.177f);
                break;
            case Sfx::Ready:
                tap(0, .345f, .86f);
                airBurst(0, .193f, .323f, 5907, 744, 220);
                tap(.097f, .389f, 1.17f);
                break;
            case Sfx::Empty: tap(0, .22f, .778f); break;
            case Sfx::Switch:
                airBurst(0, .337f, .247f, 2305, 491, 102, 4, .053f);
                tap(.135f, .22f, .67f);
                tap(.203f, .193f, 1.1f);
                break;
            case Sfx::Toss:
                tap(0, .241f, 1.34f);
                airBurst(.107f, .32f, .31f, 2385, 286, 124, 4, .037f);
                break;
            case Sfx::Bounce:
                tap(.003f, .26f, .68f);
                tone(0, .106f, .235f, 459, 254);
                break;
            case Sfx::Burst:
                boom(0, 1.48f, .49f, 2.18f);
                boom(.085f, .611f, .426f, 1.85f);
                airBurst(.137f, 2.568f, .72f, 627, 66);
                break;
            case Sfx::Wound:
                airBurst(0, .171f, .72f, 2026, 357, 30);
                tone(0, .238f, .458f, 184, 43);
                airBurst(.045f, .41f, .214f, 246, 48);
                break;
            case Sfx::Supply:
                tap(0, .236f, .741f);
                ping(.064f, 587, .14f);
                ping(.146f, 880, .14f);
                break;
            case Sfx::Chime:
                ping(0, 587, .163f);
                ping(.108f, 880, .211f);
                ping(.211f, 1174, .123f);
                break;
            case Sfx::Gate:
                tone(0, 1.92f, .204f, 96, 83, 1.04f, .14f);
                airBurst(.112f, 1.74f, .324f, 523, 213, 0, 1.6f, .183f);
                tap(.02f, .361f, .461f);
                tap(1.51f, .494f, .486f);
                break;
            case Sfx::Radio:
                airBurst(0, .188f, .113f, 5402, 1204, 1154);
                tone(.038f, .087f, .089f, 1087, 1087, 3.12f);
                break;
            case Sfx::Alert:
                ping(0, 1047, .17f);
                ping(.22f, 1047, .135f);
                break;
            case Sfx::Wave:
                boom(0, .43f, .476f, 1.35f);
                tone(0, .74f, .16f, 298, 311);
                tone(.169f, .73f, .124f, 296, 309);
                break;
            case Sfx::Win:
            case Sfx::Lose: {
                bool won = effect == Sfx::Win;
                for (int i = 0; i < 4; i++) {
                    float note = (won ? std::array<float, 4>{146.83f, 220, 293.66f, 369.99f}
                                      : std::array<float, 4>{164.81f, 146.83f, 110, 73.416f})[i];
                    tone(i * .201f, 2.631f, .17f, note, note, 3.64f, .074f);
                    ping(i * .202f, note * 2, .131f);
                }
                boom(.006f, .549f, .621f, 1.83f);
                break;
            }
            case Sfx::Streak:
                ping(0, 880, .155f);
                ping(.071f, 1174, .144f);
                ping(.134f, 1568, .156f);
                break;
            case Sfx::Count: break;
        }
        for (float& s : clip)
            s = tanhf(s * .953f);
    }
}
bool Audio::init() {
    synth();
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0)
        return false;
    SDL_AudioSpec spec{};
    spec.freq = hz;
    spec.format = AUDIO_F32SYS;
    spec.samples = 512;
    spec.channels = 2;
    spec.userdata = this;
    spec.callback = callback;
    device = SDL_OpenAudioDevice(nullptr, 0, &spec, nullptr, 0);
    if (device)
        SDL_PauseAudioDevice(device, 0);
    return device != 0;
}
void Audio::close() {
    if (device)
        SDL_CloseAudioDevice(device);
    device = 0;
}
void Audio::callback(void* ptr, Uint8* out, int bytes) {
    static_cast<Audio*>(ptr)->mixFrames(reinterpret_cast<float*>(out), bytes / int(sizeof(float) * 2));
}
void Audio::play(SoundEvent event) {
    if (!device && !offline)
        return;
    if (device)
        SDL_LockAudioDevice(device);
    if (level > 0) {
        Voice* v = nullptr;
        for (auto& voice : voices)
            if (!voice.pcm) {
                v = &voice;
                break;
            }
        if (!v)
            v = &voices[oldest++ % voices.size()];
        v->pcm = &clips[int(event.id)];
        v->index = 0;
        v->step = event.speed;
        v->l = event.gain * sqrtf(.5f - .49f * event.pan);
        v->r = event.gain * sqrtf(.5f + .49f * event.pan);
    }
    if (device)
        SDL_UnlockAudioDevice(device);
}
void Audio::control(float master, bool title, float danger, float aircraft, float fighting) {
    if (!device && !offline)
        return;
    if (device)
        SDL_LockAudioDevice(device);
    level = sat(master);
    targetMenu = title ? 1 : 0;
    stress = sat(danger);
    rotor = sat(aircraft);
    action = sat(fighting);
    if (device)
        SDL_UnlockAudioDevice(device);
}
void Audio::mixFrames(float* stereo, int count) {
    std::fill(stereo, stereo + count * 2, 0.f);
    for (auto& v : voices)
        if (v.pcm) {
            auto& pcm = *v.pcm;
            for (int j = 0; j < count; j++) {
                int i = int(v.index);
                if (i + 1 >= int(pcm.size())) {
                    v.pcm = nullptr;
                    break;
                }
                float sample = mix(pcm[i], pcm[i + 1], v.index - i);
                stereo[2 * j] += sample * v.l;
                stereo[2 * j + 1] += sample * v.r;
                v.index += v.step;
            }
        }
    for (int j = 0; j < count; j++, cursor++) {
        float t = float(cursor % (hz * 32)) / hz;
        menu += (targetMenu - menu) * .000094f;
        volume += (level - volume) * .0029f;
        float n = rng.span(-1, 1);
        rumble += (n - rumble) * .0067f;
        air += (n - air) * .064f;
        float wind = air * .032f + rumble * (.16f + .076f * sinf(t * tau * .21875f));
        float blades = .5f + .5f * sinf(t * tau * 16);
        float engine =
            (rumble * 1.94f + air * .385f + .157f * sinf(t * tau * 49.5f)) * (.186f + blades * blades) * rotor;
        float beat = periodic(t, .5f);
        float heart =
            (expf(-beat * 36) + expf(-fabsf(beat - .138f) * 42) * .6f) * stress * sinf(t * tau * 49) * .38f;
        // Slowly crossfade a four-chord motif into an in-game pulse and wind.
        float pad = 0, echo = 0;
        if (menu > .0001f) {
            constexpr float roots[] = {73.5f, 55, 65.5f, 49};
            int bar = int(t / 8);
            float k = roots[bar], u = periodic(t, 8), env = std::min(1.f, std::min(u, 8 - u) * 1.5f);
            auto note = [&](float pitch) { return sinf(tau * u * pitch); };
            pad = (note(k) + .4f * note(k + .246f) + .47f * note(k * 1.5f) + .231f * note(k * 3)) * .082f * env;
            float hit = expf(-beat * 8);
            pad += .079f * hit * note(k * 2);
            echo = (note(220.5f) + note(293.75f)) * .026f * env * sq(sinf(t * pi * .25f));
            pad += .178f * expf(-periodic(t, 2) * 5) * note(36.75f);
        }
        float drum = (.143f * sinf(t * tau * 73.5f) + air * .14f) * expf(-beat * 14) * action;
        float background = wind + menu * pad + (1 - menu) * (engine + heart + drum);
        for (int i = 0; i < 2; i++) {
            float& value = stereo[j * 2 + i];
            float a = (value + background + echo * menu * (i ? .47f : 1)) * volume * 1.135f;
            value = a / sqrtf(1.f + a * a);
        }
    }
}
bool Audio::test() {
    if (device)
        return false;
    synth();
    level = 1;
    for (auto& samples : clips) {
        float power = 0;
        for (auto v : samples) {
            if (!std::isfinite(v))
                return false;
            power += v * v;
        }
        if (power < .01f)
            return false;
    }
    voices[0] = {&clips[int(Sfx::Auto)], 0, 1, 1, .1f};
    std::vector<float> data(2 * hz);
    mixFrames(data.data(), hz);
    double l = 0, r = 0;
    for (int i = 0; i < hz; i++) {
        float a = data[2 * i], b = data[2 * i + 1];
        if (!std::isfinite(a) || !std::isfinite(b) || fabsf(a) > 1 || fabsf(b) > 1)
            return false;
        l += a * a;
        r += b * b;
    }
    return l > r && r > 0;
}
} // namespace dl
