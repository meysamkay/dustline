#include "level.hpp"

namespace dl {
void Level::light(V3 p, float size) {
    m.oval(p, {size, size, size * 1.08f}, {0xfe4a1f, Light}, 7, 4);
    world.lights.push_back(m.t(p));
}
void Level::dish(V3 p, float r, float yaw) {
    TR hold = m.t;
    m.t = m.t * at(p) * rz(yaw);
    Ink dishColor{0xe2ddd1, Paint}, frame{0x737777, Iron};
    m.rod({}, Z * (r * .13f), r * .58f, graphite, 14);
    m.rod(Z * (r * .096f), Z * (r * .836f), .34f * r, cement, 12, r * .19f);
    m.rod(Z * (r * .684f), Z * (r * .784f), .32f * r, goldPaint, 12);
    m.rod(Z * (r * .79f), Z * (r * .88f), .305f * r, iron, 14);
    for (float i : {-1.f, 1.f}) {
        m.beam({i * r * .2f, 0, r * .848f}, {i * r * .18f, 0, r * 1.124f}, r * .145f, r * .125f, frame, .025f);
        m.beam({i * r * .16f, r * .21f, r * .83f}, {i * r * .16f, 0, r * 1.109f}, r * .08f, r * .062f,
               graphite);
    }
    m.t = m.t * at(Z * (r * 1.149f)) * rx(56 * deg);
    m.rod(-Z * (r * .22f), Z * .027f, r * .21f, graphite, 12, r * .37f);
    const int n = r >= 4 ? 32 : 20;
    auto pt = [&](int i, float t) {
        float a = i * tau / n;
        return V3{cosf(a) * t, sinf(a) * t, t * t * .325f} * r;
    };
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < 5; j++) {
            V3 a = pt(i, j * .2f), b = pt(i, (j + 1) * .2f), c = pt(i + 1, (j + 1) * .2f),
               d = pt(i + 1, j * .2f);
            Ink col = dishColor.shade(i % 2 == 0 ? .967f : 1.f);
            if (j == 0) {
                m.tri(a, b, c, col);
                m.tri(c, b, a, col);
            } else {
                m.quad(a, b, c, d, col);
                m.quad(d, c, b, a, col);
            }
        }
        m.beam(pt(i, 1), pt(i + 1, 1), r * .015f, r * .034f, frame);
        for (float k : {.51f, .82f})
            m.beam(pt(i, k) - Z * .039f, pt(i + 1, k) - Z * .039f, .043f, .056f, frame);
        if (i % 2 == 0) {
            V3 a = pt(i, .25f) - Z * (r * .14f), b = pt(i, 1);
            m.beam(a, b, .096f, .079f, frame);
            m.beam(mix(a, b, .57f), pt(i, .46f), .053f, .055f, frame);
            m.rod(pt(i, .16f), pt(i, 1), r * .0055f, alloy, 5);
        }
        if (i % (n / 4) == 0)
            m.rod(pt(i, .876f), Z * (r * .94f), r * .0122f, iron, 7);
    }
    m.rod(Z * (r * .84f), Z * r, r * .059f, iron, 10, r * .073f);
    m.rod(Z * (r * .97f), Z * (r * 1.013f), r * .075f, signalRed, 10);
    m.t = hold;
}
void Level::aerial(V3 p, float h) {
    int n = std::max(4, int(h / 1.7f));
    for (int i = 0; i < n; i++) {
        V3 a = p + Z * (i * h / n), b = p + Z * ((i + 1) * h / n);
        m.rod(a, b, .068f, i % 2 == 0 ? whitePaint : signalRed, 6);
        if (i % 3 == 0) {
            m.rod(a - X * .47f, a + X * .47f, .038f, iron, 6);
            for (float j : {-1.f, 1.f})
                m.rod(a + X * j * .435f - Z * .16f, a + X * j * .435f + Z * .37f, .022f, alloy, 5);
        }
    }
    light(p + Z * h, .105f);
}
void Level::cable(V3 a, V3 b, float sag, float radius) {
    V3 last = a;
    for (int i = 1; i <= 14; i++) {
        float t = i / 14.f;
        V3 next = mix(a, b, t) - Z * (4 * sag * t * (1 - t));
        m.rod(last, next, radius, shadow, 5, -1, false);
        last = next;
    }
}
void Level::mast(V3 p, float h, bool solid) {
    TR hold = m.t;
    m.t = m.t * at(p);
    if (solid)
        collider({}, {3.15f, 3.15f, 3.f});
    int levels = std::max(6, int(h / 2.75f));
    for (int i = 0; i < levels; i++) {
        float z0 = h * i / levels, z1 = h * (i + 1) / levels, r0 = 1.38f - z0 / h * 1.09f,
              r1 = 1.38f - z1 / h * 1.09f;
        Ink col = ((levels - i) / 2) % 2 ? whitePaint : signalRed;
        for (int j = 0; j < 4; j++) {
            V3 a{r0, r0, z0}, b{r1, r1, z1};
            if (i == 0)
                m.box({r0, r0, .46f}, {.7f, .7f, .92f}, cement);
            m.beam(a, b, .166f, .166f, col);
            m.beam({-r0, r0, z0}, b, .09f, .09f, col);
            m.beam(a, {-r1, r1, z1}, .081f, .081f, col);
            m.beam({-r1, r1, z1}, b, .126f, .126f, col);
            if (i == levels - 2 || i == levels / 2) {
                m.box({0, r1 + .07f, z1}, {r1 * 2 + .76f, .83f, .131f}, iron);
                m.beam({r1 + .32f, r1 + .39f, z1}, {r1 + .32f, r1 + .39f, z1 + .96f}, .042f, .042f, goldPaint);
                m.box({0, r1 + .39f, z1 + .91f}, {r1 * 2 + .78f, .056f, .056f}, goldPaint);
            }
            if (i == levels - 1)
                m.box({0, r0 + .17f, z0 + 1.37f}, {.36f, .22f, 2.3f}, whitePaint, .047f);
            if (i == levels - 4 && j % 2 == 1) {
                m.rod({0, r0, z0 + .9f}, {0, r0 + .43f, z0 + .9f}, .79f, whitePaint, 12);
                m.rod({0, r0 + .43f, z0 + .9f}, {0, r0 + .47f, z0 + .9f}, .64f, cement, 12);
            }
            m.t = m.t * rz(pi / 2);
        }
    }
    aerial({0, 0, h}, 3.8f);
    light({0, 0, h + .01f}, .22f);
    m.t = hold;
}
void Level::lamp(V3 p, int rotation) {
    TR t = m.t;
    m.t = m.t * at(p) * rz(rotation * pi * .5f);
    collider({}, {.38f, .38f, 5.85f});
    m.rod({}, Z * .92f, .218f, cement, 8, .15f);
    m.rod(Z * .8f, Z * 6.4f, .1f, iron, 9, .069f);
    m.rod(Z * 6.3f, Z * 6.68f - Y * .48f, .07f, graphite, 7);
    m.rod(Z * 6.68f - Y * .47f, Z * 6.68f - Y * 1.43f, .058f, graphite, 7);
    m.box({0, -1.69f, 6.68f}, {.52f, .94f, .172f}, iron, .044f);
    m.box({0, -1.69f, 6.59f}, {.452f, .84f, .048f}, radiant);
    m.t = t;
}
void Level::tree(V3 p, float h) {
    TR hold = m.t;
    m.t = m.t * at(p) * rz(rng.span(0, 6));
    Ink bark{0x785238, Plank};
    V3 prev{};
    for (int i = 0; i < 18; i++) {
        float a = (i + 1) / 18.f;
        V3 next{h * (a * a) * .117f, .113f * sinf(a * pi), h * a};
        m.rod(prev, next, .312f - .142f * a, bark.shade(rng.span(.81f, 1.14f)), 7, .344f - .136f * a);
        prev = next;
    }
    for (int i = 0; i < 22; i++) {
        TR t = m.t;
        float az = i * 2.398f, ln = rng.span(.31f, .46f) * h;
        float rise = -.17f + (i / 21.f) * 1.3f;
        Ink leaf = Ink(i < 6 ? 0x8d7b48 : 0x818447, Cloth).shade(rng.span(.6f, 1.03f));
        m.t = m.t * at(prev) * rz(az) * rx(rise);
        auto pt = [&](float f) { return V3{ln * .045f * sinf(f * 5), ln * f, -.4f * ln * f * f}; };
        for (int j = 0; j < 11; j++) {
            float f = j / 11.f, b = (j + 1) / 11.f;
            V3 a = pt(f), q = pt(b);
            m.rod(a, q, .051f * (1 - f) + .012f, leaf.shade(.81f), 4, -1, false);
            for (float k : {-1.f, 1.f}) {
                float l = ln * (.145f + .034f * rng.next()) * sinf((f + .04f) * pi);
                V3 v = V3{k * l, l * .83f, -l * .665f};
                V3 n = a + v + Y * .04f, o = q + v * .93f;
                m.quad(a, n, o, q, leaf, Z);
                m.quad(a, n, o, q, leaf, -Z);
            }
        }
        m.t = t;
    }
    m.t = hold;
}
void Level::bush(V3 p, float s) {
    for (int i = 0; i < 14; i++) {
        Ink leaf = Ink(i % 4 ? 0xc29d58 : 0x988150, Cloth).shade(rng.span(.69f, 1.1f));
        V3 d = forward(i * 2.3999f), q = p + d * rng.span(0, .16f) * s;
        V3 e = q + (d * rng.span(.19f, .56f) + Z * rng.span(.21f, .71f)) * s;
        V3 r = cross(Z, d) * (.051f * s);
        m.tri(q - r, q + r, e, leaf);
        m.tri(q + r, q - r, e, leaf);
    }
}
void Level::stone(V3 p, float r, bool solid) {
    if (solid)
        collider(p, {r * 1.5f, r * 1.44f, r * .95f});
    TR t = m.t;
    m.t = t * at(p) * rz(rng.next() * tau) * rx(rng.span(-.2f, .2f));
    Ink col = Ink(0xaf825d, Rock).shade(rng.span(.73f, 1.15f));
    V3 a[8], b[8], c[8];
    for (int i = 0; i < 8; i++) {
        float rad = rng.span(.84f, 1.15f);
        V3 d = forward(-tau * i / 8) * rad;
        a[i] = (d - Z * .41f) * r;
        b[i] = (d * .91f + Z * rng.span(.31f, .61f)) * r;
        c[i] = (d * .54f + Z * rng.span(.68f, .9f)) * r;
    }
    for (int i = 0; i < 8; i++) {
        int j = (i + 1) % 8;
        m.quad(a[i], a[j], b[j], b[i], col, b[i]);
        m.tri(b[i], b[j], c[j], col, b[i]);
        m.tri(b[i], c[j], c[i], col, c[i]);
        m.tri(c[i], c[j], Z * .95f * r, col, Z);
    }
    m.t = t;
}
void Level::mountains() {
    for (int ring = 0; ring < 3; ring++) {
        int count = 30 + ring * 5;
        for (int j = 0; j < count; j++) {
            float az = (j + rng.next() * .67f) * tau / count;
            float r = rng.span(12, 24) + ring * 6;
            float h = rng.span(11, 34) + 10 * ring;
            V3 center = V3{(61 + ring * 58.f) * cosf(az), 73 + (105 + ring * 50.f) * sinf(az), -6};
            float dx = std::max(fabsf(center.x) - wallX, 0.f);
            float dy = std::max(fabsf(center.y - 73) - 73, 0.f);
            r = std::min(r, hypot2(dx, dy) * .63f);
            if (r < 4)
                continue;
            Ink rock = Ink(ring > 1 ? 0x74655f : 0xb67350, Rock).shade(rng.span(.67f, 1.22f));
            constexpr int steps = 19;
            float radii[] = {1.53f, .98f, .92f, .95f, .71f, .65f, .619f, .52f};
            float heights[] = {0, .36f, .59f, .61f, .655f, .93f, .96f, 1};
            V3 slice[8][steps];
            for (int i = 0; i < steps; i++) {
                V3 e = forward(-tau * i / steps) * rng.span(.82f, 1.16f);
                float cut = i % 7 == 0 ? .75f : 1;
                for (int k = 0; k < 8; k++) {
                    float size = r * radii[k] * cut;
                    slice[k][i] = center + e * size + Z * (h * heights[k] + rng.span(-.34f, .34f));
                }
            }
            for (int i = 0; i < steps; i++) {
                int next = (i + 1) % steps;
                for (int k = 0; k < 7; k++) {
                    Ink ink = rock.shade(k == 2 || k == 5 ? .8f : 1.f);
                    m.quad(slice[k][i], slice[k][next], slice[k + 1][next], slice[k + 1][i], ink);
                }
                m.tri(slice[7][i], slice[7][next], center + Z * h, rock, Z);
            }
        }
    }
    for (int side : {-1, 1})
        for (int i = 0; i < 15; i++) {
            float y = i * 10.f;
            V3 a{rng.span(34, 47) * side, y, 0};
            stone(a, rng.span(5, 9));
            if (i % 2 == 0)
                tree({side * rng.span(28, 34), y + rng.span(-4, 5), 0}, rng.span(7, 12));
        }
}
} // namespace dl
