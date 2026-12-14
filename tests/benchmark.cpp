// Render a repeatable camera sweep using the shipping world, HUD, shaders and bots.
#include "app.hpp"
#include <cstdio>
#include <chrono>
#include <algorithm>
using namespace dl;
using Clock = std::chrono::steady_clock;
int main(int argc, char** argv) {
    Config config;
    config.test = true;
    config.audio = false;
    config.width = argc > 1 ? atoi(argv[1]) : 1920;
    config.height = argc > 2 ? atoi(argv[2]) : 1080;
    int frames = argc > 3 ? std::max(5, atoi(argv[3])) : 200;
    SDL_setenv("SDL_VIDEODRIVER", "offscreen", 0);
    App app;
    auto t0 = Clock::now();
    app.init(config);
    auto startUp = std::chrono::duration<float>(Clock::now() - t0).count();
    printf("Setup %.2fs at %d x %d\n", startUp, app.canvas.pixelsX, app.canvas.pixelsY);
    for (int quality = 2; quality >= 0; quality--) {
        app.menu.profile.opt.quality = quality;
        app.handle(app.menu.launch(Mode::Team));
        app.update(.03f);
        app.draw();
        glFinish();
        for (int t = 0; t < 18; t++) {
            app.update(1.f / 60);
            app.draw();
        }
        glFinish();
        std::vector<float> times;
        auto start = Clock::now();
        for (int i = 0; i < frames; i++) {
            auto begin = Clock::now();
            app.game.look(8 * sinf(i * .11f), 1.52f * cosf(i * .136f));
            app.in.up = i <= frames * .34f;
            app.in.fire = i >= frames * .35f && i <= frames * .64f;
            app.update(1.f / 60);
            app.draw();
            glFinish();
            times.push_back(std::chrono::duration<float, std::milli>(Clock::now() - begin).count());
        }
        float len = std::chrono::duration<float>(Clock::now() - start).count();
        std::sort(times.begin(), times.end());
        printf("%s  %.1f FPS   p50 %.2f ms   p99 %.2f ms   max %.2f ms\n",
               quality == 2 ? "High"
               : quality    ? "Medium"
                            : "Low",
               frames / len, times[frames / 2], times[frames * 99 / 100], times.back());
    }
    app.close();
    return 0;
}
