#include "app.hpp"
#include <stdexcept>
#include <chrono>
#include <thread>
#include <cstring>

namespace dl {
namespace {
void requireSDL(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(std::string(message) + "  " + SDL_GetError());
}
void windowIcon(SDL_Window* w) {
    auto* s = SDL_CreateRGBSurfaceWithFormat(0, 128, 128, 32, SDL_PIXELFORMAT_RGBA32);
    if (!s)
        return;
    Uint32 bright = SDL_MapRGBA(s->format, 255, 131, 46, 255), dark = SDL_MapRGBA(s->format, 12, 21, 23, 255);
    for (int y = 0; y < 128; y++)
        for (int x = 0; x < 128; x++) {
            int dx = std::max(0, abs(x - 64) - 37), dy = std::max(0, abs(y - 64) - 37);
            bool visible = dx * dx + dy * dy <= 26 * 26;
            int a = x - 17 - (88 - y) * 22 / 52;
            bool stripe = y >= 38 && y <= 90 && a >= 0 && a < 73 && a % 26 < 19;
            auto row = reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(s->pixels) + y * s->pitch);
            row[x] = visible ? (stripe ? dark : bright) : 0;
        }
    SDL_SetWindowIcon(w, s);
    SDL_FreeSurface(s);
}
} // namespace
void App::init(const Config& config) {
    testMode = config.test;
    SDL_SetMainReady();
    SDL_setenv("SDL_VIDEO_WAYLAND_WMCLASS", "io.outpost.Dustline", 0);
    SDL_setenv("SDL_VIDEO_X11_WMCLASS", "io.outpost.Dustline", 0);
    SDL_SetHint(SDL_HINT_MOUSE_RELATIVE_MODE_WARP, "0");
    SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "0");
    requireSDL(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) == 0, "Could not start SDL video.");
    if (!testMode) {
        menu.profile.load();
        if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) == 0) {
            for (int i = 0; i < SDL_NumJoysticks() && !pad.device; i++)
                pad.connect(i);
        }
    }
    auto& opt = menu.profile.opt;
    if (config.full >= 0)
        opt.fullscreen = config.full > 0;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_Rect bounds{0, 0, 1600, 900};
    SDL_GetDisplayUsableBounds(0, &bounds);
    int width = config.width, height = config.height;
    if (!width) {
        float s = std::min({1.f, bounds.w * .925f / 1600.f, bounds.h * .89f / 900.f});
        width = std::max(800, int(s * 1600));
        height = std::max(450, int(s * 900));
    }
    Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
    if (testMode)
        flags |= SDL_WINDOW_HIDDEN;
    window = SDL_CreateWindow("Dustline", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height, flags);
    requireSDL(window, "Could not create the game window.");
    if (!testMode)
        SDL_SetWindowMinimumSize(window, 800, 450);
    windowIcon(window);
    context = SDL_GL_CreateContext(window);
    requireSDL(context, "Dustline needs OpenGL 3.3 or newer.");
    if (testMode)
        printf("Graphics  %s | %s\n", glGetString(GL_VERSION), glGetString(GL_RENDERER));
    if (!testMode && opt.fullscreen)
        setFullscreen(true);
    SDL_GL_SetSwapInterval(opt.vsync && !testMode ? 1 : 0);
    appliedVsync = opt.vsync;
    resize();
    canvas.init();
    menu.layout(canvas);
    // Present the title first, then warm up all resources before taking input.
    canvas.start();
    menu.draw(canvas);
    canvas.finish();
    SDL_GL_SwapWindow(window);
    renderer.init();
    world.build();
    renderer.bakeAO(world.solids);
    models.build();
    if (config.audio) {
        if (!audio.init())
            fprintf(stderr, "Audio unavailable, continuing silently. %s\n", SDL_GetError());
        else
            audio.control(opt.muted ? 0.f : opt.volume * .01f, true, 0, 0, 0);
    }
    if (!testMode) {
        Frame warm;
        warm.view = {face(deployment + Z * 1.63f, 0), 64 * deg, canvas.w / canvas.h};
        world.draw(warm, {}, 0);
        models.hands(warm, {});
        models.actor(warm, {{0, 16, 0}, pi});
        models.aircraft(warm, {0, 42, 20}, 0, 0, 0, 0);
        renderer.render(warm, canvas, opt.quality);
        glFinish();
    }
    checkGL("startup");
}
void App::close() {
    pad.disconnect();
    audio.close();
    if (window && captured)
        SDL_SetRelativeMouseMode(SDL_FALSE);
    if (context) {
        renderer.cleanup();
        canvas.cleanup();
        SDL_GL_DeleteContext(context);
        context = nullptr;
    }
    if (window)
        SDL_DestroyWindow(window);
    window = nullptr;
    SDL_Quit();
}
void App::resize() {
    int width = 1, height = 1;
    SDL_GL_GetDrawableSize(window, &width, &height);
    if (width <= 0 || height <= 0)
        return;
    canvas.resize(width, height);
}
void App::setFullscreen(bool value) {
    if (testMode)
        return;
    if (SDL_SetWindowFullscreen(window, value ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0) != 0) {
        fprintf(stderr, "Fullscreen change unavailable. %s\n", SDL_GetError());
        menu.profile.opt.fullscreen = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0;
    }
    resize();
}
void App::syncMouse() {
    bool desired = menu.live() && hasFocus;
    if (desired == captured)
        return;
    captured = desired;
    in = {};
    pad.reset();
    accumulator = 0;
    if (!testMode) {
        if (SDL_SetRelativeMouseMode(captured ? SDL_TRUE : SDL_FALSE) != 0) {
            SDL_SetHint(SDL_HINT_MOUSE_RELATIVE_MODE_WARP, "1");
            if (SDL_SetRelativeMouseMode(captured ? SDL_TRUE : SDL_FALSE) != 0)
                fprintf(stderr, "Relative mouse input unavailable. %s\n", SDL_GetError());
        }
        SDL_ShowCursor(captured ? SDL_DISABLE : SDL_ENABLE);
        SDL_GetRelativeMouseState(nullptr, nullptr);
    }
}
void App::handle(Action action) {
    auto& profile = menu.profile;
    auto& opt = profile.opt;
    if (action == Action::Deploy || action == Action::Retry) {
        uint32_t seed = testMode ? 471u : static_cast<uint32_t>(SDL_GetPerformanceCounter());
        game.begin(menu.mode, action == Action::Deploy ? menu.startAt : game.cp, profile, seed, menu.arena);
        in = {};
        accumulator = 0;
    } else if (action == Action::Quit)
        running = false;
    else if (action == Action::ReturnHome) {
        game.audio.clear();
        game.ending = false;
        world.gates.fill(0);
        in = {};
        accumulator = 0;
    } else if (action == Action::Apply || action == Action::Audio || action == Action::Screen) {
        if (action == Action::Screen)
            setFullscreen(opt.fullscreen);
        if (appliedVsync != opt.vsync && !testMode) {
            SDL_GL_SetSwapInterval(opt.vsync ? 1 : 0);
            appliedVsync = opt.vsync;
        }
        profile.save();
    }
    syncMouse();
    menu.layout(canvas);
}
void App::event(const SDL_Event& ev) {
    if (ev.type == SDL_QUIT) {
        running = false;
        return;
    }
    if (ev.type == SDL_WINDOWEVENT) {
        repaint = true;
        if (ev.window.event == SDL_WINDOWEVENT_CLOSE)
            running = false;
        if (ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED || ev.window.event == SDL_WINDOWEVENT_RESIZED) {
            resize();
            menu.layout(canvas);
        }
        if (ev.window.event == SDL_WINDOWEVENT_FOCUS_LOST || ev.window.event == SDL_WINDOWEVENT_MINIMIZED) {
            hasFocus = false;
            if (menu.live() && !game.ending)
                menu.show(Panel::Pause);
            in = {};
            syncMouse();
            menu.layout(canvas);
        }
        if (ev.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) {
            hasFocus = true;
            syncMouse();
        }
        return;
    }
    if (ev.type == SDL_CONTROLLERDEVICEADDED || ev.type == SDL_CONTROLLERDEVICEREMOVED ||
        ev.type == SDL_CONTROLLERBUTTONDOWN || ev.type == SDL_CONTROLLERBUTTONUP ||
        ev.type == SDL_CONTROLLERAXISMOTION) {
        gamepadEvent(ev);
        return;
    }
    if (!hasFocus && !testMode)
        return;
    if (ev.type == SDL_KEYDOWN || ev.type == SDL_MOUSEBUTTONDOWN || ev.type == SDL_MOUSEWHEEL ||
        (ev.type == SDL_MOUSEMOTION && abs(ev.motion.xrel) + abs(ev.motion.yrel) > 1))
        menu.gamepad = false;
    if (ev.type == SDL_KEYDOWN || ev.type == SDL_KEYUP) {
        bool down = ev.type == SDL_KEYDOWN;
        if (down && ev.key.repeat)
            return;
        auto sym = ev.key.keysym.sym;
        if (down && sym == SDLK_RETURN && (ev.key.keysym.mod & KMOD_ALT))
            sym = SDLK_F11;
        if (down && menu.live() && sym == SDLK_F1 && !game.ending) {
            menu.show(Panel::Pause);
            menu.show(Panel::Controls);
            handle(Action::None);
            return;
        }
        if (down && (!menu.live() || sym == SDLK_ESCAPE || sym == SDLK_p || sym == SDLK_F11 || sym == SDLK_m)) {
            if (!menu.live() || !game.ending)
                handle(menu.key(sym));
            return;
        }
        if (!menu.live() || game.ending)
            return;
        switch (ev.key.keysym.scancode) {
            case SDL_SCANCODE_W:
            case SDL_SCANCODE_UP: in.up = down; break;
            case SDL_SCANCODE_S:
            case SDL_SCANCODE_DOWN: in.down = down; break;
            case SDL_SCANCODE_A:
            case SDL_SCANCODE_LEFT: in.left = down; break;
            case SDL_SCANCODE_D:
            case SDL_SCANCODE_RIGHT: in.right = down; break;
            case SDL_SCANCODE_LSHIFT:
            case SDL_SCANCODE_RSHIFT: in.run = down; break;
            case SDL_SCANCODE_LCTRL:
            case SDL_SCANCODE_RCTRL:
            case SDL_SCANCODE_C:
                if (down)
                    in.crouchPressed = true;
                in.crouch = down;
                break;
            case SDL_SCANCODE_E:
                in.use = down;
                if (down)
                    in.usePressed = true;
                break;
            case SDL_SCANCODE_TAB: in.tab = down; break;
            case SDL_SCANCODE_SPACE:
                if (down)
                    in.jump = true;
                break;
            case SDL_SCANCODE_R:
                if (down)
                    in.reload = true;
                break;
            case SDL_SCANCODE_G:
                if (down)
                    in.throwItem = true;
                break;
            case SDL_SCANCODE_1:
            case SDL_SCANCODE_2:
            case SDL_SCANCODE_3:
                if (down)
                    in.weapon = ev.key.keysym.scancode - SDL_SCANCODE_1;
                break;
            default: break;
        }
        return;
    }
    if (ev.type == SDL_MOUSEMOTION || ev.type == SDL_MOUSEBUTTONDOWN || ev.type == SDL_MOUSEBUTTONUP) {
        bool motion = ev.type == SDL_MOUSEMOTION, down = ev.type == SDL_MOUSEBUTTONDOWN;
        if (menu.live()) {
            if (game.ending)
                return;
            if (motion) {
                if (captured)
                    game.look(float(ev.motion.xrel), float(ev.motion.yrel));
            } else if (ev.button.button == SDL_BUTTON_LEFT) {
                in.fire = down;
                if (down)
                    in.pressFire = true;
            } else if (ev.button.button == SDL_BUTTON_RIGHT)
                in.aim = down;
            else if (ev.button.button == SDL_BUTTON_MIDDLE && down)
                in.throwItem = true;
        } else {
            int w = 1, h = 1;
            SDL_GetWindowSize(window, &w, &h);
            V2 pos{(motion ? ev.motion.x : ev.button.x) * canvas.w / std::max(1, w),
                   (motion ? ev.motion.y : ev.button.y) * canvas.h / std::max(1, h)};
            if (motion || down)
                menu.pointer(canvas, pos);
            if (down) {
                if (ev.button.button == SDL_BUTTON_LEFT)
                    handle(menu.activate(1));
                else if (ev.button.button == SDL_BUTTON_RIGHT)
                    handle(menu.leave());
            }
        }
    } else if (ev.type == SDL_MOUSEWHEEL && ev.wheel.y != 0) {
        int d = ev.wheel.y > 0 ? -1 : 1;
        if (menu.live())
            in.weapon = ((in.weapon >= 0 ? in.weapon : game.player.pending) + d + 3) % 3;
        else if (menu.panel == Panel::Settings && menu.hover >= 0)
            handle(menu.adjust(-d));
        else
            menu.move(d);
    }
}
void App::events() {
    SDL_Event ev;
    while (SDL_PollEvent(&ev))
        event(ev);
}
void App::update(float dt) {
    menu.tick(dt);
    if (menu.live()) {
        accumulator += std::min(dt, .126f);
        while (accumulator >= tickSeconds) {
            Input command = in;
            command.gamepad = menu.gamepad;
            pad.apply(command, game);
            game.step(command);
            in.edges();
            accumulator -= tickSeconds;
            if (game.finished) {
                menu.result = game.result;
                menu.show(Panel::Debrief);
                menu.layout(canvas);
                syncMouse();
                break;
            }
        }
    }
    const auto& o = menu.profile.opt;
    bool title = !menu.live() && !menu.paused();
    audio.control((o.muted || !hasFocus) ? 0.f : o.volume * .01f, title,
                  menu.live() && game.player.alive() ? sat((43 - game.player.health) * .04f) : 0.f,
                  menu.live() ? game.rotorVolume : 0, menu.live() ? sat(game.engaged * .42f) : 0.f);
    if (menu.changed)
        audio.play({Sfx::Move});
    if (menu.click && !menu.live())
        audio.play({Sfx::Confirm});
    menu.changed = menu.click = false;
    for (auto s : game.audio)
        audio.play(s);
    game.audio.clear();
}
void App::draw() {
    bool preview = menu.panel == Panel::Arena;
    bool scene = menu.live() || menu.paused() || preview;
    if (preview) {
        auto& map = arenas[menu.previewArea()];
        frame.clear();
        frame.time = menu.time;
        frame.lighting = map.lighting;
        float pan = sinf(menu.time * .21f);
        V3 eye = map.camera + right(map.yaw * deg) * (1.6f * pan) + Z * (.28f * cosf(menu.time * .27f));
        frame.view = {face(eye, (map.yaw - 3 * pan) * deg, map.pitch * deg), 52 * deg, canvas.w / canvas.h};
        world.draw(frame, {}, menu.time);
    } else if (scene)
        game.draw(frame, models, canvas.w / canvas.h);
    if (scene)
        renderer.render(frame, canvas, menu.profile.opt.quality);
    canvas.start(!scene);
    if (menu.live()) {
        Input shown = in;
        shown.tab |= pad.score;
        shown.gamepad = menu.gamepad;
        game.hud(canvas, frame, shown);
    } else
        menu.draw(canvas);
    if (menu.profile.opt.fps)
        canvas.shadowText(Mono, str("%.0f FPS", fps), canvas.w - 22, 11, 12, 0xa3edbb, .62f, 1);
    canvas.finish();
    frames++;
}
void App::loop() {
    using namespace std::chrono;
    auto last = steady_clock::now();
    while (running) {
        auto start = steady_clock::now();
        float dt = duration<float>(start - last).count();
        last = start;
        events();
        if (!running)
            break;
        if (dt > 0)
            fps = mix(fps, 1.f / dt, response(2.87f, dt));
        update(std::min(.149f, dt));
        if (!hasFocus && !repaint && !menu.live()) {
            SDL_Delay(46);
            continue;
        }
        draw();
        SDL_GL_SwapWindow(window);
        repaint = false;
        // Bound the uncapped loop even when compositors ignore the swap interval.
        int maxFrames = menu.live() ? 240 : 60;
        std::this_thread::sleep_until(start + microseconds(1000000 / maxFrames));
    }
    menu.profile.save();
}
} // namespace dl
