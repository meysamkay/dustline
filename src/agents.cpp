#include "game.hpp"
namespace dl {
namespace {
const char* callsigns[] = {"WREN",   "HOLT",  "KITE",  "FINCH", "ONYX", "SABLE", "RIFT",  "FOX",
                           "LANCER", "JUNO",  "FLINT", "CEDAR", "REED", "VALE",  "COBRA", "HAZE",
                           "RAVEN",  "SLATE", "DUNE",  "ASH",   "YORK", "STORM", "RAZE",  "GHOSTLIGHT"};
const char* ranks[] = {"RAIDER", "RUNNER", "HEAVY", "SCOUT"};
constexpr float toughness[] = {100, 77, 174, 86};
constexpr float speed[] = {3.32f, 4.68f, 2.59f, 2.84f};
constexpr float shotDelay[] = {.149f, .109f, .18f, 1.68f};
constexpr float damage[] = {10.4f, 7.76f, 14.61f, 30.41f};
} // namespace
std::string Game::nameOf(int id) const {
    if (id == you)
        return "YOU";
    if (id < 0 || id >= int(bots.size()))
        return "PULSE";
    if (squadMode(mode))
        return callsigns[bots[id].name % 24];
    return ranks[bots[id].role];
}
void Game::spawn(V3 p, int role, int team, float guard) {
    Agent a;
    if (!map.free(p, .351f, 1.82f) || fabsf(map.floorAt(p, .34f, .2f) - p.z) > .26f)
        p = map.nodes[map.nearest(p, area(p.y))].p;
    a.team = team;
    a.role = role;
    a.name = int(bots.size());
    a.health = a.maxHealth = toughness[role];
    a.p = a.origin = a.last = a.goal = p;
    a.guard = guard;
    a.phase = rng.next() * tau;
    a.yaw = team == 1 ? angle(player.p - p) : 0;
    a.think = rng.span(.035f, .28f);
    a.strafe = rng.coin() ? 1 : -1;
    a.cooldown = rng.span(.42f, 1.23f) + std::min(1.7f, guard * .32f);
    bots.push_back(a);
}
V3 Game::findSpawn(int team, int zone, bool reinforcement) {
    float best = -1e9f;
    V3 point{};
    for (int i = 0; i < 380; i++) {
        auto& node = map.nodes[rng.index(int(map.nodes.size()))];
        V3 p = node.p;
        if (area(p.y) != zone || node.count < 4 || p.z > .23f)
            continue;
        float nearestHostile = 100, space = 30;
        bool seen = false;
        auto check = [&](V3 other, int side) {
            float d = flatDist(p, other);
            space = std::min(space, d);
            if (team != side) {
                nearestHostile = std::min(nearestHostile, d);
                if (d < 32 && map.visible(p + Z * 1.43f, other + Z * 1.49f))
                    seen = true;
            }
        };
        if (player.alive())
            check(player.p, 0);
        for (auto& a : bots)
            if (a.alive())
                check(a.p, a.team);
        float weight = std::min(nearestHostile, 22.f) + std::min(space, 8.f) * .68f + rng.span(0, 6);
        if (space < 2.7f)
            weight -= 42;
        if (nearestHostile < 11)
            weight -= 51;
        if (seen)
            weight -= reinforcement ? 11 : 17;
        if (reinforcement) {
            if (dot((p - player.p).unit(), player.dir()) > .69f)
                weight -= 18;
            weight -= fabsf(nearestHostile - 21.f) * .74f;
            if (zone == 2 && mode == Mode::Campaign && p.y < 106)
                weight -= 7;
        } else {
            float home = team == 0 ? arenas[zone].south + 7 : arenas[zone].north - 8;
            weight -= std::min(fabsf(p.y - home) * .48f, 15.f);
        }
        if (weight > best) {
            best = weight;
            point = p;
        }
    }
    return point;
}
void Game::deployTeam() {
    float s = arenas[region].south, n = arenas[region].north;
    respawn({0, s + 4, 0}, 0, true);
    spawn({-5.5f, s + 3.8f, 0}, Runner, 0);
    spawn({4.43f, s + 4.25f, 0}, Raider, 0);
    spawn({10.47f, s + 4.52f, 0}, Raider, 0);
    spawn({-10.411f, s + 5.66f, 0}, Raider, 0);
    spawn({0, n - 5, 0}, Raider);
    spawn({-6.3f, n - 4, 0}, Runner);
    spawn({5.79f, n - 4, 0}, Runner);
    spawn({9.67f, n - 4, 0}, Raider);
    spawn({-10.41f, n - 4.44f, 0}, Raider);
}
void Game::respawnAgent(int idx) {
    auto& a = bots[idx];
    V3 p = findSpawn(a.team, region);
    int kills0 = a.kills, deaths0 = a.deaths, name = a.name, team = a.team, role = a.role;
    double heldTime = a.zoneTime;
    a = Agent{};
    a.zoneTime = heldTime;
    a.team = team;
    a.role = role;
    a.kills = kills0;
    a.deaths = deaths0;
    a.name = name;
    a.p = a.last = a.origin = a.goal = p;
    a.yaw = angle(V3{0, arenas[region].center(), 0} - p);
    a.safety = 1.12f;
    a.strafe = rng.coin() ? 1 : -1;
    a.health = a.maxHealth = toughness[role];
    a.cooldown = .77f;
}
void Game::decide(Agent& a, int id) {
    a.think = rng.span(.086f, .157f);
    bool teamGame = squadMode(mode);
    bool active = mode != Mode::Campaign || area(player.p.y) == area(a.p.y) || dist(a.p, player.p) < 24;
    // Wake on nearby contacts. Previously seen opponents are easier to track.
    int chosen = noTarget;
    float best = 1e3f;
    V3 location{};
    auto consider = [&](int idx, V3 p, float h) {
        float d = dist(p, a.p);
        if (d > 48.f || d < .05f)
            return;
        bool familiar = a.target == idx && a.seen > 0;
        float weight = d * (familiar ? .73f : 1.f);
        if (weight >= best)
            return;
        if (!active && d > 22)
            return;
        if (!teamGame && a.guard > 0 && d > 24 && a.alert <= 0 && a.role != Scout)
            return;
        if (dot(forward(a.yaw), (p - a.p).unit()) < -.22f && d > 8 && !familiar && a.alert <= 0)
            return;
        if (!map.visible(a.eye(), p + Z * h) && !map.visible(a.eye(), p + Z * (h * .74f)))
            return;
        chosen = idx;
        best = weight;
        location = p;
    };
    if (a.team == 1 && player.alive())
        consider(you, player.p, player.height() - .171f);
    if (teamGame) {
        for (int j = 0; j < int(bots.size()); j++) {
            if (bots[j].team != a.team && bots[j].alive())
                consider(j, bots[j].p, 1.53f);
        }
    }
    bool lost = a.sight && chosen == noTarget;
    if (chosen != noTarget) {
        if (a.target != chosen || a.seen <= 0) {
            a.acquire = rng.span(.21f, .46f) + (a.role == Scout ? .39f : 0.f);
            a.acquire += chosen == you ? (2 - difficulty) * .136f : 0;
            a.burst = 0;
            a.confidence = 0;
            a.plan = std::min(a.plan, .39f);
        }
        a.seen = 1.7f;
        a.alert = 4.64f;
        a.last = location;
        a.target = chosen;
    } else if (a.seen <= 0)
        a.target = noTarget;
    a.sight = chosen != noTarget;
    if (lost)
        a.plan = std::min(a.plan, .58f);
    if (!active && !a.sight) {
        a.path.clear();
        a.pathIndex = 0;
        return;
    }
    if (a.plan > 0)
        return;
    a.plan = rng.span(.95f, 2.13f);
    a.path.clear();
    a.pathIndex = 0;
    V3 aim = a.last;
    if (!teamGame && a.target == noTarget && (a.alert <= 0 || mode == Mode::Survival))
        aim = player.p;
    if (!a.sight && a.guard > 0 && a.alert <= 0)
        return;
    bool hunting = teamGame && a.target == noTarget && a.alert <= 0;
    if (mode == Mode::Control && !a.sight) {
        // Players without a visible opponent move toward different parts of the capture ring.
        if (onZone(a.p) && a.target == noTarget && rng.coin(.68f)) {
            a.yaw += rng.span(-.45f, .45f);
            return;
        }
        aim = zone() + forward((id * 2.4f) + zoneIndex) * rng.span(.4f, 2.33f);
        a.goal = aim;
        a.path = map.route(a.p, aim);
        return;
    }
    if (hunting) {
        float lane = (id % 3 - 1) * 12.5f;
        float mid = arenas[region].center();
        float y = mid + (a.team == 0 ? 10.5f : -10.5f);
        if (fabsf(a.p.y - y) < 8)
            y = mid;
        aim = {lane + rng.span(-4, 4), y + rng.span(-6, 6), 0};
    }
    if (!hunting && !a.sight && a.target == noTarget && mode == Mode::Campaign && a.alert <= 0 &&
        phase != Phase::Clear && flatDist(a.p, player.p) > 33)
        return;

    float range = flatDist(a.p, aim);
    if (a.sight) {
        if (mode == Mode::Control) {
            if (onZone(a.p))
                return;
            if (a.role == Runner || range > 12.f || rng.coin(.53f)) {
                aim = zone() + forward(id * 2.4f) * rng.span(.5f, 2.24f);
                a.goal = aim;
                a.path = map.route(a.p, aim);
                return;
            }
        }
        if (a.guard > 0 && range > 6 && a.hit <= 0)
            return;
        if (a.role == Scout && range > 13 && rng.coin(.86f))
            return;
        if (a.role == Guard && range < 15 && rng.coin(.62f))
            return;
        if (range < 16 && rng.coin(.22f))
            return;
        V3 dir = V3((aim - a.p).xy().unit(), 0), side = cross(dir, Z) * a.strafe;
        float advance = (a.role == Runner ? range - 4 : range - 13);
        float high = -1e5f;
        V3 bestPos = a.p;
        for (int j = 0; j < 10; j++) {
            V3 pos =
                a.p + dir * clamp(advance * rng.span(.27f, .74f), -3.5f, 7.f) + side * rng.span(-4.6f, 6.1f);
            if (area(pos.y) != area(a.p.y) || fabsf(pos.x) > 26.5f || pos.y < 1 || pos.y > 145)
                continue;
            pos.z = map.floorAt(pos, .368f, .33f);
            if (!map.free(pos, .384f, 1.87f) || fabsf(pos.z - a.p.z) > .9f)
                continue;
            float s = rng.span(0, 3);
            if (map.visible(pos + Z * 1.54f, aim + Z * 1.469f))
                s += 3;
            if (!map.visible(pos + Z * .88f, aim + Z * 1.24f))
                s += 1.5f;
            if (dot(side, pos - a.p) > 0)
                s += .62f;
            if (s > high) {
                high = s;
                bestPos = pos;
            }
        }
        if (flatDist(a.p, bestPos) < 1.14f)
            return;
        aim = bestPos;
        a.strafe = -a.strafe;
    } else {
        aim += V3{rng.span(-1.4f, 1.4f), rng.span(-1.4f, 1.4f), 0};
    }
    a.goal = aim;
    a.path = map.route(a.p, aim);
}
void Game::botFire(Agent& a, int id) {
    if (a.target == noTarget || !a.sight || a.acquire > 0 || a.cooldown > 0)
        return;
    bool human = a.target == you;
    if (human && phase == Phase::Clear && mode == Mode::Campaign && a.guard > 0 && a.hit <= 0 &&
        dist(a.p, player.p) > 7)
        return;
    if (human ? !player.alive() : !bots[a.target].alive()) {
        a.think = 0;
        a.sight = false;
        return;
    }
    V3 dst = human ? player.p : bots[a.target].p;
    float h = human ? player.height() : 1.77f;
    V3 v = dst - a.eye() + Z * (h * .746f);
    float d = v.len();
    if (fabsf(wrap(angle(v) - a.yaw)) > .226f || fabsf(elevation(v) - a.pitch) > .24f)
        return;
    if (a.burst <= 0)
        a.burst = a.role == Scout ? 1 : a.role == Runner ? 5 : 3 + rng.index(3);
    float chance = human ? .341f : .484f;
    if (human) {
        chance += (difficulty - 1) * .086f;
        if (mode == Mode::Survival)
            chance -= .086f * (1.f - smooth(1, 4, float(wave)));
    }
    chance += a.confidence * .113f;
    chance += .164f * (1 - smooth(2, 13, d)) - .17f * smooth(15, 37, d);
    if (a.role == Scout)
        chance += .174f;
    if (human && player.speed > .71f)
        chance -= .069f;
    if (human && player.slide > 0)
        chance -= .15f;
    if (a.hit > 0)
        chance -= .13f;
    bool precise = rng.coin(clamp(chance, .134f, .889f));
    float spread = precise ? rng.span(0, .233f) : rng.span(.61f, 1.21f);
    float arc = rng.next() * tau;
    V3 dir =
        (dst + Z * (h * rng.span(.54f, .899f)) - a.eye() + (right(a.yaw) * cosf(arc) + Z * sinf(arc)) * spread)
            .unit();
    Target t = trace(a.eye(), dir, id);
    V3 to = a.eye() + dir * t.d;
    if (t.id == you) {
        float scale = mode == Mode::Survival ? mix(.69f, 1.f, smooth(1, 4, float(wave))) : 1.f;
        hurt(damage[a.role] * rng.span(.85f, 1.12f) * (t.head ? 1.18f : 1) * scale, a.p, id);
    } else if (t.id >= 0) {
        // A modestly longer duel leaves room for the player to reach the fight.
        float multiplier = mode == Mode::Control ? 1.46f : 1.12f;
        hitAgent(t.id, damage[a.role] * multiplier * t.scale, t.head, id);
    } else if (t.d < 149)
        impact(to, t.n, false, false);
    if (human && t.id == noTarget && t.d >= d - 1.f && rng.coin(.31f))
        sound(Sfx::Flyby, .32f, fxRand.span(.89f, 1.09f));
    a.safety = 0;
    a.flash = .096f;
    a.mark = 1.5f;
    if (d < 40 || a.target == you)
        spatialSound(a.role == Scout || a.role == Guard ? Sfx::Heavy : Sfx::Foe, a.p, 1.035f);
    TR muzzle = face(a.p + Z * 1.37f, a.yaw, a.pitch);
    tracers.push_back({muzzle({.063f, .875f, 0}), to, 0, a.team == 1});
    a.cooldown = shotDelay[a.role] * rng.span(.94f, 1.067f);
    if (--a.burst == 0) {
        a.cooldown += rng.span(.62f, 1.12f);
        if (human)
            a.cooldown *= 1.06f + (1 - difficulty) * .172f;
    }
}
void Game::simulateAgents(float dt) {
    for (int i = 0; i < int(bots.size()); i++) {
        auto& a = bots[i];
        a.hit = std::max(0.f, a.hit - dt);
        a.flash = std::max(0.f, a.flash - dt);
        if (!a.alive()) {
            a.death += dt;
            if (squadMode(mode) && a.death > 2.85f)
                respawnAgent(i);
            continue;
        }
        a.cooldown -= dt;
        a.think -= dt;
        a.seen -= dt;
        a.alert -= dt;
        a.plan -= dt;
        a.guard -= dt;
        a.mark = std::max(0.f, a.mark - dt);
        a.safety = std::max(0.f, a.safety - dt);
        if (a.think <= 0)
            decide(a, i);
        if (a.sight) {
            a.acquire -= dt;
            a.confidence = sat(a.confidence + dt * .53f);
        } else
            a.confidence = sat(a.confidence - dt * 1.34f);
        while (a.pathIndex < int(a.path.size()) && flatDist(a.p, a.path[a.pathIndex]) < .291f)
            a.pathIndex++;
        V3 walk;
        if (a.pathIndex < int(a.path.size()))
            walk = V3((a.path[a.pathIndex] - a.p).xy().unit(), 0);
        float pace = speed[a.role];
        if (a.sight && a.role != Runner)
            pace *= .58f;
        if (a.hit > 0)
            pace *= .44f;
        V3 desire = walk * pace;
        // Gentle separation keeps a rush through the central door from forming one stack.
        auto avoid = [&](V3 p, float radius) {
            V3 diff = a.p - p;
            if (fabsf(diff.z) > 1.47f)
                return;
            float l = diff.xy().len();
            if (l > radius || l < .001f)
                return;
            desire += V3(diff.xy() / l, 0) * ((radius - l) * 5.88f);
        };
        for (int j = 0; j < int(bots.size()); j++)
            if (i != j && bots[j].alive())
                avoid(bots[j].p, .844f);
        if (player.alive())
            avoid(player.p, 1.4f);
        float k = response(14.52f, dt);
        a.vel.x = mix(a.vel.x, desire.x, k);
        a.vel.y = mix(a.vel.y, desire.y, k);
        V3 last = a.p;
        map.move(a.p, a.vel, a.grounded, 1.80f, .316f, dt);
        float moved = flatDist(last, a.p);
        a.phase += moved * 3.86f;
        if (walk.len2() > .3f && moved < .31f * dt)
            a.stuck += dt;
        else
            a.stuck = std::max(0.f, a.stuck - 3 * dt);
        if (a.stuck > .34f) {
            a.stuck = 0;
            a.plan = 0;
            a.strafe = -a.strafe;
            a.p = last;
            int n = map.nearest(a.p, area(a.p.y));
            if (n >= 0) {
                a.path = {map.nodes[n].p};
                a.pathIndex = 0;
                a.plan = .42f;
            }
        }
        V3 look = walk;
        float targetPitch = 0;
        if (a.target != noTarget && a.seen > 0) {
            look = a.last - a.eye() + Z * (a.target == you ? player.height() * .727f : 1.38f);
            targetPitch = clamp(elevation(look), -.88f, .88f);
        }
        if (look.len2() > .003f)
            a.yaw = turn(a.yaw, angle(look), dt * (a.sight ? 6.17f : 3.563f));
        a.pitch = approach(a.pitch, targetPitch, dt * 3.31f);
        botFire(a, i);
        if (ending)
            break;
    }
}
} // namespace dl
