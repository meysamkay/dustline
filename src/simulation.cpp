#include "game.hpp"

namespace dl {
namespace {
template <class T> void tickList(std::vector<T>& items, float dt, float limit) {
    for (auto& a : items)
        a.age += dt;
    items.erase(std::remove_if(items.begin(), items.end(), [&](const T& a) { return a.age >= limit; }),
                items.end());
}
void dec(float& t, float dt) {
    t = std::max(0.f, t - dt);
}
} // namespace
void Game::impact(V3 p, V3 normal, bool body, bool full) {
    if (flatDist(p, player.p) > 65)
        return;
    if (!body && normal.len2() > .2f) {
        impacts.push_back({p + normal * .018f, normal, 0});
        if (impacts.size() > 104)
            impacts.erase(impacts.begin());
        if (full && fxRand.coin(.56f))
            spatialSound(Sfx::Crack, p, .446f);
    }
    int n = full ? 8 : 3;
    for (int i = 0; i < n && particles.size() < 612; i++) {
        V3 v = (normal + fxRand.direction()) * fxRand.span(.74f, 3.03f);
        particles.push_back({p, v, 0, fxRand.span(.13f, .39f), fxRand.span(.008f, .03f),
                             i % 3 == 0 ? Effect::Fragment : Effect::Spark});
    }
    if (full) {
        particles.push_back({p, normal * .432f + Z * .53f, 0, .48f, body ? .21f : .437f, Effect::Dust});
    }
}
void Game::explode(V3 p) {
    for (int i = 0; i < int(bots.size()); i++) {
        auto& a = bots[i];
        if (!a.alive() || a.team == 0)
            continue;
        V3 q = a.p + Z * 1.016f;
        float d = dist(q, p);
        if (d < 7.66f && (map.visible(p, q) || map.visible(p, a.eye()))) {
            hitAgent(i, (1 - smooth(1.61f, 7.66f, d)) * 228.f, false, you);
            a.acquire += .82f;
            a.cooldown = std::max(a.cooldown, .82f);
        }
    }
    float d = dist(p, player.eye());
    if (d < 4.7f && map.visible(p, player.eye()))
        hurt((1 - smooth(.52f, 4.7f, d)) * 62, p, noTarget);
    particles.push_back({p, {}, 0, .382f, 5.7f, Effect::Blast});
    for (int i = 0; i < 52; i++) {
        V3 v = fxRand.direction() * fxRand.span(2.29f, 15.37f);
        if (p.z < .84f)
            v.z = fabsf(v.z);
        particles.push_back({p, v, 0, fxRand.span(.38f, 1.02f), fxRand.span(.01f, .04f),
                             i % 4 == 0 ? Effect::Fragment : Effect::Ember});
    }
    for (int i = 0; i < 15; i++) {
        V3 v = fxRand.direction() * fxRand.span(1.04f, 4.26f) + Z * 2.61f;
        particles.push_back({p, v, 0, fxRand.span(1.22f, 2.36f), fxRand.span(1.42f, 3.06f), Effect::Smoke});
    }
    spatialSound(Sfx::Burst, p, 1.69f);
    engaged = 4.5f;
}
void Game::effects(float dt) {
    tickList(tracers, dt, .09f);
    tickList(impacts, dt, 22);
    tickList(directions, dt, 1.24f);
    tickList(feed, dt, 4.63f);
    for (auto& p : pulses) {
        p.timer -= dt;
        p.vel.z -= 15.8f * dt;
        float speed = p.vel.len();
        V3 dir = p.vel.unit();
        auto hit = map.cast(p.p, dir, speed * dt + .106f);
        if (hit.d < speed * dt + .106f && hit.n.len2() > .15f) {
            p.p += dir * std::max(0.f, hit.d - .11f);
            p.vel = (p.vel - hit.n * 1.51f * dot(p.vel, hit.n)) * .73f;
            if (speed > 2.4f)
                spatialSound(Sfx::Bounce, p.p, .83f);
        } else
            p.p += p.vel * dt;
        if (p.timer <= 0)
            explode(p.p + Z * .113f);
    }
    pulses.erase(std::remove_if(pulses.begin(), pulses.end(), [](Pulse p) { return p.timer <= 0; }),
                 pulses.end());
    for (auto& a : particles) {
        a.age += dt;
        if (a.kind == Effect::Dust || a.kind == Effect::Smoke)
            a.vel *= expf(-2.136f * dt);
        else if (a.kind != Effect::Blast)
            a.vel.z -= dt * 14;
        a.p += a.vel * dt;
        if (a.p.z < .023f) {
            a.p.z = .023f;
            a.vel.z = fabsf(a.vel.z) * .372f;
            a.vel *= .68f;
        }
    }
    particles.erase(
        std::remove_if(particles.begin(), particles.end(), [](Particle a) { return a.age >= a.life; }),
        particles.end());
}
void Game::step(Input& controls, float dt) {
    if (finished)
        return;
    time += dt;
    for (float* t : {&mark, &bonusTime, &messageTime, &promptTime, &checkpointTime, &radioTime, &comboTimer,
                     &recon, &lootDelay, &engaged, &player.safety, &player.pain, &player.recovery, &fade})
        dec(*t, dt);
    effects(dt);
    if (ending) {
        if (!player.alive())
            player.down += dt;
        for (auto& a : bots)
            if (!a.alive())
                a.death += dt;
        endCountdown -= dt;
        if (endCountdown <= 0)
            finished = true;
        controls.edges();
        return;
    }
    elapsed += dt;
    if (player.alive()) {
        if (player.recovery <= 0)
            player.health = std::min(100.f, player.health + (difficulty == 2 ? 22.f : 29.f) * dt);
        move(controls, dt);
        weapons(controls, dt);
    } else if (squadMode(mode)) {
        player.down += dt;
        if (player.down >= 2.68f) {
            V3 p = findSpawn(0, region);
            respawn(p, angle(V3{0, arenas[region].center(), 0} - p), false);
            tell("SPAWN PROTECTION", 1.34f);
        }
    }
    if (!ending)
        simulateAgents(dt);
    if (!ending)
        objectives(controls, dt);
    if (!ending && squadMode(mode) && profile->opt.replays) {
        if (player.alive() || player.down <= .002f)
            record();
        if (replayPlaying())
            updateReplay();
    }
    if (mode == Mode::Campaign && phase == Phase::Clear)
        rotorVolume = .52f * (1 - smooth(2.3f, 10.f, time));
    else if (phase != Phase::Evacuate)
        rotorVolume = 0;
    controls.edges();
}
void Game::draw(Frame& f, const Models& models, float aspect) const {
    f.clear();
    if (mode != Mode::Campaign)
        f.lighting = arenas[region].lighting;
    if (replayPlaying()) {
        replay(f, models, aspect);
        return;
    }
    auto& p = player;
    const auto& setting = profile->opt;
    float dead = ease(p.down * 1.38f), motion = setting.shake * .01f, ads = ease(p.ads);
    float impactLevel = p.pain * p.pain;
    float roll = p.roll * .118f + .004f * p.speed * sinf(p.phase) + sinf(time * 34) * impactLevel * .024f;
    float shakeYaw = .012f * impactLevel * cosf(37 * time);
    V3 pos = p.eye() +
             Z * (motion * (p.land + cosf(p.phase * 2) * p.speed * (.026f + .014f * p.run) * (1 - .77f * ads)));
    pos.z = mix(pos.z, p.p.z + .319f, dead);
    TR cam = face(pos, p.yaw + p.kickYaw + shakeYaw * motion, p.pitch + p.rise + dead * .18f,
                  roll * motion + dead * 1.07f);
    float zoom = mix(1.f, guns[p.weapon].zoom, ads) * (1 + .068f * p.run);
    // Keep enough peripheral vision in tall, tiled desktop windows.
    float aspectBoost = clamp(sqrtf(1.55f / aspect), 1.f, 1.42f);
    f.view = {cam, 2 * atanf(tanf(setting.fov * .5f * deg) * .5625f * zoom * aspectBoost), aspect};
    f.time = time;
    f.damage = sat(p.pain * 1.6f);
    f.low = 1 - smooth(0, 47, p.health);
    f.flash = p.flash;
    f.dark = std::max({dead * .54f, sat(fade / .285f), ending ? sat(.82f - endCountdown) : 0.f});
    map.draw(f, used, time);
    if (mode == Mode::Control) {
        Ink zoneInk = Ink(zoneOwner == 0 ? 0x3ac8de : zoneOwner == 1 ? 0xff3721 : 0xffad32, Light);
        V3 center = zone() + Z * .053f;
        for (int i = 0; i < 48; i++) {
            float a = tau * i / 48, b = tau * (i + .83f) / 48;
            V3 u = forward(a) * zoneRadius, v = forward(b) * zoneRadius;
            f.fx.quad(center + u * .954f, center + u, center + v, center + v * .954f, zoneInk, Z);
            if (i % 4 == 0) {
                V3 q = center + u;
                f.fx.rod(q, q + Z * (.17f + .08f * cosf(time * 4)), .024f, zoneInk, 6);
                f.sprites.push_back({q, .63f, {zoneInk.col, .39f}, 1});
            }
        }
    }
    for (auto& a : bots) {
        if (!a.alive() && a.death > 4.7f)
            continue;
        V3 q = a.p;
        if (!a.alive())
            q.z -= .71f * smooth(3.71f, 4.68f, a.death);
        float walkSpeed = sat(a.vel.xy().len() / 3.67f);
        models.actor(f, {q, a.yaw, a.pitch, a.phase, walkSpeed, sat(a.death * 1.77f), a.hit * 7.89f,
                         a.flash * 10.3f, 1, a.role, a.team, a.vel});
        if (a.alive() && a.role == Scout && a.sight && a.target == you && a.cooldown < .36f &&
            a.acquire <= .3f) {
            V3 gleam = a.eye() + Z * .11f + forward(a.yaw) * .45f;
            f.sprites.push_back({gleam, .71f, {0xff5b30, .92f}, 1});
        }
    }
    if (mode == Mode::Campaign && cp == 0 && time < 12) {
        models.aircraft(f, {-23.41f + time * 9.3f, 60.14f - time * 3.79f, 20.63f + sinf(time * .51f) * 1.4f},
                        1.93f, -.067f, .126f, time * 29);
    }
    if (mode == Mode::Campaign && phase == Phase::Evacuate) {
        float t = ease(heli / 8);
        V3 heliPos =
            extract + V3{(1 - t) * 54, 3.61f + (1 - t) * 42, 2.99f + (1 - t) * 33 + sinf(time * 2.16f) * .16f};
        models.aircraft(f, heliPos, -2.27f + t * 1.02f, .13f * (1 - t) + .018f * sinf(time * 2.06f),
                        -.11f * (1 - t), time * 32);
        if (t > .76f)
            for (int i = 0; i < 28; i++) {
                float a = i * 2.618f, b = periodic(time * 1.09f + i * .731f, 1);
                V3 q = extract + forward(a) * (3.86f + b * 6.2f) + Z * (b * 1.07f);
                f.sprites.push_back({q, 2.49f, {0xdbc59f, sinf(pi * b) * .36f}, 0, time * .64f + i});
            }
    }
    for (auto& b : pulses) {
        f.scene.add(models.grenade, face(b.p, time * 7, time * 13));
        f.sprites.push_back({b.p, .52f, {0xffb238, .82f}, 1});
    }
    for (auto& t : tracers) {
        float s = t.age / .09f, len = dist(t.a, t.b);
        float frac = t.hostile ? .62f * s : .53f * s + .17f;
        V3 a = mix(t.a, t.b, frac), b = mix(t.a, t.b, std::min(1.f, frac + std::min(.43f, 6.9f / len)));
        V3 n = cross(a - cam.p, b - a).unit() * (.011f * (1 - s) + .001f);
        f.fx.quad(a - n, b - n, b + n, a + n, Ink(V3{2.16f, 1.14f, .49f} * (1 - .64f * s), Light));
    }
    for (auto& a : impacts) {
        if (dist(cam.p, a.p) > 50)
            continue;
        TR b = axisZ(a.p, a.normal);
        auto& m = f.fx;
        m.t = b;
        m.rod({}, Z * .003f, .046f, {0x4a4238, Rock}, 7, .03f);
        m.rod(Z * .003f, Z * .006f, .027f, {0x1f2021, Rock}, 7);
        m.t = {};
    }
    for (auto& a : particles) {
        float t = a.age / a.life, g = 1 - t;
        switch (a.kind) {
            case Effect::Blast:
                f.sprites.push_back({a.p, a.radius * (.89f + .93f * t), {V3{3.36f, 1.69f, .67f}, g * .89f}, 1});
                f.energy = g * 6.5f;
                f.source = a.p;
                f.flash = std::max(f.flash, g * sat(8 / (1 + dist(cam.p, a.p))));
                break;
            case Effect::Dust:
            case Effect::Smoke: {
                V3 color = a.kind == Effect::Dust ? rgb(0xe1cca9)
                                                  : mix(rgb(0xff8b38), rgb(0x433d38), smooth(0, .33f, t));
                f.sprites.push_back({a.p, a.radius * (.38f + .82f * t), {color, .81f * g}, 0, t * 1.83f});
                break;
            }
            case Effect::Shell:
                f.scene.add(models.caseMesh,
                            face(a.p, std::min(1.f, a.age) * 23.73f, a.p.z < .08f ? 0 : a.age * 28));
                break;
            case Effect::Ember:
            case Effect::Spark: {
                V3 v = a.vel * .043f * g;
                f.fx.rod(a.p, a.p + v, a.radius * g, {V3{2.74f, 1.32f, .406f} * g, Light}, 4, .001f);
                f.sprites.push_back({a.p, .18f, {0xff9836, g * .66f}, 1});
                break;
            }
            case Effect::Fragment: f.fx.box(a.p, white * (a.radius * 1.21f), {0x816544, Rock}); break;
        }
    }
    if (p.alive() && !ending) {
        HandPose pose;
        pose.weapon = p.weapon;
        pose.ads = p.ads;
        pose.clock = time;
        pose.reload = p.loading > 0 ? 1 - p.loading / guns[p.weapon].reload : 0;
        pose.switching = 1 - fabsf(1 - p.swapping / .166f);
        pose.sprint = p.run;
        pose.kick = p.back;
        pose.flash = p.flash;
        pose.stride = p.phase;
        pose.speed = p.speed * motion;
        pose.swayX = p.swayX;
        pose.swayY = p.swayY;
        pose.tilt = p.roll;
        pose.landing = p.land * motion;
        pose.toss = p.toss > 0 ? 1 - p.toss / .59f : 0;
        pose.mantle = sinf(pi * p.climb);
        models.hands(f, pose);
    }
}
} // namespace dl
