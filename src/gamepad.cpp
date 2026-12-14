#include "app.hpp"
namespace dl {
namespace {
V2 deadzone(V2 input, float radius) {
    float length = input.len();
    if (length <= radius)
        return {};
    return (input / length) * sat((length - radius) / (1 - radius));
}
} // namespace
void Gamepad::reset() {
    left = {};
    right = {};
    sprint = crouch = aim = fire = score = use = false;
    horizontal = vertical = 0;
}
void Gamepad::connect(int index) {
    if (device || !SDL_IsGameController(index))
        return;
    device = SDL_GameControllerOpen(index);
    if (device)
        id = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(device));
}
void Gamepad::disconnect() {
    if (device)
        SDL_GameControllerClose(device);
    device = nullptr;
    id = -1;
    reset();
}
void Gamepad::apply(Input& keys, Game& game) const {
    keys.aim |= aim;
    keys.fire |= fire;
    keys.use |= use;
    keys.run |= sprint;
    keys.crouch |= crouch;
    keys.tab |= score;
    keys.stick = deadzone(left, .19f);
    V2 delta = deadzone(right, .155f);
    float speed = delta.len();
    if (speed <= 0)
        return;
    // A gentle curve preserves small corrections and allows a fast full turn.
    delta = delta * (tickSeconds * (.28f + .72f * speed));
    game.look(delta.x, delta.y * .77f, true);
}
void App::gamepadEvent(const SDL_Event& e) {
    if (e.type == SDL_CONTROLLERDEVICEADDED) {
        if (!testMode)
            pad.connect(e.cdevice.which);
        return;
    }
    if (e.type == SDL_CONTROLLERDEVICEREMOVED) {
        if (e.cdevice.which != pad.id)
            return;
        pad.disconnect();
        if (menu.gamepad && menu.live() && !game.ending)
            handle(menu.leave());
        menu.gamepad = false;
        if (!testMode)
            for (int i = 0; i < SDL_NumJoysticks() && !pad.device; i++)
                pad.connect(i);
        return;
    }
    if (!hasFocus || (!pad.device && !testMode))
        return;
    if (e.type == SDL_CONTROLLERAXISMOTION) {
        if (e.caxis.which != pad.id)
            return;
        float value = clamp(float(e.caxis.value) / 32767.f, -1.f, 1.f);
        int axis = e.caxis.axis;
        if (fabsf(value) > .28f)
            menu.gamepad = true;
        if (!menu.live()) {
            if (axis != SDL_CONTROLLER_AXIS_LEFTX && axis != SDL_CONTROLLER_AXIS_LEFTY)
                return;
            bool x = axis == SDL_CONTROLLER_AXIS_LEFTX;
            int& prev = x ? pad.horizontal : pad.vertical;
            if (fabsf(value) < .36f)
                prev = 0;
            if (fabsf(value) < .62f)
                return;
            int direction = value > 0 ? 1 : -1;
            if (direction == prev)
                return;
            prev = direction;
            handle(menu.key(x ? (direction == 1 ? SDLK_RIGHT : SDLK_LEFT)
                              : (direction == 1 ? SDLK_DOWN : SDLK_UP)));
            return;
        }
        switch (axis) {
            case SDL_CONTROLLER_AXIS_LEFTX: pad.left.x = value; break;
            case SDL_CONTROLLER_AXIS_LEFTY:
                pad.left.y = value;
                if (value > -.26f)
                    pad.sprint = false;
                break;
            case SDL_CONTROLLER_AXIS_RIGHTX: pad.right.x = value; break;
            case SDL_CONTROLLER_AXIS_RIGHTY: pad.right.y = value; break;
            case SDL_CONTROLLER_AXIS_TRIGGERLEFT: pad.aim = value > .28f; break;
            case SDL_CONTROLLER_AXIS_TRIGGERRIGHT:
                if (!pad.fire && value > .28f)
                    in.pressFire = true;
                pad.fire = value > .28f;
                break;
        }
        return;
    }
    if (e.cbutton.which != pad.id)
        return;
    int button = e.cbutton.button;
    bool down = e.type == SDL_CONTROLLERBUTTONDOWN;
    if (down)
        menu.gamepad = true;
    if (!menu.live()) {
        if (!down)
            return;
        switch (button) {
            case SDL_CONTROLLER_BUTTON_A: handle(menu.key(SDLK_RETURN)); break;
            case SDL_CONTROLLER_BUTTON_START:
                handle(menu.key(menu.panel == Panel::Pause ? SDLK_ESCAPE : SDLK_RETURN));
                break;
            case SDL_CONTROLLER_BUTTON_B:
            case SDL_CONTROLLER_BUTTON_BACK: handle(menu.key(SDLK_ESCAPE)); break;
            case SDL_CONTROLLER_BUTTON_Y: handle(menu.key(SDLK_F1)); break;
            case SDL_CONTROLLER_BUTTON_DPAD_UP: handle(menu.key(SDLK_UP)); break;
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN: handle(menu.key(SDLK_DOWN)); break;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT: handle(menu.key(SDLK_LEFT)); break;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: handle(menu.key(SDLK_RIGHT)); break;
        }
        return;
    }
    if (game.ending)
        return;
    switch (button) {
        case SDL_CONTROLLER_BUTTON_START:
            if (down)
                handle(menu.leave());
            break;
        case SDL_CONTROLLER_BUTTON_A:
            if (down)
                in.jump = true;
            break;
        case SDL_CONTROLLER_BUTTON_B:
            pad.crouch = down;
            if (down)
                in.crouchPressed = true;
            break;
        case SDL_CONTROLLER_BUTTON_X:
            if (down)
                in.reload = true;
            break;
        case SDL_CONTROLLER_BUTTON_Y:
            if (down)
                in.weapon = (game.player.pending + 1) % WeaponCount;
            break;
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
            if (down)
                in.throwItem = true;
            break;
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
            pad.use = down;
            if (down)
                in.usePressed = true;
            break;
        case SDL_CONTROLLER_BUTTON_LEFTSTICK:
            if (down)
                pad.sprint = !pad.sprint;
            break;
        case SDL_CONTROLLER_BUTTON_BACK: pad.score = down; break;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
            if (down)
                in.weapon = 0;
            break;
        case SDL_CONTROLLER_BUTTON_DPAD_UP:
            if (down)
                in.weapon = 1;
            break;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
            if (down)
                in.weapon = 2;
            break;
    }
}
} // namespace dl
