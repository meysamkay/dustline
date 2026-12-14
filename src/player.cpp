#include "game.hpp"

namespace dl {
void Game::look(float dx, float dy, bool controller) {
    auto& p = player;
    if (!p.alive() || ending)
        return;
    auto& s = profile->opt;
    float zoom = mix(1.f, guns[p.weapon].zoom, ease(p.ads));
    float sensitivity = controller ? (.86f + s.stickSensitivity * .057f) : (.00028f + s.sensitivity * .000034f);
    float gain = sensitivity * sqrtf(zoom) * (.39f + .61f * zoom);
    dx = clamp(dx, -1600.f, 1600.f) * gain;
    dy = clamp(dy, -1600.f, 1600.f) * gain * (s.invert ? -1.f : 1.f);
    p.yaw = wrap(p.yaw + dx);
    p.pitch = clamp(p.pitch - dy, -1.46f, 1.46f);
    p.swayX = clamp(p.swayX - dx * .022f, -.017f, .017f);
    p.swayY = clamp(p.swayY + dy * .018f, -.013f, .013f);
}

void Game::move(const Input& in, float dt) {
    Player& p = player;
    p.stepOffset *= expf(-18 * dt);
    p.land *= expf(-10 * dt);
    p.swayX *= expf(-11 * dt);
    p.swayY *= expf(-11 * dt);
    float moveSide = clamp(int(in.right) - int(in.left) + in.stick.x, -1.f, 1.f);
    float moveFront = clamp(int(in.up) - int(in.down) - in.stick.y, -1.f, 1.f);
    bool sprint = in.run && moveFront > 0 && !in.aim && !in.fire && !in.pressFire && !in.crouch &&
                  p.loading <= 0 && p.toss <= 0;
    p.run = mix(p.run, sprint ? 1.f : 0.f, response(12, dt));
    V3 front = forward(p.yaw), across = right(p.yaw), wish = front * moveFront + across * moveSide;
    if (wish.len2() > 1)
        wish = wish.unit();
    if (p.climb > 0) {
        p.climb = std::max(0.f, p.climb - dt / .39f);
        float t = 1 - p.climb;
        p.p = mix(p.climbFrom, p.climbTo, smooth(.23f, 1, t));
        p.p.z = mix(p.climbFrom.z, p.climbTo.z, ease(t * 1.4f)) + .119f * sinf(t * pi);
        p.vel = {};
        p.grounded = p.climb <= 0;
        if (p.grounded) {
            p.land = -.074f;
            sound(Sfx::Land, .69f);
        }
        return;
    }
    if (in.crouchPressed && p.grounded && p.vel.xy().len() > 6.3f && p.slide <= 0) {
        p.slide = .74f;
        p.vel = V3(p.vel.xy().unit() * 9.63f, 0);
        sound(Sfx::Slide);
    }
    p.slide = std::max(0.f, p.slide - dt);
    bool crouching = in.crouch || p.slide > .02f || !map.free(p.p, .348f, 1.79f);
    p.crouch = approach(p.crouch, crouching ? 1.f : 0.f, dt * 7.35f);
    float speed = mix(5.34f, 8.456f, p.run);
    speed *= mix(1.f, .565f, p.crouch) * mix(1.f, .593f, p.ads);
    if (moveFront < 0)
        speed *= .825f;
    V3 goal = wish * speed;
    if (p.slide > 0) {
        V2 v = (p.vel.xy().unit() + wish.xy() * (dt * .94f)).unit() * mix(2.65f, 9.63f, ease(p.slide / .74f));
        p.vel.x = v.x;
        p.vel.y = v.y;
    } else {
        float a = p.grounded ? response(wish.len2() > .1f ? 15.98f : 21.21f, dt) : response(3.25f, dt);
        p.vel.x = mix(p.vel.x, goal.x, a);
        p.vel.y = mix(p.vel.y, goal.y, a);
    }
    if (in.jump && p.grounded) {
        if (moveFront >= 0)
            for (float reach : {.644f, .862f, 1.05f}) {
                V3 dest = p.p + front * reach;
                float top = map.floorAt(dest, .16f, 1.58f), rise = top - p.p.z;
                if (rise < .43f || rise > 1.58f)
                    continue;
                dest.z = top;
                if (!map.free(dest, .36f, 1.81f) || !map.free({p.p.xy(), top}, .35f, 1.81f))
                    continue;
                V3 above{p.p.xy(), top + .22f};
                if (!map.visible(above, dest + Z * .22f))
                    continue;
                p.climb = 1;
                p.climbFrom = p.p;
                p.climbTo = dest;
                p.slide = 0;
                p.grounded = false;
                sound(Sfx::Jump, .75f);
                return;
            }
        if (map.free(p.p + Z * .12f, .348f, p.height())) {
            p.vel.z = 6.075f;
            p.slide = 0;
            p.grounded = false;
            sound(Sfx::Jump);
        }
    }
    // Keep mobile characters separated without letting one push another through cover.
    for (auto& a : bots) {
        if (!a.alive() || fabsf(p.p.z - a.p.z) > 1.4f)
            continue;
        V2 d = (p.p - a.p).xy();
        float len = d.len();
        if (len > .683f || len < .00001f)
            continue;
        V2 n = d / len, v = p.vel.xy();
        float push = std::max(0.f, (.683f - len) * 16 - dot(n, v));
        p.vel += V3(n, 0) * push;
    }
    V3 before = p.p;
    bool onGround = p.grounded;
    float oldZ = p.vel.z;
    map.move(p.p, p.vel, p.grounded, p.height(), .348f, dt);
    if (p.grounded && onGround)
        p.stepOffset = clamp(p.stepOffset + before.z - p.p.z, -.265f, .24f);
    if (!onGround && p.grounded && oldZ < -2.66f) {
        sound(Sfx::Land, clamp(-oldZ * .111f, .35f, 1.2f));
        p.land = std::max(-.13f, oldZ * .012f);
    }
    float planar = p.vel.xy().len();
    p.speed = mix(p.speed, sat(planar / 5.6f) * (p.grounded ? 1.f : .19f), response(15.f, dt));
    p.roll = mix(p.roll, -moveSide * .095f - (p.slide > 0 ? .45f : 0), response(9, dt));
    if (p.grounded && planar > .5f && p.slide <= 0) {
        float distStep = flatDist(before, p.p);
        p.phase += distStep * mix(2.07f, 1.862f, p.run);
        p.footTimer -= distStep;
        if (p.footTimer <= 0) {
            sound(Sfx::Step, (.42f + .509f * p.run) * (1 - .56f * p.crouch), fxRand.span(.91f, 1.16f));
            p.footTimer += mix(1.51f, 1.68f, p.run);
        }
    } else
        p.footTimer = std::min(p.footTimer, .37f);
}

void Game::select(int id) {
    auto& p = player;
    if (id < 0 || id >= WeaponCount || id == p.pending || p.toss > 0)
        return;
    p.loading = 0;
    p.pending = id;
    p.swapping = .332f;
    p.cooldown = std::min(p.cooldown, .27f);
    sound(Sfx::Switch);
}
void Game::reload() {
    auto& p = player;
    int w = p.weapon;
    if (p.mag[w] >= guns[w].size || p.reserve[w] <= 0 || p.loading > 0 || p.swapping > 0 || p.toss > 0 ||
        p.climb > 0)
        return;
    p.loading = guns[w].reload;
    sound(Sfx::Drop);
}
void Game::weapons(const Input& in, float dt) {
    auto& p = player;
    p.cooldown = std::max(0.f, p.cooldown - dt);
    p.bloom = std::max(0.f, p.bloom - dt * 1.19f);
    p.back *= expf(-15.6f * dt);
    p.flash = std::max(0.f, p.flash - dt * 17.2f);
    p.rise *= expf(-10.8f * dt);
    p.kickYaw *= expf(-12.81f * dt);
    if (in.weapon >= 0)
        select(in.weapon);
    if (p.swapping > 0) {
        p.swapping = std::max(0.f, p.swapping - dt);
        if (p.swapping <= .166f)
            p.weapon = p.pending;
    }
    int w = p.weapon;
    auto& g = guns[w];
    if (in.throwItem && p.toss <= 0 && p.swapping <= 0 && p.climb <= 0) {
        if (p.grenades > 0) {
            p.loading = 0;
            p.toss = .59f;
            p.grenades--;
            sound(Sfx::Toss);
        } else
            tell("NO PULSE GRENADES", .97f);
    }
    if (p.toss > 0) {
        float t = p.toss;
        p.toss = std::max(0.f, t - dt);
        if (t > .357f && p.toss <= .357f) {
            V3 d = (p.dir() + Z * .186f).unit();
            V3 from = p.eye();
            pulses.push_back({from, d * 19.4f + p.vel * .34f, 1.447f});
            p.safety = 0;
        }
    }
    if (in.reload)
        reload();
    if (p.loading > 0) {
        float last = p.loading;
        p.loading = std::max(0.f, last - dt);
        if (last > g.reload * .414f && p.loading <= g.reload * .414f)
            sound(Sfx::Insert);
        if (last > g.reload * .131f && p.loading <= g.reload * .131f)
            sound(Sfx::Ready);
        if (p.loading <= 0) {
            int add = std::min(g.size - p.mag[w], p.reserve[w]);
            p.mag[w] += add;
            p.reserve[w] -= add;
        }
    }
    bool ready = p.loading <= 0 && p.swapping <= 0 && p.toss <= 0 && p.climb <= 0;
    bool zoom = ready && in.aim && p.slide <= 0 && p.run < .3f;
    p.ads = approach(p.ads, zoom ? 1.f : 0.f, dt * (zoom ? (w == Vantage ? 4.2f : 6.45f) : 8.35f));
    if (!ready || p.cooldown > 0)
        return;
    if (in.fire || in.pressFire) {
        if (p.mag[w] > 0) {
            fire();
            return;
        }
        if (p.reserve[w] > 0)
            reload();
        else if (in.pressFire) {
            sound(Sfx::Empty);
            tell("EMPTY   /   SWITCH WEAPON");
            for (int i = 1; i < 3; i++) {
                int next = (w + i) % 3;
                if (p.mag[next] + p.reserve[next] > 0) {
                    select(next);
                    break;
                }
            }
        }
    }
    if (p.mag[w] == 0 && p.reserve[w] > 0)
        reload();
}
Target Game::trace(V3 from, V3 dir, int owner, float reach) const {
    auto env = map.cast(from, dir, reach);
    Target best{noTarget, env.d, env.n};
    int team = owner == you ? 0 : bots[owner].team;
    auto check = [&](V3 p, int idx, float height, float r) {
        float head = raySphere(from, dir, p + Z * (height - .182f), r * .69f);
        float upper =
            Box::from(p + Z * (height * .626f), {r * 1.94f, r * 1.94f, height * .449f}).ray(from, dir, best.d);
        float lower =
            Box::from(p + Z * (height * .212f), {r * 1.65f, r * 1.56f, height * .416f}).ray(from, dir, best.d);
        float nearest = std::min({head, upper, lower});
        if (nearest < best.d) {
            bool critical = head <= nearest + .018f;
            best = {idx, nearest, -dir, critical, critical ? 2.28f : lower < upper ? .73f : 1.f};
        }
    };
    if (team == 1 && player.alive())
        check(player.p, you, player.height(), .316f);
    for (int i = 0; i < int(bots.size()); i++) {
        auto& a = bots[i];
        if (!a.alive() || a.team == team)
            continue;
        check(a.p, i, 1.836f, a.role == Guard ? .391f : .333f);
    }
    return best;
}
void Game::fire() {
    auto& p = player;
    int w = p.weapon;
    auto& g = guns[w];
    p.safety = 0;
    p.mag[w]--;
    p.cooldown = g.delay;
    shots++;
    p.slide = 0;
    p.run = 0;
    auto dir = p.dir();
    auto eye = p.eye();
    auto side = right(p.yaw), up = cross(side, dir);
    bool connected = false;
    float ads = ease(p.ads);
    float error = g.spread * (1 + p.bloom * .736f + p.speed * .31f) *
                  (w == Ember ? mix(1.f, .77f, ads) : mix(1.f, .056f, ads));
    if (w == Vantage)
        error += .037f * (1 - ads);
    if (!p.grounded)
        error += .018f;
    for (int round = 0; round < g.pellets; round++) {
        float bearing = rng.next() * tau, cone = error * sqrtf(rng.next());
        if (round == 0 && w == Ember)
            cone = 0;
        V3 shot = (dir + (side * cosf(bearing) + up * sinf(bearing)) * cone).unit();
        auto target = trace(eye, shot, you);
        V3 dest = eye + shot * target.d;
        if (target.id >= 0) {
            connected = true;
            float drop = w == Ember ? mix(1.f, .42f, smooth(7, 23, target.d)) : 1.f;
            hitAgent(target.id, g.damage * target.scale * drop, target.head, you);
            impact(dest, -shot, true, round == 0);
        } else if (target.d < 149.f)
            impact(dest, target.n, false, round < 2);
        if ((round == 0 || round == 4) && target.d > 2.4f) {
            V3 start = eye + dir * .92f + side * (.125f * (1 - ads)) - Z * .132f;
            tracers.push_back({start, dest, 0, false});
        }
    }
    if (connected)
        hits++;
    for (auto& b : bots)
        if (b.alive() && b.team == 1 && dist(b.p, p.p) < 30 && area(b.p.y) == area(p.p.y)) {
            b.alert = 5.5f;
            b.last = p.p;
        }
    particles.push_back({eye + dir * .46f + side * .22f - Z * .128f,
                         side * fxRand.span(2.14f, 3.39f) + Z * 1.21f, 0, 2.5f, .05f, Effect::Shell});
    sound(w == 0 ? Sfx::Auto : w == 1 ? Sfx::Scatter : Sfx::Precision, 1, fxRand.span(.938f, 1.046f));
    float pressure = g.kick * mix(1.f, .667f, ads);
    p.flash = 1;
    p.back = pressure * .82f;
    p.rise += pressure * (w == Kestrel ? .0104f : .021f);
    p.kickYaw += rng.span(-.0034f, .0034f) * pressure;
    p.bloom = std::min(1.f, p.bloom + .213f);
    engaged = 4.24f;
}
void Game::hitAgent(int idx, float damage, bool head, int source) {
    auto& a = bots[idx];
    if (!a.alive() || a.safety > 0 || ending)
        return;
    a.health -= damage;
    a.hit = .126f;
    a.alert = 6.5f;
    a.mark = 2.39f;
    if (source == you) {
        a.last = player.p;
        a.think = 0;
        if (mark <= 0 || !markKill) {
            markHead = head;
            markKill = !a.alive();
        }
        mark = .169f;
        sound(head ? Sfx::Critical : Sfx::Hit, .71f);
    } else if (source >= 0)
        a.last = bots[source].p;
    if (a.alive())
        return;
    a.deaths++;
    a.death = .001f;
    a.vel = {};
    a.flash = 0;
    int team = 1 - a.team;
    if (mode == Mode::Team)
        squad[team]++;
    if (source == you) {
        kills++;
        streak++;
        killedInWave++;
        combo = comboTimer > 0 ? combo + 1 : 1;
        comboTimer = 2.05f;
        int points = (head ? 150 : 100) + (a.role == Guard ? 50 : 0) + (combo > 1 ? 25 : 0);
        award(points, combo >= 3        ? "MULTI KILL"
                      : combo == 2      ? "DOUBLE KILL"
                      : head            ? "HEADSHOT"
                      : a.role == Guard ? "HEAVY DOWN"
                                        : "ELIMINATION");
        sound(Sfx::Down);
        if (streak % 5 == 0) {
            sound(Sfx::Streak);
            recon = 16;
            tell(str("%d STREAK   /   RECON ONLINE", streak), 2.23f);
        }
    } else if (source >= 0)
        bots[source].kills++;
    feed.push_back({nameOf(source), nameOf(idx), team, 0, head});
}
void Game::hurt(float damage, V3 origin, int source) {
    auto& p = player;
    if (!p.alive() || p.safety > 0 || ending)
        return;
    if (difficulty == 0)
        damage *= .626f;
    else if (difficulty == 2)
        damage *= 1.268f;
    p.health = std::max(0.f, p.health - damage);
    p.recovery = 3.66f;
    p.pain = std::min(1.f, p.pain + .419f + damage * .014f);
    p.rise += .006f * (profile->opt.shake * .01f);
    directions.push_back({angle(origin - p.p), 0});
    engaged = 4.65f;
    sound(Sfx::Wound, std::min(1.f, .52f + damage * .021f), fxRand.span(.91f, 1.06f));
    if (p.alive())
        return;
    killer = source;
    p.down = .001f;
    p.vel = {};
    p.ads = 0;
    p.toss = 0;
    p.loading = 0;
    p.flash = 0;
    deaths++;
    if (source >= 0) {
        bots[source].kills++;
        if (mode == Mode::Team)
            squad[1]++;
        feed.push_back({nameOf(source), "YOU", 1, 0, false});
    }
    if (!squadMode(mode))
        finish(false);
    else
        sound(Sfx::Lose, .52f);
}
} // namespace dl
