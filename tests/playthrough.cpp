// A scripted player exercises the same movement, trace, reload and use code as SDL.
// No teleports, damage overrides, session changes or edits to the level.
#include "game.hpp"
#include <stdexcept>
#include <string>
#include <cmath>
#include <cstdio>
using namespace dl;
namespace {
void check(bool ok, const std::string& msg) {
    if (!ok)
        throw std::runtime_error(msg);
}
struct Driver {
    bool eastFirst;
    int last = -1, delay = 0, step = 0, toward = 0;
    std::vector<V3> path;
    V3 goal{}, prev{};
    float stuck = 0;
    explicit Driver(bool east) : eastFirst(east) {}
    V3 next(Game& g, V3 target) {
        auto& p = g.player;
        int a = area(p.p.y), b = area(target.y);
        if (a < b) {
            float y = a ? northGate : southGate;
            if (fabsf(p.p.x) < 3.74f && p.p.y >= y - 3.86f) {
                path.clear();
                return {0, y + 2.5f, 0};
            }
            target = {0, y - 2.5f, 0};
        }
        if (a > b)
            target = {0, (a == 1 ? southGate : northGate) + 1.5f, 0};
        if (dist(p.p, target) < .9f)
            return target;
        if (flatDist(goal, target) > .1f || path.empty() || step >= int(path.size()) || stuck > .43f) {
            goal = target;
            path = g.map.route(p.p, target);
            step = 0;
            if (stuck > .43f)
                stuck = 0;
        }
        while (step < int(path.size()) && flatDist(p.p, path[step]) < .266f)
            step++;
        return step < int(path.size()) ? path[step] : target;
    }
    Input command(Game& g) {
        Player& p = g.player;
        Input in;
        if (!p.alive() || g.ending)
            return in;
        int id = -1;
        float best = 1e7f;
        V3 target{};
        // Choose a visible point on a hostile in the game world.
        for (int i = 0; i < int(g.bots.size()); i++) {
            auto& bot = g.bots[i];
            if (!bot.alive() || bot.team == 0)
                continue;
            float d = dist(bot.p, p.p);
            float cost = d + (i == last ? -9 : 0) + fabsf(wrap(angle(bot.p - p.p) - p.yaw)) * 3.f;
            if (cost >= best || d > 48)
                continue;
            for (float z : {1.336f, 1.65f, 1.07f, .68f}) {
                if (!g.map.visible(p.eye(), bot.p + Z * z))
                    continue;
                best = cost;
                id = i;
                target = bot.p + Z * z;
                break;
            }
        }
        V3 dest = p.p;
        bool terminal = g.phase == Phase::Gate || g.phase == Phase::Relays || g.phase == Phase::Upload;
        switch (g.phase) {
            case Phase::Clear:
                if (id < 0 && g.elapsed > 1.2f) {
                    float nearest = 1e6f;
                    for (auto& b : g.bots)
                        if (b.alive() && dist(p.p, b.p) < nearest) {
                            nearest = dist(p.p, b.p);
                            dest = b.p;
                        }
                }
                break;
            case Phase::Gate: dest = gateSwitch - Y * 1.5f; break;
            case Phase::Relays:
                dest = (g.used[1] || (!g.used[2] && eastFirst) ? relayB : relayA) - Y * 1.5f;
                break;
            case Phase::Upload: dest = uplink - Y * 1.58f; break;
            case Phase::Defend: dest = {0, 108, 0}; break;
            case Phase::Evacuate: dest = extract - Y * 2; break;
        }
        if (g.mode != Mode::Campaign) {
            dest = p.p;
            terminal = false;
        }
        if (terminal && g.focused >= 0) {
            in.use = true;
            dest = p.p;
        }
        bool motion = dist(dest, p.p) > .67f;
        if (id != last) {
            delay = 21;
            last = id;
        }
        if (delay > 0)
            delay--;
        if (id >= 0) {
            V3 aim = target - p.eye();
            float dx = wrap(angle(aim) - p.yaw - p.kickYaw);
            float dy = elevation(aim) - p.pitch - p.rise;
            float gain = .00198f, zoom = mix(1.f, guns[p.weapon].zoom, ease(p.ads));
            gain *= sqrtf(zoom) * (.39f + .61f * zoom);
            g.look(clamp(dx, -.092f, .092f) / gain, -clamp(dy, -.092f, .092f) / gain);
            in.aim = true;
            in.fire = delay <= 0 && fabsf(dx) < .022f && fabsf(dy) < .024f;
            if (flatDist(target, p.p) < 9 || g.phase != Phase::Defend)
                motion = false;
        } else {
            if (p.mag[p.weapon] < 18)
                in.reload = true;
        }
        if (motion) {
            V3 direction = next(g, dest) - p.p;
            float yaw = angle(direction);
            if (id < 0) {
                g.look(clamp(wrap(yaw - p.yaw), -.111f, .111f) / .00198f,
                       clamp(p.pitch, -.065f, .065f) / .00198f);
                float d = wrap(yaw - p.yaw);
                in.up = fabsf(d) < .45f;
                if (flatDist(p.p, prev) < .003f && in.up)
                    stuck += tickSeconds;
                else
                    stuck = 0;
                if (stuck > .35f)
                    in.jump = true;
            }
        } else
            stuck = 0;
        prev = p.p;
        return in;
    }
};
void invariant(const Game& g) {
    const Player& p = g.player;
    check(std::isfinite(p.p.len2()) && std::isfinite(p.vel.len2()), "finite player position");
    check(p.health >= 0 && p.health <= 100 && fabsf(p.p.x) < 27 && p.p.y > 0 && p.p.y < 146, "player bounds");
    for (int i = 0; i < 3; i++)
        check(p.mag[i] >= 0 && p.mag[i] <= guns[i].size && p.reserve[i] >= 0 && p.reserve[i] <= guns[i].reserve,
              "ammo bounds");
    for (auto& b : g.bots) {
        check(std::isfinite(b.p.len2()) && fabsf(b.p.x) < 27 && b.p.y > 0 && b.p.y < 146,
              "finite bot in bounds");
    }
}
bool campaign(World& map, int skill, int seed, bool reverse, bool verbose = false, int checkpoint = 0) {
    Profile data;
    data.opt.difficulty = skill;
    data.checkpointSkill = skill;
    Game g(map);
    g.begin(Mode::Campaign, checkpoint, data, seed);
    Driver driver(reverse);
    int last = -1;
    for (int tick = 0; tick < 120 * 240 && !g.finished; tick++) {
        if (verbose && (tick % 360 == 0 || last != int(g.phase))) {
            printf("%6.2f  %-24s   %2d hostiles  %3.0f HP  %2d / %3d ammo  (%5.1f,%5.1f,%3.1f)  %2d kills\n",
                   g.time, g.task().c_str(), g.hostileCount(), g.player.health, g.player.mag[0],
                   g.player.reserve[0], g.player.p.x, g.player.p.y, g.player.p.z, g.kills);
            last = int(g.phase);
        }
        Input in = driver.command(g);
        g.step(in);
        g.audio.clear();
        if (tick % 6 == 0)
            invariant(g);
        if (!g.ending)
            check(data.checkpoint == g.cp || g.cp == checkpoint, "stored checkpoint");
    }
    if (g.won) {
        check(g.used[0] && g.used[1] && g.used[2] && g.used[3], "all terminals activated");
        check(g.defended >= defendTime || checkpoint == 3, "uplink completed");
        check(g.boarding > 1 && g.heli >= 8, "arrived at extraction");
        check(data.checkpoint == 0 && data.bestMission == g.score, "completed save reset");
    }
    printf("%s  campaign skill=%d seed=%d order=%s stage=%d time=%.1fs kills=%d score=%d\n",
           g.won ? "PASS" : "FAIL", skill, seed, reverse ? "BA" : "AB", checkpoint, g.time, g.kills, g.score);
    if (!g.won)
        printf("    %s at (%.2f,%.2f,%.2f), %d hostiles, HP %.0f\n", g.task().c_str(), g.player.p.x,
               g.player.p.y, g.player.p.z, g.hostileCount(), g.player.health);
    return g.won;
}
} // namespace
int main(int argc, char** argv) {
    World world;
    world.build();
    if (argc > 1)
        return campaign(world, atoi(argv[1]), argc > 2 ? atoi(argv[2]) : 471, argc > 3 && atoi(argv[3]), true,
                        argc > 4 ? atoi(argv[4]) : 0)
                   ? 0
                   : 1;
    int fails = 0;
    for (int skill = 0; skill < 3; skill++)
        for (bool reverse : {false, true})
            fails += !campaign(world, skill, 471, reverse);
    for (int stage = 1; stage <= 3; stage++)
        fails += !campaign(world, 1, 197, false, false, stage);
    return fails > 0;
}
