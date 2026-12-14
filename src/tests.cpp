#include "app.hpp"
#include <filesystem>
#include <queue>
#include <stdexcept>

namespace dl {
void App::smokeTest(const std::string& captures) {
    auto expect = [](bool value, const char* what) {
        if (!value)
            throw std::runtime_error(std::string("Failed test: ") + what);
    };
    if (!captures.empty())
        std::filesystem::create_directories(captures);
    auto shot = [&](const std::string& name) {
        draw();
        glFinish();
        checkGL(name.c_str());
        if (!captures.empty())
            saveFrame(captures + "/" + name + ".webp", canvas.pixelsX, canvas.pixelsY);
        SDL_GL_SwapWindow(window);
    };
    auto wait = [&](float seconds) {
        int n = int(roundf(seconds * 60));
        for (int i = 0; i < n; i++)
            update(1.f / 60.f);
    };
    auto key = [&](SDL_Keycode k, bool down = true) {
        SDL_Event e{};
        e.type = down ? SDL_KEYDOWN : SDL_KEYUP;
        e.key.keysym.sym = k;
        e.key.keysym.scancode = SDL_GetScancodeFromKey(k);
        event(e);
    };
    auto tap = [&](SDL_Keycode k) {
        key(k);
        key(k, false);
    };
    auto mouse = [&](int dx, int dy) {
        SDL_Event e{};
        e.type = SDL_MOUSEMOTION;
        e.motion.xrel = dx;
        e.motion.yrel = dy;
        event(e);
    };
    auto button = [&](int k, bool down = true) {
        SDL_Event e{};
        e.type = down ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
        e.button.button = k;
        event(e);
    };
    auto choose = [&](int n) {
        menu.layout(canvas);
        expect(n >= 0 && n < int(menu.items.size()), "valid menu item");
        auto r = menu.items[n].area;
        int w, h;
        SDL_GetWindowSize(window, &w, &h);
        SDL_Event e{};
        e.type = SDL_MOUSEBUTTONDOWN;
        e.button.button = SDL_BUTTON_LEFT;
        e.button.x = int((r.x + r.w * .5f) * w / canvas.w);
        e.button.y = int((r.y + r.h * .5f) * h / canvas.h);
        event(e);
        e.type = SDL_MOUSEBUTTONUP;
        event(e);
    };
    // Walkable high and low surfaces must all connect within their own sector.
    std::vector<bool> seen(world.nodes.size(), false);
    for (auto p : {deployment, V3{0, 46, 0}, V3{0, 98, 0}}) {
        std::queue<int> q;
        q.push(world.nearest(p));
        while (!q.empty()) {
            int k = q.front();
            q.pop();
            if (seen[k])
                continue;
            seen[k] = true;
            auto& node = world.nodes[k];
            for (int i = 0; i < node.count; i++)
                q.push(node.edge[i]);
        }
    }
    expect(std::count(seen.begin(), seen.end(), false) == 0, "all navigation points reachable");
    expect(!world.visible({0, 40, 1.62f}, {0, 44, 1.62f}), "closed gate blocks line of sight");
    expect(world.visible({0, 40, 5.59f}, {0, 40.5f, 5.59f}), "clear sight line");
    printf("PASS  %zu walkable points and %zu solid objects\n", seen.size(), world.solids.size());
    Audio samples;
    expect(samples.test(), "sound synthesis");
    printf("PASS  %d synthesized effects, stereo mix and output range\n", int(Sfx::Count));
    wait(.25f);
    shot("01-title");
    tap(SDLK_F1);
    expect(menu.panel == Panel::Controls, "open controls");
    shot("02-controls");
    tap(SDLK_ESCAPE);
    choose(4);
    expect(menu.panel == Panel::Settings, "open settings");
    shot("03-settings");
    tap(SDLK_RIGHT);
    expect(menu.profile.opt.sensitivity == 55, "adjust sensitivity");
    tap(SDLK_LEFT);
    tap(SDLK_ESCAPE);
    tap(SDLK_m);
    expect(menu.profile.opt.muted, "mute");
    tap(SDLK_m);
    tap(SDLK_RETURN);
    expect(menu.live() && captured && game.mode == Mode::Campaign, "enter campaign");
    wait(1.6f);
    shot("04-motor-pool");
    expect(game.bots.size() == 6, "starting patrol");
    mouse(-30, 15);
    expect(game.player.yaw < 0 && game.player.pitch < 0, "mouse look");
    button(SDL_BUTTON_RIGHT);
    wait(.25f);
    expect(game.player.ads > .99f, "aim down sights");
    shot("05-aim");
    button(SDL_BUTTON_LEFT);
    wait(.22f);
    button(SDL_BUTTON_LEFT, false);
    button(SDL_BUTTON_RIGHT, false);
    expect(game.shots == 3 && game.hits > 0 && game.kills > 0, "automatic fire hits first target");
    shot("06-hit");
    tap(SDLK_r);
    wait(.48f);
    expect(game.player.loading > 0, "manual reload");
    shot("07-reload");
    wait(1.18f);
    expect(game.player.mag[0] == 30 && game.player.reserve[0] == 177, "reserve accounting");
    key(SDLK_w);
    key(SDLK_LSHIFT);
    wait(.53f);
    expect(game.player.p.y > 7.f, "sprint");
    key(SDLK_c);
    wait(.17f);
    expect(game.player.slide > 0 && game.player.crouch > .5f, "slide");
    key(SDLK_c, false);
    key(SDLK_w, false);
    key(SDLK_LSHIFT, false);
    tap(SDLK_SPACE);
    wait(.17f);
    expect(game.player.p.z > .2f, "jump");
    tap(SDLK_g);
    wait(.39f);
    expect(game.player.grenades == 1 && game.pulses.size() == 1, "pulse grenade");
    tap(SDLK_ESCAPE);
    expect(menu.panel == Panel::Pause && !captured, "pause");
    float frozen = game.time;
    wait(.45f);
    expect(game.time == frozen, "paused simulation");
    shot("08-pause");
    tap(SDLK_ESCAPE);
    wait(.33f);
    expect(game.time > frozen, "resume");
    tap(SDLK_3);
    wait(.45f);
    expect(game.player.weapon == Vantage, "weapon switch");
    SDL_Event blur{};
    blur.type = SDL_WINDOWEVENT;
    blur.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
    event(blur);
    expect(menu.panel == Panel::Pause && !captured, "focus loss pauses");
    blur.window.event = SDL_WINDOWEVENT_FOCUS_GAINED;
    event(blur);
    choose(4);
    expect(menu.panel == Panel::Home, "return to title");
    printf("PASS  menus, movement, mouse aim, hits, reload, slide, jump, grenade, weapons and pause\n");
    choose(1);
    expect(menu.panel == Panel::Arena && menu.selected == 1, "team map selection");
    shot("09a-yard-preview");
    tap(SDLK_UP);
    shot("09b-pool-preview");
    tap(SDLK_DOWN);
    tap(SDLK_RETURN);
    wait(5.8f);
    expect(menu.live() && game.mode == Mode::Team && game.bots.size() == 9, "5v5 match");
    shot("09-team");
    key(SDLK_TAB);
    shot("10-scoreboard");
    key(SDLK_TAB, false);
    for (int i = 0; i < 1000 && menu.live() && !game.replayPlaying(); i++)
        wait(.1f);
    expect(game.replayPlaying() && game.killer >= 0, "downed by a bot starts replay");
    wait(1.45f);
    shot("10b-replay");
    expect(!frame.hand.list.empty(), "replay perspective");
    wait(304);
    expect(menu.panel == Panel::Debrief && game.finished, "team match ends");
    expect(game.squad[0] > 0 && game.squad[1] > 0, "both teams score");
    shot("11-result");
    printf("PASS  team match %d-%d after %.1f seconds, %d player deaths\n", game.squad[0], game.squad[1],
           game.elapsed, game.deaths);
    choose(1);
    choose(2);
    choose(1);
    expect(menu.live() && game.mode == Mode::Control && game.bots.size() == 9, "zone control match");
    wait(7.1f);
    shot("11a-zone");
    wait(33.4f);
    expect(game.zoneIndex == 1, "zone rotation");
    wait(265.f);
    expect(menu.panel == Panel::Debrief && game.squad[0] + game.squad[1] > 0, "control match scores and ends");
    printf("PASS  zone control %d-%d after %.1f seconds\n", game.squad[0], game.squad[1], game.elapsed);
    choose(1);
    choose(3);
    expect(menu.panel == Panel::Arena && menu.selected == 2, "survival map selection");
    shot("11b-deck-preview");
    choose(2);
    wait(4.75f);
    expect(game.mode == Mode::Survival && game.wave == 1 && game.hostileCount() > 0, "survival wave");
    shot("12-survival");
    wait(75);
    expect(menu.panel == Panel::Debrief, "survival defeat");
    choose(0);
    expect(menu.live() && game.deaths == 0 && game.shots == 0, "restart resets round");
    tap(SDLK_ESCAPE);
    choose(4);
    for (int mode = 1; mode <= 3; mode++)
        for (int z = 0; z < 3; z++) {
            choose(mode);
            choose(z);
            expect(menu.live() && game.mode == Mode(mode) && game.region == z, "selected arena");
            wait(4.1f);
            expect(area(game.player.p.y) == z && world.free(game.player.p), "player in selected arena");
            for (auto& a : game.bots)
                expect(area(a.p.y) == z, "bot in selected arena");
            if (mode == 1 && z == 0)
                shot("13-sandstorm");
            tap(SDLK_ESCAPE);
            choose(1);
            expect(game.region == z && game.elapsed == 0, "retry same arena");
            tap(SDLK_ESCAPE);
            choose(4);
        }
    printf("PASS  all nine arcade mode and map combinations, including restarts\n");
    auto controller = [&](int buttonID, bool down = true) {
        SDL_Event e{};
        e.type = down ? SDL_CONTROLLERBUTTONDOWN : SDL_CONTROLLERBUTTONUP;
        e.cbutton.which = -1;
        e.cbutton.button = Uint8(buttonID);
        event(e);
    };
    auto axis = [&](int id, float value) {
        SDL_Event e{};
        e.type = SDL_CONTROLLERAXISMOTION;
        e.caxis.which = -1;
        e.caxis.axis = Uint8(id);
        e.caxis.value = Sint16(32767 * value);
        event(e);
    };
    controller(SDL_CONTROLLER_BUTTON_Y);
    expect(menu.panel == Panel::Controls && menu.gamepad, "controller prompts");
    shot("14-pad");
    controller(SDL_CONTROLLER_BUTTON_B);
    controller(SDL_CONTROLLER_BUTTON_A);
    expect(menu.live() && game.mode == Mode::Campaign, "gamepad selection");
    axis(SDL_CONTROLLER_AXIS_LEFTY, -1);
    controller(SDL_CONTROLLER_BUTTON_LEFTSTICK);
    axis(SDL_CONTROLLER_AXIS_RIGHTX, .45f);
    wait(.31f);
    expect(game.player.p.y > 5.8f && game.player.run > .75f && game.player.yaw > .1f, "pad sticks and sprint");
    axis(SDL_CONTROLLER_AXIS_LEFTY, 0);
    axis(SDL_CONTROLLER_AXIS_RIGHTX, 0);
    axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT, .82f);
    wait(.33f);
    axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 1);
    wait(.1667f);
    expect(game.player.ads > .98f && game.shots > 0, "controller triggers");
    axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 0);
    controller(SDL_CONTROLLER_BUTTON_Y);
    wait(.4f);
    expect(game.player.weapon == Ember, "cycle on pad");
    controller(SDL_CONTROLLER_BUTTON_START);
    expect(menu.panel == Panel::Pause, "controller pause");
    controller(SDL_CONTROLLER_BUTTON_START);
    expect(menu.live() && !pad.aim && !pad.sprint, "clear controller after pause");
    SDL_Event unplug{};
    unplug.type = SDL_CONTROLLERDEVICEREMOVED;
    unplug.cdevice.which = -1;
    event(unplug);
    expect(menu.panel == Panel::Pause && !menu.gamepad, "pause on controller removal");
    choose(4);
    printf("PASS  simulated gamepad input, navigation, actions and unplug pause\n");
    choose(5);
    expect(menu.panel == Panel::Exit, "exit confirmation");
    choose(0);
    expect(menu.panel == Panel::Home, "exit canceled");
    printf("PASS  survival, debrief, retry, return to menu, close confirmation\n");
    expect(menu.profile.path.empty(), "smoke test never writes user settings");
    printf("PASS  %d native frames including all modes\n", frames);
}
} // namespace dl
