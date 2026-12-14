// Offline capture utility. This scripted player is not linked into the game.
// Every shot uses the live renderer, sound mixer, opponents and movement rules.
#include "app.hpp"
#include <array>
#include <cstdio>
#include <stdexcept>

using namespace dl;
namespace {
constexpr int width = 1280, height = 720, rate = 60;
struct Camera {
    App app;
    std::vector<uint8_t> pixels = std::vector<uint8_t>(width * height * 4);
    std::array<float, 2 * 48000 / rate> samples{};
    FILE* video = nullptr;
    FILE* audio = nullptr;
    bool stills = false;
    int target = -1;
    float ready = 0;
    explicit Camera(bool preview) : stills(preview) {
        SDL_setenv("SDL_VIDEODRIVER", "offscreen", 0);
        app.init({width, height, -1, false, true, {}});
        app.audio.initOffline();
        if (!stills) {
            video = popen(
                "ffmpeg -hide_banner -loglevel error -y -f rawvideo -pixel_format rgba -video_size 1280x720 "
                "-framerate 60 -i pipe:0 -vf vflip -c:v libx264 -threads 6 -preset veryfast "
                "-crf 19 -pix_fmt yuv420p build/film.mp4",
                "w");
            audio = fopen("build/film.f32", "wb");
            if (!audio || !video)
                throw std::runtime_error("could not open capture");
        }
    }
    ~Camera() {
        if (video)
            pclose(video);
        if (audio)
            fclose(audio);
        app.close();
    }
    void begin(Mode mode, int arena, int stage = 0) {
        app.menu.arena = arena;
        target = -1;
        ready = 0;
        app.handle(app.menu.launch(mode, stage));
    }
    void preview(Mode mode, int arena) {
        app.world.gates.fill(0);
        app.menu.mode = mode;
        app.menu.show(Panel::Arena);
        app.menu.selected = app.menu.arena = arena;
        app.handle(Action::None);
    }
    void aim(V3 point, float speed = 1.75f) {
        auto& game = app.game;
        auto& p = game.player;
        V3 dir = point - p.eye();
        float dx = wrap(angle(dir) - p.yaw), dy = elevation(dir) - p.pitch;
        float maxAngle = speed * tickSeconds;
        float zoom = mix(1.f, guns[p.weapon].zoom, ease(p.ads));
        float gain = .00198f * sqrtf(zoom) * (.39f + .61f * zoom);
        game.look(clamp(dx * .165f, -maxAngle, maxAngle) / gain,
                  -clamp(dy * .165f, -maxAngle, maxAngle) / gain);
    }
    void engage(bool ads = true, float widthLimit = .84f) {
        auto& game = app.game;
        auto& p = game.player;
        float best = 1000;
        int next = -1;
        V3 point{};
        for (int i = 0; i < int(game.bots.size()); i++) {
            auto& b = game.bots[i];
            if (!b.alive() || b.team == 0)
                continue;
            float angleError = fabsf(wrap(angle(b.p - p.p) - p.yaw));
            if (angleError > widthLimit)
                continue;
            float cost = angleError * 42 + dist(b.p, p.p) * .64f - (i == target ? 18 : 0);
            if (cost >= best)
                continue;
            for (float z : {1.32f, 1.59f, 1.01f}) {
                V3 chosen = b.p + Z * z;
                if (!game.map.visible(p.eye(), chosen))
                    continue;
                point = chosen;
                next = i;
                best = cost;
                break;
            }
        }
        if (next != target) {
            target = next;
            ready = .227f;
        }
        if (next < 0)
            return;
        aim(point);
        app.in.aim = ads;
        ready -= tickSeconds;
        app.in.fire = ready <= 0 && dot(p.dir(), (point - p.eye()).unit()) > .9995f && (!ads || p.ads > .94f);
    }
    template <class F> void scene(const char* name, float seconds, F input, float skip = 0) {
        int count = int(seconds * rate + .5f);
        for (int frame = -int(skip * rate); frame < count; frame++) {
            for (int j = 0; j < 2; j++) {
                app.in = {};
                input((frame * 2 + j) * tickSeconds + skip);
                app.update(tickSeconds);
            }
            app.audio.renderOffline(samples.data(), 48000 / rate);
            if (frame < 0)
                continue;
            if (stills && frame % 30 != 15)
                continue;
            app.draw();
            if (stills) {
                saveFrame(str("build/stills/%s-%03d.webp", name, frame), width, height);
                continue;
            }
            float ramp = std::min({1.f, (frame + 1) / 8.f, (count - frame) / 9.f});
            if (ramp < 1) {
                app.canvas.start(false);
                app.canvas.rect(0, 0, app.canvas.w, app.canvas.h, {0x04090b, 1 - ramp});
                app.canvas.finish();
                for (auto& x : samples)
                    x *= ramp;
            }
            glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
            if (fwrite(pixels.data(), 1, pixels.size(), video) != pixels.size())
                throw std::runtime_error("frame write");
            if (fwrite(samples.data(), sizeof(float), samples.size(), audio) != samples.size())
                throw std::runtime_error("mix write");
        }
        auto& game = app.game;
        printf("%s   %d elims, %d shots, %.0f health, (%g,%g), phase %d, won %d\n", name, game.kills,
               game.shots, game.player.health, game.player.p.x, game.player.p.y, int(game.phase), game.won);
    }
    void capture() {
        auto idle = [](float) {};
        scene("01-home", 1.8f, idle);
        auto& in = app.in;
        begin(Mode::Campaign, 0);
        scene("02-approach", 5.75f, [&](float t) {
            if (t < .75f)
                return;
            if (t < 3.75f) {
                engage(t > 1.04f);
                return;
            }
            aim({0, 39, 1.42f});
            in.up = true;
            in.run = true;
            if (t > 4.76f && t < 4.77f)
                in.crouchPressed = true;
            if (t > 5.12f)
                engage(false);
        });
        preview(Mode::Team, 0);
        scene("03-pool", 1.36f, idle);
        begin(Mode::Team, 0);
        scene("04-squad", 4.07f, [&](float t) {
            if (t < 1.56f) {
                in.up = true;
                in.run = true;
            }
            if (t > .34f && t < .351f)
                in.throwItem = true;
            if (t > 1.35f)
                engage(t > 2.26f);
            if (t > 3.48f)
                in.right = true;
        });
        preview(Mode::Control, 1);
        scene("05-relay", 1.25f, idle);
        begin(Mode::Control, 1);
        scene(
            "06-control", 4.64f,
            [&](float t) {
                if (t < .05f)
                    in.weapon = Vantage;
                if (t < .22f)
                    in.up = true;
                if (t > 1.95f) {
                    engage(true, .53f);
                    in.aim = t < 5.34f;
                }
            },
            1.15f);
        preview(Mode::Team, 2);
        scene("07-deck", 1.46f, idle);
        begin(Mode::Team, 2);
        scene("08-night", 4.98f, [&](float t) {
            if (t < .9f)
                in.left = true;
            if (t < 2.62f) {
                in.up = true;
                in.run = true;
            }
            if (t > 1.92f)
                engage(t > 3.6f, 1.f);
        });
        begin(Mode::Campaign, 2, 3);
        scene(
            "09-landing", 5.5f,
            [&](float t) {
                if (t < 1.55f) {
                    engage(true);
                    return;
                }
                auto& p = app.game.player;
                if (t < 4.f) {
                    aim({p.p.x, 138, 1.74f});
                    if (p.p.y < 113.89f) {
                        if (p.p.x < 2.95f)
                            in.right = true;
                        else
                            in.up = true;
                    } else if (p.p.x > .35f)
                        in.left = true;
                    else if (p.p.y < 115.25f)
                        in.up = true;
                    return;
                }
                if (t < 6.6f) {
                    engage(true);
                    return;
                }
                if (p.p.y < 131.4f) {
                    in.up = true;
                    in.run = true;
                }
                aim({0, 137, 3.66f});
            },
            5.25f);
        app.menu.show(Panel::Home);
        app.handle(Action::ReturnHome);
        scene("10-end", 1.34f, idle);
        if (!stills) {
            int audioStatus = fclose(audio);
            audio = nullptr;
            int videoStatus = pclose(video);
            video = nullptr;
            if (audioStatus || videoStatus)
                throw std::runtime_error("capture encoding failed");
        }
    }
};
} // namespace
int main(int argc, char**) {
    Camera capture(argc > 1);
    capture.capture();
}
