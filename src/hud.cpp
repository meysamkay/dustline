#include "game.hpp"

namespace dl {
namespace {
constexpr Color whiteHud = 0xfffef6, soft = 0xd0d9d6, cyan = 0x71e0ee, amber = 0xffa340, danger = 0xff513b,
                night = 0x071113;
void line(Canvas& c, V2 a, V2 b, float width, Color col) {
    c.line(a, b, width + 2, night.fade(.668f));
    c.line(a, b, width, col);
}
void tip(Canvas& c, V2 center, V2 dir, float size, Color col, bool notch = false) {
    V2 front = center + dir * size, back = center - dir * size * .71f, side = dir.perp() * (size * .72f);
    if (notch) {
        c.tri(front, back - side, center, col);
        c.tri(front, center, back + side, col);
    } else
        c.tri(front, back - side, back + side, col);
}
void star(Canvas& c, V2 p, float radius, Color col) {
    for (int i = 0; i < 5; i++) {
        float a = i * tau / 5 - pi * .5f;
        auto v = [&](float b, float r) { return p + V2{cosf(b), sinf(b)} * r; };
        c.quad(p, v(a - .631f, radius * .494f), v(a, radius), v(a + .631f, radius * .494f), col);
    }
}
void compass(Canvas& c, float yaw) {
    float cx = c.w * .5f, cy = 34;
    const char* bearings[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    for (int a = 0; a < 360; a += 5) {
        float off = wrap(a * deg - yaw) / deg;
        if (fabsf(off) > 53)
            continue;
        float x = cx + off * 4.26f, alpha = 1 - smooth(34, 53, fabsf(off));
        bool big = a % 15 == 0, cardinal = a % 45 == 0;
        c.rect(x - .75f, cy + 11, big ? 1.65f : 1.08f, big ? 9 : 4.91f,
               whiteHud.fade(alpha * (big ? .91f : .6f)));
        if (big) {
            std::string label = cardinal ? bearings[a / 45] : str("%d", a);
            c.shadowText(cardinal ? Bold : Mono, label, x, cy - (cardinal ? 11 : 9), cardinal ? 14 : 11,
                         (cardinal ? whiteHud : soft).fade(alpha), 1, .5f);
        }
    }
    tip(c, {cx, 63}, {0, -1}, 6, amber);
}
void radar(Canvas& c, const Game& g, float x, float y, float s, bool tactical) {
    auto& p = g.player;
    int region = area(p.p.y);
    float low = arenas[region].south, high = arenas[region].north;
    float range = tactical ? 31.41f : 19.6f;
    V2 center = tactical ? V2(0, (low + high) * .5f) : p.p.xy();
    float k = s / (range * 2);
    auto toMap = [&](V2 pos) {
        return V2{x + s * .5f, y + s * .5f} + V2{pos.x - center.x, center.y - pos.y} * k;
    };
    auto visible = [&](V2 b, float m = 0) {
        return b.x > x + m && b.x < x + s - m && b.y > y + m && b.y < y + s - m;
    };
    auto clipped = [&](V2 b, float m) {
        return V2{clamp(b.x, x + m, x + s - m), clamp(b.y, y + m, y + s - m)};
    };
    c.rect(x, y, s, s, night.fade(.79f));
    if (!tactical) {
        for (int i = 1; i < 4; i++) {
            c.rect(x + s * i / 4, y, 1, s, soft.fade(.09f));
            c.rect(x, y + s * i / 4, s, 1, soft.fade(.09f));
        }
    }
    for (int i = -2; i < int(g.map.solids.size()); i++) {
        Box r = i < 0 ? g.map.door(-1 - i) : g.map.solids[i];
        if (r.lo.z > 2.87f || r.hi.z < .44f)
            continue;
        V2 a = toMap({r.lo.x, r.hi.y}), b = toMap({r.hi.x, r.lo.y});
        if (a.x > x + s || a.y > y + s || b.x < x || b.y < y)
            continue;
        a = clipped(a, 0);
        b = clipped(b, 0);
        float w = std::max(1.f, b.x - a.x), h = std::max(1.f, b.y - a.y);
        bool highWall = r.hi.z > 1.72f;
        c.rect(a.x, a.y, w, h, (highWall ? soft : cyan).fade(highWall ? .27f : .153f));
        if (w > 1.6f && h > 1.6f)
            c.border({a.x, a.y, w, h}, .87f, whiteHud.fade(highWall ? .45f : .22f));
    }
    V2 self = toMap(p.p.xy());
    if (!tactical) {
        float start = p.yaw - pi / 2 - .79f;
        for (int i = 0; i < 16; i++) {
            float a = start + .099f * i, b = a + .099f;
            c.vert(self, cyan.fade(.37f));
            c.vert(self + V2{cosf(a), sinf(a)} * (s * .47f), cyan.fade(0));
            c.vert(self + V2{cosf(b), sinf(b)} * (s * .47f), cyan.fade(0));
        }
    }
    bool scan = g.recon > 0;
    if (scan && !tactical) {
        float wave = periodic(g.time * .72f, 1.f);
        c.arc(self, s * .48f * wave, 2, 0, tau, cyan.fade(.8f * (1 - wave)));
    }
    if (g.mode == Mode::Control) {
        V2 middle = toMap(g.zone().xy());
        if (visible(middle, zoneRadius * k)) {
            Color tint = g.zoneOwner == 0 ? cyan : g.zoneOwner == 1 ? danger : amber;
            c.disc(middle, zoneRadius * k, tint.fade(.22f));
            c.arc(middle, zoneRadius * k, 1.7f, 0, tau, tint);
        }
    }
    bool last = !squadMode(g.mode) && g.hostileCount() <= 2;
    for (auto& a : g.bots) {
        if (!a.alive())
            continue;
        V2 b = toMap(a.p.xy());
        if (a.team == 1) {
            if (!scan && !last && a.mark <= 0 && !a.sight && dist(a.p, p.p) > 8)
                continue;
            if (!visible(b, 4) && !last && !scan)
                continue;
            b = clipped(b, 6);
            c.glow(b, 12, danger.fade(.48f));
            c.disc(b, tactical ? 6 : 4, danger, 12);
        } else if (visible(b, 5))
            tip(c, b, {sinf(a.yaw), -cosf(a.yaw)}, 6, cyan);
    }
    for (int i = 0; i < 6; i++) {
        V2 q = toMap(supplies[i].xy());
        if (!visible(q, 5) || g.supplyTimes[i] > 0)
            continue;
        c.rect(q.x - 4, q.y - 1.2f, 8, 2.4f, cyan);
        c.rect(q.x - 1.2f, q.y - 4, 2.4f, 8, cyan);
    }
    for (auto& goal : g.goals()) {
        V2 q = clipped(toMap(goal.p.xy()), 8);
        c.diamond(q, 8, 2.2f, amber);
        if (tactical)
            c.shadowText(Bold, goal.tag, q.x, q.y + 12, 12, amber, 1, .5f);
    }
    tip(c, self, {sinf(p.yaw), -cosf(p.yaw)}, 12, night);
    tip(c, self, {sinf(p.yaw), -cosf(p.yaw)}, 9, whiteHud, true);
    c.border({x, y, s, s}, 1.23f, soft.fade(.68f));
    for (float i : {-1.f, 1.f})
        for (float j : {-1.f, 1.f}) {
            V2 a{x + s * (.5f + i * .5f), y + s * (.5f + j * .5f)};
            c.line(a, a - V2{i * 13, 0}, 2.25f, whiteHud);
            c.line(a, a - V2{0, j * 13}, 2.25f, whiteHud);
        }
    c.shadowText(Bold, "N", x + s * .5f, y + 5, 11, whiteHud, 0, .5f);
}

void objective(Canvas& c, const View& view, const Objective& point, float d, bool tiny) {
    float depth = 0;
    V3 pos = point.p + Z * (tiny ? 2.11f : 2.42f);
    V2 screen = view.project(pos, c.w, c.h, &depth), mid{c.w * .5f, c.h * .5f}, off = screen - mid;
    if (depth < 0) {
        float lateral = dot(pos - view.eye.p, view.eye.x);
        off = V2{lateral >= 0 ? c.w : -c.w, 120};
    }
    float limX = mid.x - 54, limY = mid.y - 164;
    bool edge = fabsf(off.x) > limX || fabsf(off.y) > limY || depth <= 0;
    if (edge) {
        float k = std::max(fabsf(off.x) / limX, fabsf(off.y) / limY);
        screen = mid + off / std::max(k, .001f);
    }
    if (screen.x < 322 && screen.y < 348)
        screen.y = 348;
    Color col = tiny ? danger : amber;
    if (tiny) {
        if (edge)
            tip(c, screen, off.unit(), 8, col);
        else {
            tip(c, screen, {0, 1}, 7, night);
            tip(c, screen, {0, 1}, 5, col);
        }
        return;
    }
    if (d < 2.7f && !edge)
        return;
    if (!edge && fabsf(screen.x - mid.x) < 65 && fabsf(screen.y - mid.y) < 89)
        screen.y = mid.y - 91;
    if (edge)
        tip(c, screen + off.unit() * 32, off.unit(), 7, col);
    float r = point.tag.size() > 2 ? 24 : 21;
    c.disc(screen, r, night.fade(.74f), 4);
    c.diamond(screen, r, 2.2f, col);
    c.text(Bold, point.tag, screen.x, screen.y - (point.tag.size() > 2 ? 5.5f : 7.1f),
           point.tag.size() > 2 ? 11.f : 14.f, col, 0, .5f, .89f);
    c.shadowText(Mono, str("%dm", int(d + .5f)), screen.x, screen.y + r + 7, 13, whiteHud, .8f, .5f);
}
void scope(Canvas& c) {
    float cx = c.w * .5f, cy = c.h * .5f, r = std::min(c.w * .42f, c.h * .475f);
    Color shade{0x020507, .986f};
    for (int i = 0; i < 128; i++) {
        float a = i * tau / 128, b = (i + 1) * tau / 128;
        V2 p{cx, cy}, d{cosf(a), sinf(a)}, e{cosf(b), sinf(b)};
        c.quad(p + d * r, p + e * r, p + e * (c.w + c.h), p + d * (c.w + c.h), shade);
    }
    c.arc({cx, cy}, r, 12, 0, tau, night.fade(.82f), 128);
    c.arc({cx, cy}, r - 11, 3.5f, 0, tau, soft.fade(.47f), 128);
    for (int i = 0; i < 4; i++) {
        V2 p{cx, cy}, d{cosf(pi * .5f * i), sinf(pi * .5f * i)};
        line(c, p + d * 11, p + d * (r - 15), 1.44f, night);
        c.line(p + d * (r * .64f), p + d * (r - 14), 6.7f, night);
        for (int j = 1; j <= 6; j++)
            c.line(p + d * (j * 36.f) - d.perp() * 4, p + d * (j * 36.f) + d.perp() * 4, 2.12f, night);
    }
    c.disc({cx, cy}, 3, danger);
}
void reticle(Canvas& c, const Game& g) {
    auto& p = g.player;
    V2 ctr{c.w * .5f, c.h * .5f};
    if (!p.alive() || g.ending)
        return;
    if (p.ads > .82f && p.weapon == Vantage)
        scope(c);
    if (p.loading <= 0 && p.toss <= 0 && p.swapping <= 0 && p.climb <= 0) {
        if (p.ads > .63f && p.weapon == Kestrel) {
            c.glow(ctr, 9, danger.fade(.77f));
            c.disc(ctr, 2.65f, 0xff4435, 16);
            for (int i = 0; i < 4; i++)
                c.arc(ctr, 12, 1.73f, i * pi * .5f + .24f, (i + 1) * pi * .5f - .24f, danger.fade(.87f), 10);
        } else if (p.ads < .85f || p.weapon == Ember) {
            float opacity = sat(1 - p.run * 1.23f) * (p.weapon == Ember ? 1 : sat(1 - p.ads));
            float r = (p.weapon == Ember     ? 31.f
                       : p.weapon == Vantage ? 27.f
                                             : 9.5f) +
                      8 * p.speed + 17 * p.bloom;
            for (int i = 0; i < 4; i++) {
                V2 d{cosf(pi * .5f * i), sinf(pi * .5f * i)};
                c.line(ctr + d * (r - .5f), ctr + d * (r + 11.2f), 4, night.fade(.566f * opacity));
                c.line(ctr + d * r, ctr + d * (r + 10), 2.23f, whiteHud.fade(opacity));
                if (p.weapon == Ember)
                    c.arc(ctr, r, 1.6f, i * pi * .5f + .33f, (i + 1) * pi * .5f - .33f, whiteHud.fade(opacity),
                          10);
            }
            c.disc(ctr, 2.56f, night.fade(.7f));
            c.disc(ctr, 1.5f, whiteHud);
        }
    }
    if (g.mark > 0) {
        Color col = g.markKill ? danger : g.markHead ? amber : whiteHud;
        for (int i = 0; i < 4; i++) {
            V2 d{cosf(pi * .5f * i + pi * .25f), sinf(pi * .5f * i + pi * .25f)};
            line(c, ctr + d * 8, ctr + d * (g.markKill ? 23.f : 18.f), 3, col.fade(sat(g.mark * 14)));
        }
    }
    if (g.bonusTime > 0) {
        float y = ctr.y - 24 - (1 - g.bonusTime) * 17;
        float x = ctr.x + 69;
        float alpha = sat(g.bonusTime * 4);
        c.shadowText(Display, str("+%d", g.bonus), x, y, 21, amber.fade(alpha), .25f);
        c.shadowText(Bold, g.bonusText, x, y + 29, 11, whiteHud.fade(alpha), 1.46f);
    }
    for (auto& a : g.directions) {
        float d = wrap(a.yaw - p.yaw) - pi * .5f, alpha = sat((1.24f - a.age) * 1.43f);
        c.arc(ctr, 134, 5, d - .413f, d + .413f, danger.fade(alpha), 28);
        c.arc(ctr, 138, 10, d - .285f, d + .285f, danger.fade(.25f * alpha), 20);
    }
}
void health(Canvas& c, const Game& g) {
    auto& p = g.player;
    const float x = 46, y = c.h - 83;
    Color col = p.health > 35 ? whiteHud : danger;
    c.shadowText(Display, str("%d", int(ceilf(p.health))), x + 34, y - 7, 32, col, .39f);
    c.rect(x, y + 1, 25, 8, col);
    c.rect(x + 8.5f, y - 7, 8, 24, col);
    float width = 244;
    for (int j = 0; j < 5; j++) {
        float w = (width - 12) / 5;
        float left = x + j * (w + 3);
        c.rect(left, y + 33, w, 8, night.fade(.88f));
        c.rect(left, y + 33, sat((p.health - j * 20) / 20) * w, 8, col);
    }
    if (p.health < 100 && p.recovery <= 0 && p.alive())
        c.shadowText(Mono, "RECOVERING", x + width, y + 7, 12, cyan, 1.1f, 1);
    else if (g.streak > 1)
        c.shadowText(Bold, str("%d STREAK", g.streak), x + width, y + 7, 12, amber, 1.5f, 1);
}
void ammo(Canvas& c, const Player& p, bool gamepad) {
    auto& info = guns[p.weapon];
    float x = c.w - 47, y = c.h - 47;
    int ammoN = p.mag[p.weapon];
    Color col = ammoN <= info.size * .23f ? amber : whiteHud;
    c.shadowText(Display, str("%02d", ammoN), x - 91, y - 59, 56, col, -.5f, 1);
    c.line({x - 75, y - 1}, {x - 65, y - 40}, 2.05f, soft);
    c.shadowText(Display, str("%03d", p.reserve[p.weapon]), x, y - 30, 27, soft, .41f, 1);
    float w = 161.f / info.size;
    for (int i = 0; i < info.size; i++)
        c.rect(x - 161 + i * w, y + 9, w - 1.65f, 5, i < ammoN ? col : soft.fade(.25f));
    c.shadowText(Bold, info.name, x - 1, y - 88, 14, whiteHud, 2.6f, 1);
    c.rect(x - 177, y - 62, 1.4f, 76, soft.fade(.37f));
    c.shadowText(Mono, info.style, x - 195, y - 19, 12, soft, .76f, 1);
    float q = x - 258;
    c.diamond({q, y - 46}, 12, 2, amber);
    c.disc({q, y - 46}, 4, amber, 8);
    c.shadowText(Display, str("%d", p.grenades), q + 18, y - 56, 19, whiteHud);
    keycap(c, q + 42, y - 58, gamepad ? "LB" : "G", "", soft, 10);
}
void panel(Canvas& c, const Game& g) {
    float x = (c.w - 964) * .5f, y = (c.h - 638) * .5f;
    c.rect(0, 0, c.w, c.h, {0x061011, .52f});
    c.cut({x, y, 964, 638}, 22, {0x091319, .93f});
    c.rect(x, y, 964, 4, amber);
    c.text(Display, modeName(g.mode), x + 42, y + 38, 38, whiteHud);
    c.text(Mono, str("%02d:%02d", int(g.elapsed) / 60, int(g.elapsed) % 60), x + 916, y + 51, 19, soft, 1.5f,
           1);
    if (squadMode(g.mode)) {
        for (int t = 0; t < 2; t++) {
            float left = x + 39 + t * 463;
            c.text(Bold, t == 0 ? "BLUE SQUAD" : "RED SQUAD", left, y + 136, 16, t == 0 ? cyan : danger, 2);
            c.text(Display, str("%d", g.squad[t]), left + 405, y + 122, 31, whiteHud, 0, 1);
            c.text(Mono, "OPERATOR", left, y + 201, 12, soft, 1);
            c.text(Mono, g.mode == Mode::Control ? "ZONE SEC     ELIMS   DOWNS" : "ELIMS   DOWNS", left + 405,
                   y + 201, 12, soft, 1, 1);
            int row = 0;
            auto item = [&](const std::string& name, int kills, int deaths, float zoneTime, bool me) {
                float py = y + 239 + row * 57;
                c.rect(left, py, 411, 48, me ? amber.fade(.24f) : whiteHud.fade(.076f));
                c.text(Bold, name, left + 12, py + 16, 15, me ? amber : whiteHud, .6f);
                if (g.mode == Mode::Control)
                    c.text(Mono, str("%02d", int(zoneTime)), left + 225, py + 16, 15, cyan, .4f, 1);
                c.text(Mono, str("%02d", kills), left + 307, py + 16, 15, whiteHud, .4f, 1);
                c.text(Mono, str("%02d", deaths), left + 390, py + 16, 15, whiteHud, .4f, 1);
                row++;
            };
            if (t == 0)
                item("YOU", g.kills, g.deaths, g.zoneTime, true);
            for (int i = 0; i < int(g.bots.size()); i++)
                if (g.bots[i].team == t)
                    item(g.nameOf(i), g.bots[i].kills, g.bots[i].deaths, g.bots[i].zoneTime, false);
        }
    } else {
        radar(c, g, x + 42, y + 111, 458, true);
        const char* goals[] = {"Clear the motor pool", "Open the north gate", "Disable the two relays",
                               "Start the upload",     "Defend the uplink",   "Extract by helicopter"};
        c.text(Bold, g.mode == Mode::Campaign ? "MISSION OBJECTIVES" : arenas[g.region].name, x + 548, y + 126,
               16, amber, 2);
        if (g.mode == Mode::Campaign) {
            for (int i = 0; i < 6; i++) {
                Color col = i == int(g.phase) ? amber : i < int(g.phase) ? cyan : soft.fade(.63f);
                c.text(Mono, str("%02d", i + 1), x + 548, y + 191 + 48 * i, 14, col);
                c.text(Body, goals[i], x + 591, y + 190 + 48 * i, 16, col);
            }
        } else {
            c.text(Display, str("WAVE %02d", std::max(1, g.wave)), x + 548, y + 192, 38, whiteHud);
            c.text(Body, "Eliminate each wave to resupply.", x + 548, y + 293, 14, soft);
            c.text(Body, "Blue cases restore health and ammo.", x + 548, y + 333, 14, soft);
            c.text(Mono, str("BEST WAVE  %02d", g.profile->wave), x + 548, y + 399, 14, amber, 1.4f);
        }
        c.text(Bold, str("%d ELIMS     /     %d PTS", g.kills, g.score), x + 548, y + 492, 15, whiteHud, 1);
        c.text(Mono, str("%d%% ACCURACY", 100 * g.hits / std::max(1, g.shots)), x + 548, y + 543, 14, soft, 1);
    }
    c.text(Mono, "RELEASE TAB TO RETURN", x + 918, y + 598, 12, soft, 1, 1);
}
} // namespace
} // namespace dl
namespace dl {
void Game::hud(Canvas& c, const Frame& f, const Input& in) const {
    float w = c.w, h = c.h, x = w * .5f, y = h * .5f;
    if (replayPlaying()) {
        replayHud(c, f);
        if (in.tab)
            panel(c, *this);
        return;
    }
    auto& p = player;
    bool scoped = p.weapon == Vantage && p.ads > .82f;
    c.gradient(0, 0, w, 155, night.fade(.476f), night.fade(0), true);
    c.gradient(0, h - 179, w, 179, night.fade(0), night.fade(.52f), true);
    if (!scoped) {
        for (auto& goal : goals())
            if (!inZone || (phase != Phase::Defend && mode != Mode::Control))
                objective(c, f.view, goal, flatDist(goal.p, p.p), false);
        int count = hostileCount();
        std::vector<V2> labels;
        for (int i = 0; i < int(bots.size()); i++) {
            auto& a = bots[i];
            if (!a.alive())
                continue;
            float depth = 0;
            V3 pos = a.p + Z * 2.14f;
            V2 pt = f.view.project(pos, w, h, &depth);
            if (a.team == 0) {
                if (depth > 0 && pt.x > 16 && pt.x < w - 16 && pt.y > 40 && pt.y < h - 35) {
                    tip(c, pt, {0, 1}, 7.5f, cyan);
                    bool clear = true;
                    for (auto q : labels)
                        if (fabsf(pt.x - q.x) < 78 && fabsf(pt.y - q.y) < 28)
                            clear = false;
                    if (depth < 18 && clear) {
                        labels.push_back(pt);
                        c.shadowText(Bold, nameOf(i), pt.x, pt.y - 25, 12, cyan, .96f, .5f);
                    }
                }
            } else if ((mode == Mode::Survival || (mode == Mode::Campaign && phase == Phase::Clear)) &&
                       count <= 2) {
                objective(c, f.view, {a.p, ""}, depth, true);
            } else if (depth > 0 && a.hit > 0) {
                c.rect(pt.x - 24, pt.y, 48, 4, night.fade(.8f));
                c.rect(pt.x - 24, pt.y, 48 * (a.health / a.maxHealth), 4, danger);
            }
        }
        for (auto& b : pulses) {
            float d = 0;
            V2 q = f.view.project(b.p + Z * .33f, w, h, &d);
            if (d > .16f) {
                c.diamond(q, 11, 2.38f, amber);
                c.disc(q, 3, amber);
            }
        }
    }
    reticle(c, *this);
    if (!scoped) {
        compass(c, p.yaw);
        radar(c, *this, 44, 40, 166, false);
        c.rect(44, 206, 166, 28, night.fade(.836f));
        if (recon > 0)
            c.text(Bold, str("RECON  /  %02d S", int(ceilf(recon))), 127, 215, 10.37f, cyan, 1.54f, .5f);
        else
            c.text(Bold, arenas[area(p.p.y)].name, 127, 215, 10.37f, whiteHud, 1.72f, .5f);
    }
    if (squadMode(mode)) {
        float yy = scoped ? 28 : 82;
        c.cut({x - 116, yy, 232, 42}, 7, night.fade(.83f));
        c.rect(x - 116, yy, 57, 3, cyan);
        c.rect(x + 59, yy, 57, 3, danger);
        c.text(Display, str("%02d", squad[0]), x - 87, yy + 10, 23, cyan, .5f, .5f);
        int secs = int(ceilf(std::max(0.f, 300 - elapsed)));
        c.text(Mono, str("%d:%02d", secs / 60, secs % 60), x, yy + 14, 15, whiteHud, .66f, .5f);
        c.text(Display, str("%02d", squad[1]), x + 87, yy + 10, 23, danger, .5f, .5f);
        if (mode == Mode::Control) {
            Color status = zoneOwner == 0 ? cyan : zoneOwner == 1 ? danger : amber;
            c.cut({x - 116, yy + 46, 232, 32}, 6, night.fade(.78f));
            c.text(Bold, str("%c", 'A' + zoneIndex), x - 91, yy + 55, 13, status, 0, .5f);
            c.text(Bold, progress(), x - 9, yy + 56, 11.3f, status, .81f, .5f);
            c.text(Mono, str("%02d S", int(ceilf(remaining))), x + 105, yy + 55, 12, whiteHud, .49f, 1);
            c.rect(x - 116, yy + 77, 232 * sat(remaining / zoneInterval), 3, status);
        }
    } else if (!scoped) {
        c.gradient(41, 248, 294, 62, night.fade(.674f), night.fade(0));
        c.diamond({56, 269}, 11, 2.21f, amber);
        c.disc({56, 269}, 3, amber);
        c.shadowText(Bold, task(), 76, 260, 16, whiteHud, .08f);
        c.shadowText(Mono, progress(), 76, 288, 12.6f, amber, 1.18f);
    }
    if (mode == Mode::Campaign && phase == Phase::Defend) {
        c.rect(x - 155, 91, 310, 7, night.fade(.83f));
        c.rect(x - 155, 91, 310 * sat(defended / defendTime), 7, inZone ? cyan : danger);
        c.shadowText(Bold, inZone ? progress() : "RETURN TO THE CIRCLE", x, 112, 12, inZone ? whiteHud : danger,
                     1.11f, .5f);
    }
    if (!scoped) {
        c.gradient(w - 376, 34, 331, 59, night.fade(0), night.fade(.69f));
        c.shadowText(Mono, "SCORE", w - 184, 55, 12, soft, 1.96f, 1);
        c.shadowText(Display, str("%06d", score), w - 58, 48, 26, whiteHud, .46f, 1);
        star(c, {w - 266, 61}, 11, amber);
        c.rect(w - 46, 35, 3, 58, amber);
        if (checkpointTime > 0)
            c.shadowText(Mono, "CHECKPOINT SAVED", w - 46, 111, 13, amber.fade(sat(checkpointTime * 2)), 1, 1);
        for (int i = 0; i < 4 && i < int(feed.size()); i++) {
            auto& item = feed[feed.size() - i - 1];
            float a = sat((4.63f - item.age) * 1.6f);
            float yy = 146 + i * 27, last = w - 46;
            c.shadowText(Bold, item.b, last, yy, 12.5f, (item.team == 0 ? danger : cyan).fade(a), .7f, 1);
            last -= textWidth(Bold, item.b, 12.5f, .7f) + 19;
            if (item.head)
                c.diamond({last, yy + 6}, 8, 2, amber.fade(a));
            else {
                c.line({last - 5, yy + 1}, {last + 5, yy + 11}, 2.25f, whiteHud.fade(a));
                c.line({last - 5, yy + 11}, {last + 5, yy + 1}, 2.25f, whiteHud.fade(a));
            }
            c.shadowText(Bold, item.a, last - 20, yy, 12.5f, (item.team == 0 ? cyan : danger).fade(a), .7f, 1);
        }
    }
    if (p.alive() && !ending) {
        health(c, *this);
        ammo(c, p, in.gamepad);
        if (messageTime > 0 && !scoped && p.ads < .45f && p.pain < .36f) {
            float yy = mode == Mode::Control    ? 197.f
                       : mode == Mode::Team     ? 161.f
                       : phase == Phase::Defend ? 163.f
                                                : 113.f;
            float alpha = sat(messageTime * 2.3f);
            c.shadowText(Display, message, x, yy, 30, whiteHud.fade(alpha), 2.47f, .5f);
            c.shadowText(Bold, subtitle, x, yy + 45, 13, whiteHud.fade(alpha), 1.11f, .5f);
            c.rect(x - 27, yy - 17, 54, 3, amber.fade(alpha));
        }
        if (radioTime > 0 && !scoped) {
            float opacity = sat(radioTime * 2.25f);
            float width = textWidth(Body, radio, 14, .05f) + 117;
            float yy = h - (w < 1240 ? 188 : 121);
            c.cut({x - width * .5f, yy, width, 41}, 6, night.fade(.78f * opacity));
            c.rect(x - width * .5f, yy, 3, 41, amber.fade(opacity));
            c.text(Bold, "BASE", x - width * .5f + 19, yy + 14, 12.7f, amber.fade(opacity), 1.127f);
            c.text(Body, radio, x - width * .5f + 84, yy + 13, 14, whiteHud.fade(opacity), .05f);
        }
        if (elapsed < 9.6f && !scoped) {
            float yy = h - (w < 1240 ? 130 : 59);
            Color col = whiteHud.fade(sat(9.6f - elapsed));
            keycap(c, x - 277, yy, in.gamepad ? "LS" : "WASD", "MOVE", col, 11.5f);
            keycap(c, x - 107, yy, in.gamepad ? "RT" : "LMB", "FIRE", col, 11.5f);
            keycap(c, x + 29, yy, in.gamepad ? "LT" : "RMB", "AIM", col, 11.5f);
            keycap(c, x + 159, yy, in.gamepad ? "START" : "ESC", "MENU", col, 11.5f);
        }
        std::string action;
        float fraction = -1;
        if (focused >= 0) {
            action = focused == 0   ? "OPEN GATE"
                     : focused == 3 ? "START UPLOAD"
                     : focused == 1 ? "DISABLE RELAY A"
                                    : "DISABLE RELAY B";
            fraction = interaction / .64f;
        } else if (boarding > 0) {
            action = "EXTRACTING";
            fraction = boarding / 1.24f;
        } else if (p.loading > 0) {
            action = "RELOADING";
            fraction = 1 - p.loading / guns[p.weapon].reload;
        } else if (promptTime > 0)
            action = prompt;
        else if (p.mag[p.weapon] <= guns[p.weapon].size / 5 && p.ads < .5f)
            action = p.reserve[p.weapon] > 0 ? (in.gamepad ? "[ X ]   RELOAD" : "[ R ]   RELOAD") : "LOW AMMO";
        if (!action.empty()) {
            float width = textWidth(Bold, action, 13.45f, 1.16f) + 54 + (focused >= 0 ? 41 : 0), yy = y + 134;
            c.cut({x - width * .5f, yy, width, 41}, 7, night.fade(.839f));
            c.text(Bold, action, x + (focused >= 0 ? 21 : 0), yy + 14, 13.45f, amber, 1.16f, .5f);
            if (focused >= 0)
                keycap(c, x - width * .5f + 20, yy + 8, in.gamepad ? "RB" : "E", "");
            if (fraction >= 0)
                c.rect(x - width * .5f, yy + 40, width * sat(fraction), 3, amber);
        }
    }
    if (!p.alive() && squadMode(mode) && !ending) {
        c.shadowText(Display, "REDEPLOYING", x, y - 37, 37, whiteHud, 1.32f, .5f);
        c.shadowText(Mono, str("%.1f S", std::max(0.f, 2.68f - p.down)), x, y + 26, 18, amber, 1.05f, .5f);
    }
    if (in.tab && !ending)
        panel(c, *this);
    if (profile->opt.muted && !scoped)
        c.shadowText(Mono, "MUTED", w - 46, h - 163, 11, soft, 1, 1);
}
} // namespace dl
