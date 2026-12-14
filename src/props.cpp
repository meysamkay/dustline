#include "level.hpp"

namespace dl {
void Level::collider(V3 base, V3 dimensions, bool walk) {
    V3 size = m.t.vec(dimensions);
    world.addBox(m.t(base + Z * (dimensions.z * .5f)), {fabsf(size.x), fabsf(size.y), fabsf(size.z)}, walk);
}
void Level::block(V3 base, V3 dimensions, Ink ink, float bevel, bool walk) {
    collider(base, dimensions, walk);
    m.box(base + Z * (dimensions.z * .5f), dimensions, ink, bevel);
}
void Level::crate(V3 p, int style, float s) {
    TR tr = m.t;
    m.t = tr * at(p);
    Ink body = style == 0 ? Ink(0xb38a5b, Plank) : style == 1 ? Ink(0x62664f, Paint) : Ink(0x56626a, Paint);
    Ink rim = style == 0 ? Ink(0xcda576, Plank) : body.shade(.82f);
    collider({}, {s, s, s});
    m.box({0, 0, s * .5f}, {s * .949f, s * .949f, s * .98f}, body, .038f);
    for (int j = 0; j < 4; j++) {
        m.t = tr * at(p) * rz(j * pi / 2);
        for (float i : {-1.f, 1.f}) {
            m.box({i * s * .437f, -s * .478f, s * .5f}, {s * .103f, s * .044f, s * .97f}, rim, .011f);
            m.box({0, -s * .477f, s * (.5f + i * .44f)}, {s * .784f, s * .044f, s * .10f}, rim, .008f);
            m.box({i * s * .34f, -s * .49f, s * .5f}, {.041f, s * .026f, s * .99f}, iron);
            m.box({i * s * .34f, 0, s * .982f}, {.041f, s * .979f, s * .036f}, iron);
        }
        if (!style) {
            m.beam({-.303f * s, -.479f * s, .135f * s}, {.303f * s, -.479f * s, .865f * s}, s * .087f, s * .04f,
                   rim);
        } else {
            m.box({0, -s * .485f, s * .8f}, {s * .57f, .038f, .065f}, iron);
            m.box({0, -s * .489f, s * .694f}, {s * .229f, .047f, .065f}, shadow);
            m.stripe({0, -s * .48f, s * .4f}, X * s * .28f, Z * s * .143f, style == 1 ? whitePaint : goldPaint);
        }
        m.box({.205f * s, -.486f * s, .227f * s}, {.15f * s, .015f, .098f * s}, whitePaint);
        m.text({.205f * s, -.498f * s, .23f * s}, X, Z, "07", s * .061f, shadow, Mono);
    }
    m.t = tr;
}
void Level::cases(V3 p, float yaw) {
    TR tr = m.t;
    m.t = tr * at(p) * rz(yaw);
    collider({}, {1.55f, .83f, .82f});
    Ink base{0x445d4f, Paint};
    m.box({0, 0, .37f}, {1.54f, .82f, .72f}, base, .072f);
    m.box({0, 0, .69f}, {1.58f, .87f, .19f}, graphite, .05f);
    m.box({0, 0, .77f}, {1.39f, .79f, .08f}, base, .027f);
    for (float i : {-1.f, 1.f}) {
        m.box({i * .57f, 0, .39f}, {.104f, .873f, .795f}, charcoal, .019f);
        for (float j : {-1.f, 1.f}) {
            m.box({i * .57f, j * .44f, .61f}, {.113f, .048f, .168f}, alloy, .017f);
            m.box({i * .57f, j * .471f, .625f}, {.087f, .019f, .047f}, iron);
            m.box({0, j * .412f, .34f}, {.91f, .024f, .25f}, charcoal);
        }
        m.box({0, i * .43f, .51f}, {.89f, .016f, .034f}, aqua);
        m.text({0, i * .432f, .337f}, X * (-i), Z, "SUPPLY", .122f, whitePaint, Display, .09f);
    }
    m.box({0, 0, .818f}, {.44f, .12f, .01f}, aqua);
    m.box({0, 0, .819f}, {.12f, .44f, .01f}, aqua);
    m.t = tr;
}
void Level::barrel(V3 p, int color) {
    collider(p, {.67f, .67f, 1.05f});
    Ink base = color == 0 ? signalRed : color == 1 ? ocean : graphite;
    m.rod(p, p + Z * 1.06f, .343f, base, 16);
    for (float z : {.035f, .34f, .72f, 1.035f})
        m.rod(p + Z * (z - .028f), p + Z * (z + .028f), .36f, base.shade(.6f), 16);
    m.rod(p + Z * .48f, p + Z * .615f, .345f, whitePaint, 16, -1, false);
    m.rod(p + X * .21f + Z * 1.058f, p + X * .21f + Z * 1.082f, .063f, iron, 8);
}
void Level::container(V3 p, int rotation, Ink ink, const std::string& code) {
    TR tr = m.t;
    auto t = tr * at(p) * rz(rotation * pi * .5f);
    m.t = t;
    const float l = 3.12f, h = 2.73f, d = 1.24f;
    collider({}, {l * 2, d * 2, h});
    m.box({0, 0, h * .5f}, {l * 2 - .09f, d * 2 - .085f, h - .08f}, {ink.col, Rib}, .027f);
    for (float i : {-1.f, 1.f}) {
        m.t = t * rz(i < 0 ? 0 : pi);
        for (float a : {-1.f, 1.f}) {
            m.box({0, -d + .04f, h * (.5f + .476f * a)}, {l * 2, .14f, .13f}, ink.shade(.88f), .016f);
            m.box({l * a * .98f, -d + .05f, h * .5f}, {.14f, .14f, h}, ink.shade(.86f), .011f);
            for (float z : {.12f, h - .12f}) {
                m.box({(l - .09f) * a, -d + .046f, z}, {.18f, .18f, .21f}, ink.shade(.61f), .018f);
                m.box({(l - .09f) * a, -d - .053f, z}, {.092f, .006f, .049f}, shadow);
            }
        }
        for (int j = -8; j <= 8; j++)
            m.box({j * .335f, -d + .031f, h * .5f}, {.119f, .083f, h - .36f}, ink, .013f);
        m.stripe({-1.9f, -d - .016f, 1.52f}, X * 1.09f, Z * .62f, whitePaint);
        m.text({.25f, -d - .017f, 1.54f}, X, Z, "KARST", .57f, whitePaint, Display, .055f);
        m.text({.24f, -d - .018f, 1.02f}, X, Z, "LOGISTICS", .13f, whitePaint, Bold, .62f);
        m.text({2.34f, -d - .019f, 2.28f}, X, Z, code, .118f, whitePaint, Mono);
        m.box({2.38f, -d - .015f, .42f}, {.51f, .018f, .29f}, goldPaint);
        m.text({2.38f, -d - .028f, .42f}, X, Z, "2.7 M", .098f, charcoal, Bold);
        m.t = m.t * rz(pi / 2);
        for (float a : {-1.f, 1.f}) {
            m.box({a * .586f, -l + .026f, 1.365f}, {1.15f, .101f, 2.45f}, ink, .029f);
            for (int z = 0; z < 4; z++)
                m.box({a * .59f, -l - .027f, .52f + .56f * z}, {.906f, .036f, .335f}, ink.shade(.83f), .017f);
            for (float k : {.29f, .85f}) {
                m.rod({a * k, -l - .071f, .15f}, {a * k, -l - .071f, 2.59f}, .032f, alloy, 7);
                for (float z : {.23f, 1.3f, 2.47f})
                    m.box({a * k, -l - .076f, z}, {.12f, .081f, .069f}, iron);
            }
            m.box({a * .459f, -l - .116f, .942f}, {.38f, .061f, .061f}, alloy);
        }
        m.text({0, -l - .116f, 2.075f}, X, Z, code, .139f, whitePaint, Mono);
    }
    m.t = tr;
}
void Level::hazard(V3 p, V3 r, V3 up, float width, float height) {
    m.faceQuad(p, r * width * .5f, up * height * .5f, goldPaint);
    V3 n = cross(r, up).unit();
    int count = std::max(1, int(width / (height * 1.6f)));
    float step = width / (count + .56f);
    for (int i = 0; i < count; i++) {
        auto a = p + r * (step * i - width * .5f) - up * (height * .5f) + n * .006f;
        m.quad(a, a + r * step * .5f, a + up * height + r * step, a + up * height + r * step * .5f, charcoal);
    }
}
void Level::barrier(V3 p, int rotation, float l) {
    TR tr = m.t;
    m.t = tr * at(p) * rz(rotation * pi * .5f);
    collider({}, {l, .71f, 1.06f});
    m.profile({},
              {{-.365f, 0},
               {-.365f, .19f},
               {-.17f, .6f},
               {-.107f, 1.06f},
               {.107f, 1.06f},
               {.17f, .6f},
               {.365f, .19f},
               {.365f, 0}},
              l, cement);
    for (float i : {-1.f, 1.f}) {
        hazard({0, .128f * i, .952f}, X * (-i), V3(0, -i * .137f, 1).unit(), l - .11f, .18f);
        for (float j : {-1.f, 1.f}) {
            m.box({l * .26f * j, .362f * i, .063f}, {.29f, .016f, .126f}, shadow);
            m.box({(l * .5f - .25f) * j, .167f * i, .657f}, {.13f, .024f, .09f}, signalRed);
        }
    }
    m.t = tr;
}
void Level::sacks(V3 p, int rotation, float length) {
    TR tr = m.t;
    m.t = tr * at(p) * rz(rotation * pi * .5f);
    collider({}, {length, .69f, 1.05f});
    int count = std::max(2, int(length / .75f));
    for (int j = 0; j < 4; j++) {
        int n = count + (j & 1);
        float w = length / n;
        for (int i = 0; i < n; i++) {
            V3 center{(i + .5f) * w - length * .5f, rng.span(-.04f, .04f), .133f + .252f * j};
            Ink cloth = Ink(0xb29d71, Cloth).shade(rng.span(.89f, 1.06f));
            m.box(center, {w + .012f, .70f, .281f}, cloth, .087f);
        }
    }
    m.t = tr;
}
void Level::truck(V3 p, int rotation) {
    TR tr = m.t;
    m.t = tr * at(p) * rz(rotation * pi * .5f);
    Ink green{0x686b51, Paint}, canvas{0x77765c, Cloth};
    collider({0, -.5f, 0}, {2.72f, 5.93f, 2.94f});
    collider({0, 2.97f, 0}, {2.6f, 1.16f, 1.65f});
    m.box({0, 0, .73f}, {2.25f, 6.91f, .49f}, charcoal, .06f);
    m.box({0, -1.31f, 1.18f}, {2.75f, 4.4f, .56f}, green, .03f);
    m.profile({0, -1.32f, 0}, {{-2.10f, 1.38f}, {2.10f, 1.38f}, {2.10f, 2.95f}, {-2.10f, 2.95f}}, 2.6f, canvas);
    m.box({0, -1.3f, 2.96f}, {2.6f, 4.2f, .24f}, canvas, .11f);
    m.box({0, 1.74f, 1.56f}, {2.59f, 1.76f, 1.11f}, green, .08f);
    m.box({0, 2.91f, 1.36f}, {2.54f, 1.29f, .68f}, green, .09f);
    m.box({0, 1.68f, 2.26f}, {2.45f, 1.57f, .91f}, glass, .09f);
    m.box({0, 1.63f, 2.77f}, {2.62f, 1.74f, .17f}, green, .05f);
    m.box({0, 2.46f, 2.33f}, {.097f, .09f, .75f}, iron);
    m.box({0, 3.57f, 1.33f}, {1.47f, .04f, .49f}, {0x161f22, Grate});
    for (int i = -4; i <= 4; i++)
        m.box({i * .15f, 3.6f, 1.34f}, {.049f, .051f, .46f}, green);
    for (float s : {-1.f, 1.f}) {
        m.box({0, 3.55f * s, .77f}, {2.81f, .23f, .37f}, graphite, .055f);
        for (float y : {-2.61f, -1.23f, 2.41f}) {
            V3 a{0, y, .573f};
            m.rod(a + X * s, a + X * (1.432f * s), .594f, blackTyre, 18);
            m.rod(a + X * (1.39f * s), a + X * (1.45f * s), .332f, iron, 12);
            m.ring(a + X * (1.461f * s), X, .314f, .223f, .06f, green, 12);
            m.rod(a + X * (1.443f * s), a + X * (1.5f * s), .13f, graphite, 8);
            for (int i = 0; i < 18; i++) {
                float q = tau * i / 18;
                V3 d{0, sinf(q), cosf(q)};
                TR hold = m.t;
                m.t = m.t * at(a + d * .593f) * rx(-q);
                m.box({1.24f * s, 0, 0}, {.41f, .119f, .047f}, blackTyre);
                m.t = hold;
            }
        }
        m.box({1.25f * s, 2.48f, 1.23f}, {.41f, 1.74f, .12f}, green, .044f);
        m.box({s * 1.231f, 2.426f, 2.33f}, {.131f, .145f, .8f}, green);
        m.box({s * 1.226f, 1.088f, 2.331f}, {.14f, .173f, .8f}, green);
        m.box({s * 1.301f, 1.732f, 1.67f}, {.064f, 1.128f, .71f}, green.shade(.94f), .018f);
        m.box({s * 1.329f, 1.4f, 1.87f}, {.054f, .186f, .055f}, charcoal);
        m.beam({s * 1.2f, 2.4f, 2.06f}, {s * 1.55f, 2.4f, 2.46f}, .046f, .041f, iron);
        m.box({s * 1.54f, 2.4f, 2.39f}, {.151f, .11f, .28f}, iron, .024f);
        m.box({s * 1.039f, 3.58f, 1.36f}, {.282f, .063f, .167f}, whitePaint, .02f);
        m.box({s * 1.075f, -3.523f, 1.18f}, {.284f, .061f, .148f}, signalRed);
        for (int i = 0; i < 6; i++)
            m.box({s * 1.31f, -3.327f + i * .804f, 2.21f}, {.061f, .086f, 1.602f}, green.shade(.63f));
        for (int i = 0; i < 3; i++)
            m.box({s * 1.368f, -1.32f, 1.107f + i * .14f}, {.05f, 4.26f, .068f}, green.shade(.63f));
        m.text({1.36f * s, -1.28f, 2.14f}, Y * s, Z, "K-07", .47f, whitePaint);
    }
    m.text({0, -3.439f, 2.05f}, X, Z, "SUPPORT", .29f, whitePaint);
    m.t = tr;
}
} // namespace dl
