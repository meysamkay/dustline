#include "game.hpp"
namespace dl {
namespace {
constexpr float leadIn = .31f, playback = 2.16f;
// Interpolate actual poses except across a respawn, when the two poses describe
// different lives and the player should see a cut.
ActorPose between(const ActorPose& a, const ActorPose& b, float f) {
    if ((a.down > 0 && b.down <= 0) || dist(a.pos, b.pos) > 4)
        return f < 1 ? a : b;
    return {mix(a.pos, b.pos, f),
            a.yaw + wrap(b.yaw - a.yaw) * f,
            mix(a.pitch, b.pitch, f),
            mix(a.phase, b.phase, f),
            mix(a.move, b.move, f),
            mix(a.down, b.down, f),
            mix(a.hit, b.hit, f),
            mix(a.fire, b.fire, f),
            mix(a.strength, b.strength, f),
            a.role,
            a.team,
            mix(a.velocity, b.velocity, f)};
}
} // namespace
void Game::record() {
    if (bots.size() != 9)
        return;
    if (player.alive() && !history.empty() && time - history.back().time < .016f)
        return;
    // At 60 samples per second the full buffer is about two seconds.
    if (history.size() >= 121)
        history.pop_front();
    auto& state = history.emplace_back();
    state.time = time;
    for (int i = 0; i < 9; i++) {
        const auto& a = bots[i];
        state.actors[i] = {a.p,
                           a.yaw,
                           a.pitch,
                           a.phase,
                           sat(a.vel.xy().len() / 3.67f),
                           sat(a.death * 1.77f),
                           a.hit * 7.89f,
                           a.flash * 10.3f,
                           1,
                           a.role,
                           a.team,
                           a.vel};
    }
    state.actors[9] = {player.p,
                       player.yaw,
                       player.pitch,
                       player.phase * 1.93f,
                       player.speed,
                       0,
                       float(!player.alive()),
                       player.flash,
                       1 - player.crouch,
                       Raider,
                       0,
                       player.vel};
    if (!player.alive() && killer >= 0) {
        // Don't show a previous life of the opponent who just respawned.
        for (int i = int(history.size()) - 1; i >= 0; i--)
            if (history[i].actors[killer].down > 0) {
                history.erase(history.begin(), history.begin() + i + 1);
                break;
            }
    }
}
bool Game::replayPlaying() const {
    return !player.alive() && killer >= 0 && !ending && player.down > leadIn && history.size() > 20 &&
           profile->opt.replays;
}
float Game::replayPosition() const {
    return sat((player.down - leadIn) / playback);
}
void Game::updateReplay() {
    int now = int(replayPosition() * float(history.size() - 1));
    for (int i = std::max(1, lastReplay + 1); i <= now; i++) {
        if (history[i].actors[killer].fire > history[i - 1].actors[killer].fire + .2f)
            sound(Sfx::Foe, .67f, .93f);
    }
    if (lastReplay < now && now == int(history.size()) - 1)
        sound(Sfx::Down, .63f);
    lastReplay = now;
}
void Game::replay(Frame& f, const Models& models, float aspect) const {
    float tick = replayPosition() * (history.size() - 1);
    int index = std::min(int(tick), int(history.size()) - 2);
    float frac = tick - index;
    auto& a = history[index];
    auto& b = history[index + 1];
    auto view = between(a.actors[killer], b.actors[killer], frac);
    TR cam = face(view.pos + Z * 1.56f, view.yaw, view.pitch);
    f.time = mix(a.time, b.time, frac);
    f.view = {cam, 51 * deg, aspect};
    f.dark = .4f * (1 - smooth(leadIn, leadIn + .16f, player.down)) + .57f * smooth(2.56f, 2.68f, player.down);
    map.draw(f, used, f.time);
    for (int i = 0; i < 10; i++) {
        if (i == killer)
            continue;
        auto actor = between(a.actors[i], b.actors[i], frac);
        models.actor(f, actor);
        if (i == 9)
            f.tracked = actor.pos + Z * 2.09f;
    }
    HandPose hands;
    hands.weapon = Kestrel;
    hands.clock = f.time;
    hands.kick = view.fire * .77f;
    hands.flash = view.fire;
    hands.stride = view.phase;
    hands.speed = view.move * .36f;
    f.flash = view.fire * .5f;
    models.hands(f, hands);
}
void Game::replayHud(Canvas& c, const Frame& f) const {
    Color red = 0xff5742, whiteText = 0xfffdf3, bar = 0x091013, blue = 0x69daff;
    float h = c.h, w = c.w, t = replayPosition();
    c.rect(0, 0, w, 81, bar.fade(.86f));
    c.rect(0, h - 111, w, 111, bar.fade(.91f));
    c.rect(0, 78, w * t, 3, red);
    c.disc({58, 40}, 7, red, 24);
    c.text(Bold, "ELIMINATION REPLAY", 81, 32, 15, whiteText, 2.04f);
    c.text(Mono, arenas[region].name, w - 52, 33, 14, whiteText, 1.69f, 1);
    c.text(Bold, "ELIMINATED BY", 52, h - 85, 12, red, 1.31f);
    c.text(Display, nameOf(killer), 52, h - 56, 27, whiteText, 1.15f);
    c.text(Bold, "REDEPLOYING", w - 52, h - 85, 12, whiteText, 1.31f, 1);
    c.text(Mono, str("%.1f S", std::max(0.f, 2.68f - player.down)), w - 52, h - 55, 21, blue, 1.06f, 1);
    float depth = 0;
    V2 p = f.view.project(f.tracked, w, h, &depth);
    if (depth > 0 && p.x > 40 && p.x < w - 40 && p.y > 128 && p.y < h - 142) {
        c.cut({p.x - 30, p.y - 27, 60, 26}, 4, bar.fade(.84f));
        c.text(Bold, "YOU", p.x, p.y - 20, 12, blue, 1, .5f);
        c.tri(p + V2{-6, 2}, p + V2{6, 2}, p + V2{0, 10}, blue);
    }
    V2 center{w * .5f, h * .5f};
    for (int i = 0; i < 4; i++) {
        float angle0 = i * pi * .5f + (t >= 1 ? pi * .25f : 0);
        V2 dir{cosf(angle0), sinf(angle0)};
        c.line(center + dir * 7, center + dir * 17, 2, t >= 1 ? red : whiteText);
    }
}
} // namespace dl
