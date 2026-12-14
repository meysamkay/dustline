#pragma once
#include "graphics.hpp"

namespace dl {
enum class Mode { Campaign, Team, Control, Survival };
constexpr bool squadMode(Mode mode) {
    return mode == Mode::Team || mode == Mode::Control;
}
constexpr const char* modeName(Mode mode) {
    return mode == Mode::Campaign  ? "OPERATION GLASS SKY"
           : mode == Mode::Team    ? "TEAM DEATHMATCH"
           : mode == Mode::Control ? "ZONE CONTROL"
                                   : "SURVIVAL";
}
enum class Panel { Home, Pause, Play, Settings, Controls, Debrief, Campaign, Arena, Exit };
enum class Action { None, Deploy, Resume, Retry, ReturnHome, Quit, Apply, Audio, Screen };
struct Settings {
    int difficulty = 1, sensitivity = 50, stickSensitivity = 50, fov = 96, volume = 72, shake = 65, quality = 2;
    bool fullscreen = false, vsync = true, invert = false, muted = false, fps = false, replays = true;
    void limit();
};
struct Profile {
    Settings opt;
    int checkpoint = 0, checkpointSkill = 1, checkpointKills = 0, checkpointScore = 0, checkpointShots = 0,
        checkpointHits = 0;
    int record = 0, wave = 0, wins = 0, bestMission = 0;
    std::string path;
    void load();
    void save() const;
};
struct Result {
    bool won = false;
    std::string headline, detail;
    int eliminations = 0, downs = 0, shots = 0, hits = 0, points = 0, wave = 0, onZone = 0;
    float time = 0;
};
struct Menu {
    Panel panel = Panel::Home, backTo = Panel::Home, beforeExit = Panel::Home;
    Profile profile;
    Mode mode = Mode::Campaign;
    Result result;
    int selected = 0, previous = 0, hover = -1;
    float age = 0, time = 0, highlight = 0;
    int startAt = 0, arena = 1;
    int previewArea() const { return selected < 3 ? selected : arena; }
    V2 cursor{-500, -500};
    bool mouser = false;
    SDL_Keycode shortcut = SDLK_UNKNOWN;
    bool click = false, changed = false, gamepad = false;
    struct Choice {
        Rect area;
        std::string label;
        int icon;
    };
    std::vector<Choice> items;
    void show(Panel p);
    void layout(const Canvas& canvas);
    void move(int delta);
    void tick(float dt);
    void draw(Canvas& c);
    void pointer(const Canvas& canvas, V2 pos);
    Action activate(int button = 0);
    Action adjust(int dir);
    Action key(SDL_Keycode code);
    Action leave();
    Action launch(Mode newMode, int checkpoint = 0);
    bool paused() const {
        return panel == Panel::Pause ||
               ((panel == Panel::Settings || panel == Panel::Controls) && backTo == Panel::Pause);
    }
    bool live() const { return panel == Panel::Play; }
};
void insignia(Canvas& c, float x, float y, float h, Color color);
void wordmark(Canvas& c, float x, float y, float h, Color color);
void keycap(Canvas& c, float x, float y, const std::string& key, const std::string& label,
            Color tint = 0xeae7dd, float size = 12);
} // namespace dl
