#include "menu.hpp"
#include "world.hpp"
#include <fstream>
#include <utility>

namespace dl {
constexpr Color orange = 0xff812c, cream = 0xf6f4eb, dim = 0xbdc6c4, ink = 0x10171a;
static const char* skills[] = {"RECRUIT", "REGULAR", "VETERAN"};
static const char* places[] = {"Motor pool", "Signal yard", "Flight deck", "Extraction"};
enum Icon {
    Campaign,
    Team,
    Skull,
    Gear,
    Power,
    Resume,
    Retry,
    Keyboard,
    Home,
    Chevron,
    Skill,
    Sound,
    Full,
    Pin,
    Trophy,
    Check
};

void Settings::limit() {
    stickSensitivity = clamp(stickSensitivity, 5, 120);
    sensitivity = clamp(sensitivity, 5, 150);
    fov = clamp(fov, 75, 115);
    volume = clamp(volume, 0, 100);
    shake = clamp(shake, 0, 100);
    quality = clamp(quality, 0, 2);
    difficulty = clamp(difficulty, 0, 2);
}
void Profile::load() {
    char* name = SDL_GetPrefPath("Outpost", "Dustline");
    if (!name)
        return;
    path = std::string(name) + "profile.txt";
    SDL_free(name);
    std::ifstream f(path);
    std::string id;
    Profile next;
    Settings& v = next.opt;
    if (!(f >> id) || id != "DUSTLINE_1")
        return;
    if (!(f >> v.difficulty >> v.sensitivity >> v.fov >> v.volume >> v.shake >> v.quality >> v.fullscreen >>
          v.vsync >> v.invert >> v.muted >> v.fps))
        return;
    if (!(f >> next.checkpoint >> next.checkpointSkill >> next.checkpointKills >> next.checkpointScore >>
          next.checkpointShots >> next.checkpointHits >> next.record >> next.wave >> next.wins >>
          next.bestMission))
        return;
    // Optional extension for profiles created before controller support.
    int sensitivity;
    if (f >> sensitivity) {
        v.stickSensitivity = sensitivity;
        bool playback;
        if (f >> playback)
            v.replays = playback;
    }
    v.limit();
    next.checkpoint = clamp(next.checkpoint, 0, 3);
    next.checkpointSkill = clamp(next.checkpointSkill, 0, 2);
    next.checkpointKills = clamp(next.checkpointKills, 0, 300);
    next.checkpointScore = clamp(next.checkpointScore, 0, 500000);
    next.checkpointShots = clamp(next.checkpointShots, 0, 500000);
    next.checkpointHits = clamp(next.checkpointHits, 0, next.checkpointShots);
    next.path = path;
    *this = next;
}
void Profile::save() const {
    if (path.empty())
        return;
    std::string tmp = path + ".tmp";
    std::ofstream f(tmp);
    if (!f)
        return;
    auto& v = opt;
    f << "DUSTLINE_1\n"
      << v.difficulty << " " << v.sensitivity << " " << v.fov << " " << v.volume << " " << v.shake << " "
      << v.quality << " " << v.fullscreen << " " << v.vsync << " " << v.invert << " " << v.muted << " " << v.fps
      << "\n"
      << checkpoint << " " << checkpointSkill << " " << checkpointKills << " " << checkpointScore << " "
      << checkpointShots << " " << checkpointHits << "\n"
      << record << " " << wave << " " << wins << " " << bestMission << "\n"
      << v.stickSensitivity << " " << v.replays << "\n";
    f.close();
    if (f)
        std::rename(tmp.c_str(), path.c_str());
}

void insignia(Canvas& c, float x, float y, float h, Color color) {
    for (int i = 0; i < 3; i++) {
        float a = x + i * h * .66f, b = h * .46f;
        c.quad({a, y + h}, {a + b, y + h}, {a + b * 2, y}, {a + b, y}, color, 5);
    }
}
// A cut, condensed wordmark made from straight strokes with chipped print.
void wordmark(Canvas& c, float x, float y, float h, Color color) {
    float k = h / 100;
    auto box = [&](float l, float t, float r, float b) {
        c.rect(x + l * k, y + t * k, (r - l) * k, (b - t) * k, color, 3);
    };
    auto q = [&](float a, float b, float d, float e, float f, float g, float i, float j) {
        c.quad({x + a * k, y + b * k}, {x + d * k, y + e * k}, {x + f * k, y + g * k}, {x + i * k, y + j * k},
               color, 3);
    };
    box(0, 0, 17, 100);
    box(17, 0, 34, 16);
    box(17, 84, 34, 100);
    q(34, 0, 51, 13, 51, 87, 34, 100);
    x += 57 * k;
    box(0, 0, 17, 84);
    box(34, 0, 51, 84);
    q(0, 84, 51, 84, 39, 100, 12, 100);
    x += 57 * k;
    q(0, 12, 13, 0, 39, 0, 51, 12);
    box(0, 12, 51, 16);
    box(34, 16, 51, 32);
    box(0, 16, 17, 39);
    q(0, 39, 17, 39, 51, 52, 34, 59);
    q(0, 39, 34, 59, 34, 65, 0, 51);
    box(34, 52, 51, 84);
    box(0, 68, 17, 84);
    box(0, 84, 51, 88);
    q(0, 88, 51, 88, 39, 100, 12, 100);
    x += 56 * k;
    box(0, 0, 51, 16);
    box(17, 16, 34, 100);
    x += 56 * k;
    box(0, 0, 17, 100);
    box(17, 84, 44, 100);
    x += 49 * k;
    box(0, 0, 17, 100);
    x += 23 * k;
    box(0, 0, 15, 100);
    box(37, 0, 52, 100);
    q(15, 0, 37, 59, 37, 100, 15, 41);
    x += 58 * k;
    box(0, 0, 17, 100);
    box(17, 0, 46, 16);
    box(17, 42, 41, 58);
    box(17, 84, 46, 100);
}

static void icon(Canvas& c, int which, V2 p, float size, Color col) {
    float k = size / 24;
    auto v = [&](float x, float y) { return p + V2{x, y} * k; };
    auto l = [&](float x, float y, float a, float b, float w = 2) { c.line(v(x, y), v(a, b), w * k, col); };
    auto r = [&](float x, float y, float a, float b) { c.rect(p.x + x * k, p.y + y * k, a * k, b * k, col); };
    auto ring = [&](float rad, float w, float a = 0, float b = tau) {
        c.arc(p, rad * k, w * k, a, b, col, 32);
    };
    auto arrow = [&](float x, float y, float z) {
        l(x, y, x + z, y + z, 2.2f);
        l(x, y + z * 2, x + z, y + z, 2.2f);
    };
    switch (which) {
        case Campaign:
            l(-10, -7, 0, -11, 2.5);
            l(0, -11, 10, -7, 2.5);
            l(-9, -7, -9, 2);
            l(9, -7, 9, 2);
            l(-9, 1, -6, 7);
            l(9, 1, 6, 7);
            l(-6, 6, 0, 11, 2.3);
            l(6, 6, 0, 11, 2.3);
            l(-6, 0, 0, -4, 2.5);
            l(0, -4, 6, 0, 2.5);
            l(-6, 4, 0, 0, 2.5);
            l(0, 0, 6, 4, 2.5);
            break;
        case Team:
            for (float i : {-7.f, 7.f}) {
                c.disc(v(i, -2), 3 * k, col, 12);
                r(i - 3, 2, 6, 5);
            }
            c.disc(v(0, -6), 4 * k, col, 16);
            c.cut({p.x - 5 * k, p.y, 10 * k, 10 * k}, 2 * k, col);
            r(-12, 4, 2, 3);
            r(10, 4, 2, 3);
            break;
        case Skull:
            c.diamond(p, 12 * k, 2.2f * k, col);
            c.diamond(p, 7 * k, 2 * k, col);
            r(-1.5, -1.5, 3, 3);
            break;
        case Gear:
            ring(8.8, 4);
            ring(4.8, 1);
            for (int i = 0; i < 8; i++) {
                float a = tau * i / 8;
                l(cosf(a) * 7, sinf(a) * 7, cosf(a) * 11.2f, sinf(a) * 11.2f, 4);
            }
            break;
        case Power:
            ring(10.4, 2.6, -1.05f, pi + 1.05f);
            l(0, -11, 0, 1, 2.7);
            break;
        case Resume: c.tri(v(-6, -10), v(10, 0), v(-6, 10), col); break;
        case Retry:
            ring(10, 2.5, -pi * .79f, pi * .9f);
            c.tri(v(-10, -11), v(-10, -2), v(-1, -2), col);
            break;
        case Keyboard:
            c.border({p.x - 12 * k, p.y - 8 * k, 24 * k, 16 * k}, 2 * k, col);
            for (int row = 0; row < 2; row++)
                for (int j = 0; j < 5; j++)
                    r(-9 + j * 4, -5 + row * 4, 2, 2);
            r(-6, 3, 12, 1.7);
            break;
        case Home:
            l(-11, -1, 0, -10);
            l(11, -1, 0, -10);
            r(-8, -1, 6, 10);
            r(2, -1, 6, 10);
            r(-3, -1, 6, 4);
            break;
        case Chevron: arrow(-3, -6, 6); break;
        case Skill:
            for (int i = 0; i < 3; i++)
                r(-9 + 7 * i, 4 - 6 * i, 4, 5 + 6 * i);
            break;
        case Sound:
            r(-11, -4, 6, 8);
            c.quad(v(-5, -4), v(1, -9), v(1, 9), v(-5, 4), col);
            ring(7, 1.6, -.78, .78);
            ring(11, 1.8, -.78, .78);
            break;
        case Full:
            for (float i : {-1.f, 1.f})
                for (float j : {-1.f, 1.f}) {
                    l(i * 10, j * 3, i * 10, j * 9);
                    l(i * 11, j * 9, i * 4, j * 9);
                }
            break;
        case Pin:
            ring(8, 1.8);
            ring(2.6, 2.6);
            for (float i : {-1.f, 1.f}) {
                l(i * 6, 0, i * 12, 0, 1.5);
                l(0, i * 6, 0, i * 12, 1.5);
            }
            break;
        case Trophy:
            c.diamond(p, 12 * k, 2 * k, col);
            c.disc(p, 4 * k, col, 6);
            break;
        case Check:
            l(-10, 0, -3, 7, 3);
            l(-4, 7, 10, -7, 3);
            break;
    }
}
void keycap(Canvas& c, float x, float y, const std::string& key, const std::string& label, Color tint,
            float size) {
    float width = std::max(26.f, 16 + textWidth(Mono, key, size, .45f)), h = size + 13;
    c.border({x, y, width, h}, 1.35f, tint.fade(.7f));
    c.rect(x, y, width, h, tint.fade(.075f));
    c.text(Mono, key, x + width * .5f, y + 6.5f, size, tint, .45f, .5f);
    if (!label.empty())
        c.text(Bold, label, x + width + 11, y + 6.5f, size, tint, 1.2f);
}
void Menu::show(Panel p) {
    if (p == Panel::Settings || p == Panel::Controls)
        backTo = panel;
    if (p == Panel::Exit)
        beforeExit = panel;
    panel = p;
    selected = 0;
    age = 0;
    hover = -1;
    highlight = 0;
    click = true;
    mouser = false;
    shortcut = SDLK_UNKNOWN;
}
void Menu::tick(float dt) {
    time += dt;
    age += dt;
    highlight += dt;
}
void Menu::layout(const Canvas& c) {
    items.clear();
    float x = c.w * .064f, y = (c.h - 900) * .5f;
    auto add = [&](float yy, const std::string& title, int sym, float width = 425, float height = 58) {
        items.push_back({{x, y + yy, width, height}, title, sym});
    };
    switch (panel) {
        case Panel::Home:
            add(336, "CAMPAIGN", Campaign, 425, 53);
            add(395, "TEAM DEATHMATCH", Team, 425, 53);
            add(454, "ZONE CONTROL", Pin, 425, 53);
            add(513, "SURVIVAL", Skull, 425, 53);
            add(572, "SETTINGS", Gear, 425, 53);
            add(631, "EXIT GAME", Power, 425, 53);
            add(700, "DIFFICULTY", Skill, 425, 46);
            break;
        case Panel::Pause:
            add(342, "RESUME", Resume);
            add(407, mode == Mode::Campaign ? "RETRY CHECKPOINT" : "RESTART MATCH", Retry);
            add(472, "CONTROLS", Keyboard);
            add(537, "SETTINGS", Gear);
            add(602, "MAIN MENU", Home);
            break;
        case Panel::Debrief:
            add(576, mode == Mode::Campaign && !result.won ? "RETRY CHECKPOINT" : "PLAY AGAIN", Retry);
            add(641, "MAIN MENU", Home);
            break;
        case Panel::Settings: {
            int i = 0;
            for (const char* s : {"Mouse sensitivity", "Field of view", "Master volume", "Camera shake",
                                  "Graphics", "Fullscreen", "Vertical sync", "Invert look Y", "Show frame rate",
                                  "Stick sensitivity", "Elimination replay", "Back"}) {
                add(184 + 49 * i, s, i, 645, 45);
                i++;
            }
            break;
        }
        case Panel::Controls: add(732, "BACK", Home, 230, 49); break;
        case Panel::Campaign:
            add(437, "CONTINUE", Resume);
            add(502, "NEW MISSION", Campaign);
            add(567, "BACK", Home);
            break;
        case Panel::Arena:
            for (int i = 0; i < 3; i++)
                add(388 + 65 * i, arenas[i].name, Pin);
            add(612, "BACK", Home);
            break;
        case Panel::Exit:
            add(464, "BACK", Home);
            add(529, "EXIT GAME", Power);
            break;
        case Panel::Play: break;
    }
    if (selected >= int(items.size()))
        selected = 0;
}
void Menu::pointer(const Canvas& c, V2 pos) {
    layout(c);
    cursor = pos;
    mouser = true;
    hover = -1;
    shortcut = SDLK_UNKNOWN;
    float dx = cursor.x - c.w * .064f;
    if (pos.y > c.h - 66 && pos.y < c.h - 19 && dx >= 0) {
        if (dx < 147)
            shortcut = panel == Panel::Home ? SDLK_RETURN : SDLK_ESCAPE;
        if (dx >= 162 && dx < 320) {
            if (panel == Panel::Home || panel == Panel::Pause)
                shortcut = SDLK_F1;
            if (panel == Panel::Arena)
                shortcut = SDLK_RETURN;
        }
        if (c.w > 1200 && dx >= 329 && dx < 520)
            shortcut = SDLK_F11;
        if (dx >= (c.w > 1200 ? 526 : 330) && dx < (c.w > 1200 ? 661 : 466))
            shortcut = SDLK_m;
    }
    for (size_t i = 0; i < items.size(); i++)
        if (items[i].area.contains(pos)) {
            hover = int(i);
            if (selected != hover) {
                highlight = 0;
                changed = true;
                selected = hover;
            }
            break;
        }
}
void Menu::move(int delta) {
    if (items.empty())
        return;
    int n = int(items.size());
    selected = (selected + delta + n) % n;
    mouser = false;
    highlight = 0;
    changed = true;
    hover = -1;
}
Action Menu::launch(Mode newMode, int checkpoint) {
    startAt = checkpoint;
    mode = newMode;
    show(Panel::Play);
    return Action::Deploy;
}
Action Menu::adjust(int dir) {
    auto& o = profile.opt;
    changed = true;
    if (panel == Panel::Home) {
        o.difficulty = (o.difficulty + dir + 3) % 3;
        return Action::Apply;
    }
    if (panel != Panel::Settings)
        return Action::None;
    switch (selected) {
        case 0: o.sensitivity += dir * 5; break;
        case 1: o.fov += dir * 5; break;
        case 2:
            o.volume += dir * 5;
            o.muted = false;
            break;
        case 3: o.shake += dir * 5; break;
        case 4: o.quality = (o.quality + dir + 3) % 3; break;
        case 5: o.fullscreen = !o.fullscreen; return Action::Screen;
        case 6: o.vsync = !o.vsync; break;
        case 7: o.invert = !o.invert; break;
        case 8: o.fps = !o.fps; break;
        case 9: o.stickSensitivity += dir * 5; break;
        case 10: o.replays = !o.replays; break;
        default: return Action::None;
    }
    o.limit();
    return Action::Apply;
}
Action Menu::activate(int button) {
    if (button && shortcut != SDLK_UNKNOWN)
        return key(shortcut);
    if (button && hover < 0)
        return Action::None;
    click = true;
    switch (panel) {
        case Panel::Home:
            if (selected == 0) {
                if (profile.checkpoint > 0)
                    show(Panel::Campaign);
                else
                    return launch(Mode::Campaign);
            } else if (selected >= 1 && selected <= 3) {
                mode = Mode(selected);
                arena = mode == Mode::Team ? 1 : mode == Mode::Control ? 0 : 2;
                show(Panel::Arena);
                selected = arena;
            } else if (selected == 4)
                show(Panel::Settings);
            else if (selected == 5)
                show(Panel::Exit);
            else
                return adjust(button && cursor.x < items.back().area.x + 285 ? -1 : 1);
            break;
        case Panel::Arena:
            if (selected == 3)
                return leave();
            arena = selected;
            return launch(mode);
        case Panel::Campaign:
            if (selected < 2)
                return launch(Mode::Campaign, selected == 0 ? profile.checkpoint : 0);
            return leave();
        case Panel::Settings:
            if (selected == 11)
                return leave();
            return adjust(button && cursor.x < items[selected].area.x + 520 ? -1 : 1);
        case Panel::Controls: return leave();
        case Panel::Pause:
            if (selected == 0)
                return leave();
            if (selected == 1) {
                show(Panel::Play);
                return Action::Retry;
            }
            if (selected == 2)
                show(Panel::Controls);
            else if (selected == 3)
                show(Panel::Settings);
            else {
                show(Panel::Home);
                return Action::ReturnHome;
            }
            break;
        case Panel::Debrief:
            if (selected == 0) {
                if (mode == Mode::Campaign && !result.won) {
                    show(Panel::Play);
                    return Action::Retry;
                }
                return launch(mode);
            }
            return leave();
        case Panel::Exit:
            if (selected == 1)
                return Action::Quit;
            return leave();
        default: break;
    }
    return Action::None;
}
Action Menu::leave() {
    switch (panel) {
        case Panel::Controls:
        case Panel::Settings: show(backTo); break;
        case Panel::Pause: show(Panel::Play); return Action::Resume;
        case Panel::Play: show(Panel::Pause); break;
        case Panel::Exit: show(beforeExit); break;
        case Panel::Arena:
            show(Panel::Home);
            selected = int(mode);
            break;
        case Panel::Home: show(Panel::Exit); break;
        case Panel::Debrief: show(Panel::Home); return Action::ReturnHome;
        default: show(Panel::Home); break;
    }
    return Action::None;
}
Action Menu::key(SDL_Keycode code) {
    if (code == SDLK_F11) {
        profile.opt.fullscreen = !profile.opt.fullscreen;
        return Action::Screen;
    }
    if (code == SDLK_m) {
        profile.opt.muted = !profile.opt.muted;
        return Action::Audio;
    }
    if (code == SDLK_ESCAPE || (code == SDLK_p && (panel == Panel::Pause || live())))
        return leave();
    if (live())
        return Action::None;
    if (code == SDLK_F1 || code == SDLK_SLASH) {
        if (panel == Panel::Controls)
            return leave();
        if (panel == Panel::Home || panel == Panel::Pause)
            show(Panel::Controls);
    }
    if (code == SDLK_UP || code == SDLK_w)
        move(-1);
    if (code == SDLK_DOWN || code == SDLK_s)
        move(1);
    if (code == SDLK_LEFT || code == SDLK_a)
        return adjust(-1);
    if (code == SDLK_RIGHT || code == SDLK_d)
        return adjust(1);
    if (code == SDLK_SPACE || code == SDLK_RETURN || code == SDLK_KP_ENTER)
        return activate();
    return Action::None;
}
} // namespace dl
namespace dl {
static void selector(Canvas& c, Rect r, const std::string& value, Color col, float w) {
    float x = r.x + r.w - w - 30, y = r.y + r.h * .5f;
    for (float j : {-1.f, 1.f}) {
        float m = x + w * .5f + j * w * .5f;
        c.line({m - j * 5, y - 6}, {m, y}, 2, col);
        c.line({m, y}, {m - j * 5, y + 6}, 2, col);
    }
    c.text(Bold, value, x + w * .5f, y - 7, 14, col, 1.5f, .5f);
}
void Menu::draw(Canvas& c) {
    layout(c);
    float x = c.w * .064f, y = (c.h - 900) * .5f;
    auto& o = profile.opt;
    bool main = panel == Panel::Home;
    bool preview = panel == Panel::Arena;
    if (!paused() && !preview) {
        c.artBackground(sinf(time * .2f) * 4, cosf(time * .16f) * 1.5f);
        c.gradient(0, 0, c.w * .64f, c.h, {0x031013, .46f}, {0x071012, 0});
        if (c.w < 1320)
            c.gradient(0, 0, 760, c.h, {0x041011, .83f}, {0x071013, 0});
        c.gradient(0, c.h * .63f, c.w, c.h * .37f, {0x080f10, 0}, {0x03080a, .88f}, true);
        Rand rng{132313};
        for (int i = 0; i < 145; i++) {
            float s = rng.next(), a = periodic(rng.next() + time * (.006f + .005f * s), 1);
            float b = periodic(rng.next() + 32 - time * (.004f + .022f * s), 1);
            V2 p{c.w * a, c.h * b + 11 * sinf(time * .65f + s * 32)};
            if (a < .32f || b < 0)
                continue;
            float blink = sq(sinf(i * 432 + time * (s + .55f)));
            Color col{0xffb062, blink * (b * .65f + .08f)};
            c.glow(p, 4 * s + 1, col.fade(.25f));
            c.line(p, p + V2{2 + 4 * s, -1 - 2 * s}, 1 + s, col);
        }
    }
    if (preview) {
        c.gradient(0, 0, std::max(900.f, c.w * .71f), c.h, {0x030b10, .99f}, {0x020910, 0});
        c.gradient(0, 0, std::max(682.f, c.w * .48f), c.h, {0x030b10, .92f}, {0x030b10, .01f});
        c.gradient(0, c.h * .6f, c.w, c.h * .4f, {0x030b10, 0}, {0x030b10, .95f}, true);
    } else if (!main) {
        c.rect(0, 0, c.w, c.h, Color(0x030909, paused() ? .56f : .47f));
        c.gradient(0, 0, std::max(c.w * .78f, 950.f), c.h, {0x061012, .97f}, {0x061012, .02f});
    }
    auto subtitle = [&](float yy, const std::string& title) {
        insignia(c, x, y + yy, 19, orange);
        c.text(Bold, title, x + 59, y + yy + 2, 15, cream, 4);
    };
    if (main) {
        subtitle(126, "OPERATION GLASS SKY");
        wordmark(c, x, y + 173, 128, cream);
    }
    if (panel == Panel::Settings || panel == Panel::Controls) {
        subtitle(64, "DUSTLINE");
        c.text(Display, panel == Panel::Settings ? "SETTINGS" : "CONTROLS", x, y + 110, 52, cream, 1);
    }
    if (panel == Panel::Pause) {
        subtitle(142, modeName(mode));
        c.text(Display, "PAUSED", x, y + 196, 90, cream);
    }
    if (preview) {
        subtitle(158, modeName(mode));
        c.text(Display, "SELECT MAP", x, y + 207, 68, cream, 0, 0, .94f);
        c.text(Bold,
               mode == Mode::Team      ? "5 VS 5   /   FIRST TO 30"
               : mode == Mode::Control ? "5 VS 5   /   HOLD THE MOVING ZONE"
                                       : "SOLO   /   ENDLESS WAVES",
               x, y + 316, 14, dim, 1.85f);
        int idx = previewArea();
        auto& selectedArena = arenas[idx];
        float rightX = c.w - x;
        c.shadowText(Mono, str("0%d   /   %s", idx + 1, selectedArena.conditions), rightX, y + 628, 16, orange,
                     1.73f, 1);
        c.shadowText(Display, selectedArena.name, rightX, y + 670, 56, cream, 0, 1);
        c.shadowText(Body, selectedArena.description, rightX, y + 752, 17, cream, .23f, 1);
    }
    if (panel == Panel::Exit) {
        subtitle(226, "DUSTLINE");
        c.text(Display, "EXIT GAME?", x, y + 278, 75, cream);
        c.text(Body, "Your settings and checkpoints are saved.", x, y + 392, 16, dim);
    }
    if (panel == Panel::Campaign) {
        subtitle(165, "OPERATION GLASS SKY");
        c.text(Display, "CAMPAIGN", x, y + 220, 80, cream);
        c.text(Bold, "CHECKPOINT", x, y + 350, 14, orange, 1.8);
        c.text(Body, places[profile.checkpoint], x + 164, y + 349, 16, cream);
        c.text(Mono, skills[profile.checkpointSkill], x + 420, y + 350, 14, dim, 1, 1);
    }
    if (panel == Panel::Controls) {
        struct Row {
            const char *a, *b;
        };
        Row keyboard[] = {{"W A S D", "Move"},
                          {"Mouse", "Look around"},
                          {"LMB", "Fire"},
                          {"RMB", "Aim / zoom"},
                          {"R", "Reload"},
                          {"1 2 3 / Wheel", "Switch weapon"},
                          {"G", "Pulse grenade"},
                          {"E", "Use terminal"},
                          {"Space", "Jump / mantle"},
                          {"Shift", "Sprint"},
                          {"C / Ctrl", "Crouch / slide"},
                          {"Tab", "Mission / score"},
                          {"F11", "Fullscreen"},
                          {"M", "Mute audio"},
                          {"Esc / P", "Pause"}};
        Row pad[] = {{"Left stick", "Move"},
                     {"Right stick", "Look around"},
                     {"RT", "Fire"},
                     {"LT", "Aim / zoom"},
                     {"X", "Reload"},
                     {"Y", "Switch weapon"},
                     {"LB", "Pulse grenade"},
                     {"RB", "Use terminal"},
                     {"A", "Jump / mantle"},
                     {"Left stick click", "Toggle sprint"},
                     {"B", "Crouch / slide"},
                     {"View / Back", "Mission / score"},
                     {"D-pad L / U / R", "Select weapon"},
                     {"Start", "Pause"},
                     {"A / B", "Select / back in menus"}};
        auto rows = gamepad ? pad : keyboard;
        c.text(Mono, gamepad ? "GAMEPAD" : "MOUSE + KEYBOARD", x + 600, y + 140, 13, orange, 1.04f, 1);
        for (int i = 0; i < 15; i++) {
            float yy = y + 201 + 33 * i;
            if (i % 2 == 0)
                c.rect(x, yy - 8, 600, 32, Color(0xffffff, .05));
            c.text(Mono, rows[i].a, x + 16, yy, 14, orange, .25);
            c.text(Body, rows[i].b, x + 233, yy, 14, cream);
        }
    }
    if (panel == Panel::Debrief) {
        subtitle(142, modeName(mode));
        c.text(Display, result.headline, x, y + 198, 72, cream, 0, 0, .92);
        c.text(Body, result.detail, x, y + 305, 16, cream);
        c.rect(x, y + 363, 615, 1, dim.fade(.38f));
        const char* keys[] = {"ELIMS",
                              mode == Mode::Survival  ? "WAVE"
                              : mode == Mode::Control ? "ZONE SEC"
                                                      : "DOWNS",
                              "ACCURACY", "SCORE"};
        int vals[] = {result.eliminations,
                      mode == Mode::Survival  ? result.wave
                      : mode == Mode::Control ? result.onZone
                                              : result.downs,
                      int(100 * result.hits / std::max(1, result.shots)), result.points};
        for (int i = 0; i < 4; i++) {
            c.text(Bold, keys[i], x + 160 * i, y + 390, 12, dim, 2);
            c.text(Display, str("%d%s", vals[i], i == 2 ? "%" : ""), x + 160 * i, y + 423, 38,
                   i == 3 ? orange : cream);
        }
        c.rect(x, y + 490, 615, 1, dim.fade(.38f));
        c.text(Mono, str("TIME   %02d:%02d", int(result.time) / 60, int(result.time) % 60), x, y + 512, 14, dim,
               1);
        if (mode == Mode::Survival)
            c.text(Mono, str("BEST   %d", profile.record), x + 614, y + 512, 14, orange, 1, 1);
    }
    for (int i = 0; i < int(items.size()); i++) {
        auto& item = items[i];
        Rect r = item.area;
        bool sel = selected == i;
        Color col = sel ? ink : cream;
        float mid = r.y + r.h * .5f;
        if (main && i == 6) {
            c.rect(r.x, r.y - 8, r.w, 1, dim.fade(.35f));
            icon(c, Skill, {r.x + 33, mid}, 18, sel ? orange : dim);
            c.text(Bold, "DIFFICULTY", r.x + 66, mid - 6.5f, 13, sel ? orange : dim, 1.6);
            selector(c, r, skills[o.difficulty], sel ? cream : orange, 146);
            if (sel)
                c.rect(r.x, r.y, 3, r.h, orange);
            continue;
        }
        if (sel) {
            c.cut(r, 11, orange, 5);
            c.gradient(r.x, r.y, r.w - 20, r.h, {0xffc16a, .2f}, {0xffb25b, 0});
            c.rect(r.x, r.y, 3, r.h, Color(0xffcd87, .85f));
        } else {
            c.gradient(r.x, r.y, r.w, r.h, {0x101a1d, .85f}, {0x1e2a2b, .25f});
            c.rect(r.x, r.y, 2, r.h, Color(0xbbccd0, .28f));
        }
        if (panel == Panel::Settings) {
            c.text(Bold, item.label, r.x + 20, mid - 8, 16, col, .08);
            const char* quality[] = {"LOW", "MEDIUM", "HIGH"};
            auto binary = [](bool on) { return on ? "ON" : "OFF"; };
            std::string values[] = {str("%d", o.sensitivity),
                                    str("%d", o.fov),
                                    o.muted ? "MUTED" : str("%d%%", o.volume),
                                    str("%d%%", o.shake),
                                    quality[o.quality],
                                    binary(o.fullscreen),
                                    binary(o.vsync),
                                    binary(o.invert),
                                    binary(o.fps),
                                    str("%d", o.stickSensitivity),
                                    binary(o.replays)};
            if (i < 11)
                selector(c, r, values[i], sel ? ink : orange, 187);
            continue;
        }
        icon(c, item.icon, {r.x + 33, mid}, 25, col);
        c.text(Display, item.label, r.x + 67, mid - 10.7f, 21.5f, col, .72f);
        if (sel) {
            for (int j = 0; j < 3; j++) {
                float u = r.x + r.w - 112 + j * 16;
                c.quad({u, r.y + r.h}, {u + 10, r.y + r.h}, {u + 39, r.y}, {u + 29, r.y}, ink.fade(.08f), 5);
            }
            icon(c, Chevron, {r.x + r.w - 31 + 3 * ease(highlight * 6), mid}, 22, ink);
        }
    }
    float bottom = c.h - 56;
    c.rect(x, bottom - 24, c.w - x * 2, 1, dim.fade(.3f));
    if (gamepad) {
        keycap(c, x, bottom, "A", "SELECT");
        keycap(c, x + 133, bottom, "B", main ? "EXIT" : "BACK");
        if (main || panel == Panel::Pause)
            keycap(c, x + 257, bottom, "Y", "CONTROLS");
        keycap(c, x + 421, bottom, "D-PAD", "NAVIGATE");
    } else {
        auto tint = [&](SDL_Keycode id) { return mouser && shortcut == id ? orange : cream; };
        keycap(c, x, bottom, main ? "ENTER" : "ESC", main ? "SELECT" : "BACK",
               tint(main ? SDLK_RETURN : SDLK_ESCAPE));
        if (main || panel == Panel::Pause)
            keycap(c, x + 171, bottom, "F1", "CONTROLS", tint(SDLK_F1));
        if (preview)
            keycap(c, x + 167, bottom, "ENTER", "SELECT", tint(SDLK_RETURN));
        if (c.w > 1200)
            keycap(c, x + 337, bottom, "F11", "FULLSCREEN", tint(SDLK_F11));
        keycap(c, x + (c.w > 1200 ? 532 : 337), bottom, "M", o.muted ? "UNMUTE" : "MUTE", tint(SDLK_m));
    }
    if (main) {
        std::string detail = "RELAY 07   /   KARST RIDGE";
        if (selected == 1 || selected == 2)
            detail = str("SQUAD VICTORIES   /   %02d", profile.wins);
        if (selected == 3)
            detail = str("BEST WAVE   %02d   /   %06d PT", profile.wave, profile.record);
        float start = c.w - x - textWidth(Mono, detail, 13, 1.2f);
        c.text(Mono, detail, c.w - x, bottom + 6, 13, cream, 1.2f, 1);
        icon(c, selected >= 1 && selected <= 3 ? Trophy : Pin, {start - 24, bottom + 12.5f}, 21, orange);
    }
}
} // namespace dl
