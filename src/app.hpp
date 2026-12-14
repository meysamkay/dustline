#pragma once
#include "game.hpp"
namespace dl {
struct Config {
    int width = 0, height = 0, full = -1;
    bool audio = true, test = false;
    std::string captures;
};
struct Gamepad {
    SDL_GameController* device = nullptr;
    SDL_JoystickID id = -1;
    V2 left{}, right{};
    bool sprint = false, crouch = false, fire = false, aim = false, score = false, use = false;
    int horizontal = 0, vertical = 0;
    void connect(int index);
    void disconnect();
    void reset();
    void apply(Input& keys, Game& game) const;
};
struct App {
    SDL_Window* window = nullptr;
    SDL_GLContext context = nullptr;
    Canvas canvas;
    Renderer renderer;
    Frame frame;
    Models models;
    World world;
    Menu menu;
    Game game{world};
    Input in;
    Audio audio;
    Gamepad pad;
    bool running = true, testMode = false, captured = false, appliedVsync = false, hasFocus = true,
         repaint = true;
    float accumulator = 0, fps = 0;
    int frames = 0;
    void init(const Config& config);
    void close();
    void resize();
    void setFullscreen(bool value);
    void handle(Action action);
    void event(const SDL_Event& ev);
    void gamepadEvent(const SDL_Event& ev);
    void events();
    void update(float dt);
    void draw();
    void loop();
    void syncMouse();
    void smokeTest(const std::string& captures);
};
} // namespace dl
