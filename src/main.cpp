#include "app.hpp"
#include <cstdlib>
#include <charconv>
#include <stdexcept>

using namespace dl;
int main(int argc, char** argv) {
    Config cfg;
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--test")
            cfg.test = true;
        else if (arg == "--captures" && i + 1 < argc) {
            cfg.test = true;
            cfg.captures = argv[++i];
        } else if (arg == "--windowed")
            cfg.full = 0;
        else if (arg == "--fullscreen")
            cfg.full = 1;
        else if (arg == "--no-audio")
            cfg.audio = false;
        else if (arg == "--size" && i + 1 < argc) {
            std::string resolution = argv[++i];
            const char *first = resolution.data(), *end = first + resolution.size();
            auto x = std::from_chars(first, end, cfg.width);
            auto y = std::from_chars(x.ptr < end ? x.ptr + 1 : end, end, cfg.height);
            if (x.ec != std::errc{} || x.ptr == end || *x.ptr != 'x' || y.ec != std::errc{} || y.ptr != end ||
                cfg.width < 640 || cfg.height < 360 || cfg.width > 7680 || cfg.height > 4320) {
                fprintf(stderr, "Expected --size WIDTHxHEIGHT\n");
                return 2;
            }
        } else if (arg == "--licenses") {
            puts("Dustline contains raster glyphs from Open Sans and Liberation Mono.");
            puts(reinterpret_cast<const char*>(notices_begin));
            return 0;
        } else if (arg == "--help" || arg == "-h") {
            puts("Dustline  /  native Linux FPS\n"
                 "  ./Dustline [--fullscreen | --windowed] [--size 1600x900] [--no-audio]\n"
                 "  ./Dustline --test [--captures DIRECTORY]\n"
                 "  ./Dustline --licenses\n"
                 "Use Enter to deploy, F1 for controls, F11 for fullscreen and Esc to pause.");
            return 0;
        } else {
            fprintf(stderr, "Unknown option %s. See --help.\n", arg.c_str());
            return 2;
        }
    }
    if (cfg.test) {
        if (!cfg.width) {
            cfg.width = 1280;
            cfg.height = 720;
        }
        SDL_setenv("SDL_VIDEODRIVER", "offscreen", 0);
        SDL_setenv("SDL_AUDIODRIVER", "dummy", 0);
    }
    App app;
    try {
        app.init(cfg);
        if (cfg.test)
            app.smokeTest(cfg.captures);
        else
            app.loop();
        app.close();
        return 0;
    } catch (const std::exception& e) {
        fprintf(stderr, "Dustline could not continue. %s\n", e.what());
        if (!cfg.test)
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Dustline", e.what(), app.window);
        app.close();
        return 1;
    }
}
