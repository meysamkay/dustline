#include "level.hpp"

namespace dl {
void Level::stairs(V3 p, int rotation, int count, float width) {
    TR t = m.t;
    m.t = t * at(p) * rz(rotation * pi * .5f);
    for (int i = 0; i < count; i++) {
        float y = .5f * i + .25f, z = .2f * (i + 1);
        block({0, y, 0}, {width, .50f, z}, cement, 0, true);
        m.box({0, y - .207f, z + .004f}, {width, .066f, .008f},
              i == count - 1 || i == 0 ? goldPaint : graphite);
    }
    for (float i : {-1.f, 1.f}) {
        V3 a{(width * .5f - .045f) * i, .10f, .18f}, b{a.x, count * .5f, count * .2f};
        rail(a, b, .96f);
        m.beam(a - Z * .064f, b - Z * .056f, .118f, .16f, iron);
    }
    m.t = t;
}
void Level::rail(V3 a, V3 b, float h, bool collide) {
    for (float z : {.49f, 1.f})
        m.rod(a + Z * h * z, b + Z * h * z, .036f, z < 1 ? iron : goldPaint, 6);
    int n = std::max(1, int(ceilf(dist(a, b) / 1.92f)));
    for (int i = 0; i <= n; i++) {
        V3 p = mix(a, b, float(i) / n);
        m.rod(p, p + Z * h, .042f, graphite, 6);
        m.box(p + Z * .04f, {.116f, .116f, .085f}, iron);
    }
    if (collide)
        collider((a + b) * .5f, {fabsf(a.x - b.x) + .075f, fabsf(a.y - b.y) + .075f, h});
}
void Level::windows(V3 p, int rotation, int n, float width, float h) {
    TR t = m.t;
    m.t = t * at(p) * rz(rotation * pi * .5f);
    m.box({0, 0, 0}, {width + .128f, .116f, h + .175f}, graphite);
    m.box({0, -.051f, 0}, {width, .048f, h}, glass);
    m.box({0, -.086f, -h * .5f - .05f}, {width + .235f, .232f, .113f}, cement);
    for (int i = 0; i <= n; i++)
        m.box({(float(i) / n - .5f) * width, -.078f, 0}, {.079f, .075f, h + .026f}, iron);
    m.box({0, -.078f, h * .208f}, {width, .05f, .057f}, iron);
    m.box({0, -.19f, h * .5f + .133f}, {width + .2f, .49f, .068f}, alloy);
    for (float i : {-1.f, 1.f})
        m.beam({i * width * .443f, -.05f, h * .5f - .116f}, {i * width * .443f, -.397f, h * .5f + .118f}, .048f,
               .048f, iron);
    m.t = t;
}
void Level::door(V3 p, int rotation, float width, float h) {
    TR t = m.t;
    m.t = t * at(p) * rz(rotation * pi / 2);
    m.box({0, -.045f, h * .5f}, {width + .25f, .1f, h + .16f}, graphite);
    if (width > 2) {
        m.box({0, -.084f, h * .5f}, {width, .062f, h}, {0x817e71, Rib});
        for (int i = 0; i < 13; i++)
            m.box({0, -.118f, h * (i / 13.f)}, {width, .031f, .036f}, iron);
        hazard({0, -.156f, .155f}, X, Z, width, .157f);
    } else {
        m.box({0, -.119f, h * .5f}, {width, .072f, h}, ocean);
        m.box({0, -.163f, h * .735f}, {width * .62f, .04f, .41f}, glass);
        for (int i = 0; i < 4; i++)
            m.box({0, -.165f, .24f + .075f * i}, {width * .63f, .05f, .037f}, graphite);
        m.box({width * .34f, -.176f, 1.13f}, {.15f, .085f, .064f}, whitePaint);
    }
    m.box({0, -.183f, h + .24f}, {.79f, .32f, .14f}, iron);
    m.box({0, -.302f, h + .19f}, {.67f, .11f, .053f}, radiant);
    m.t = t;
}
void Level::vent(V3 p, int rotation, float w) {
    TR t = m.t;
    m.t = t * at(p) * rz(rotation * pi / 2);
    m.box({0, -.195f, 0}, {w, .413f, .74f}, alloy, .042f);
    m.box({.21f, -.40f, 0}, {w * .5f, .063f, .52f}, {0x30393a, Grate});
    for (int i = 0; i < 9; i++)
        m.box({.21f, -.452f, (i - 4) * .061f}, {w * .51f, .09f, .022f}, graphite);
    m.rod({-w * .269f, -.41f, 0}, {-w * .269f, -.449f, 0}, .28f, iron, 12);
    m.ring({-w * .269f, -.47f, 0}, Y, .229f, .176f, .021f, graphite, 16);
    for (int i = 0; i < 3; i++)
        m.box({-w * .269f, -.477f, (i - 1) * .109f}, {.456f, .024f, .021f}, alloy);
    m.t = t;
}
void Level::roof(V3 p, float w, float d) {
    TR t = m.t;
    m.t = t * at(p);
    m.box({0, 0, .073f}, {w + .28f, d + .28f, .159f}, cement);
    for (float j : {-1.f, 1.f}) {
        m.box({0, j * d * .5f, .26f}, {w + .23f, .239f, .35f}, sandWall);
        m.box({j * w * .5f, 0, .26f}, {.23f, d + .23f, .35f}, sandWall);
        m.box({0, j * d * .5f, .451f}, {w + .334f, .328f, .066f}, graphite);
        m.box({j * w * .5f, 0, .451f}, {.32f, d + .329f, .066f}, graphite);
    }
    m.t = t;
}
void Level::depot(V3 p, int rotation, float w, float d, float h, Ink accent, const std::string& id) {
    TR t = m.t;
    m.t = t * at(p) * rz(rotation * pi / 2);
    block({}, {w, d, h}, sandWall);
    roof({0, 0, h}, w, d);
    TR basis = m.t;
    for (int i = 0; i < 4; i++) {
        m.t = basis * rz(i * pi / 2);
        float length = i % 2 ? d : w, y = -(i % 2 ? w : d) * .5f;
        m.box({0, y, .52f}, {length + .048f, .052f, 1.04f}, cement);
        m.box({0, y, h - .427f}, {length + .068f, .078f, .52f}, accent);
        m.box({0, y, h - .875f}, {length + .052f, .052f, .078f}, accent);
        for (float j : {-1.f, 1.f})
            m.box({j * (length * .5f - .15f), y, h * .5f}, {.274f, .149f, h}, cement);
        if (i == 0) {
            float x = length > 8 ? -.2f * length : 0;
            door({x, y, 0}, 0, std::min(4.f, length * .5f), std::min(3.47f, h - 1.25f));
            if (length > 8) {
                m.text({length * .253f, y - .046f, h * .46f}, X, Z, id, std::min(1.74f, length * .146f),
                       accent);
                m.stripe({length * .253f, y - .052f, h * .46f - 1.15f}, X * .98f, Z * .28f, accent);
            }
        } else {
            if (length > 6)
                windows({-length * .06f, y, 2.18f}, 0, std::max(2, int(length * .355f)), length * .588f);
            if (length > 8 && h > 5.5f)
                vent({-.28f * length, y, 4.21f}, 0);
        }
        if (h > 6.3f && i != 0)
            windows({length * .136f, y, h - 1.88f}, 0, 4, length * .47f, .94f);
        for (int j = 0; j < 2; j++) {
            float x = length * .5f - .53f - j * .17f;
            m.rod({x, y - .099f, .14f}, {x, y - .099f, h + .21f}, .061f, j ? alloy : iron, 6);
            for (float z : {1.68f, 3.48f})
                m.box({x, y - .104f, z}, {.181f, .178f, .062f}, graphite);
        }
    }
    m.t = basis;
    if (w >= 8) {
        m.box({w * .275f, d * .20f, h + .674f}, {1.85f, 1.52f, 1.049f}, alloy, .08f);
        m.box({w * .275f, d * .20f - .77f, h + .71f}, {1.56f, .045f, .56f}, {0x252c2e, Grate});
    }
    m.t = t;
}
void Level::arch(float y, int index) {
    TR t = m.t;
    m.t = t * at({0, y, 0});
    for (float i : {-1.f, 1.f}) {
        block({i * 16, 0, 0}, {22, 2.42f, 6.6f}, cement);
        block({i * 5.26f, 0, 0}, {.72f, 3.02f, 5.6f}, graphite);
        for (float j : {-1.f, 1.f}) {
            m.box({i * 16, j * 1.21f, 2.62f}, {21.94f, .076f, 1.06f}, index ? signalRed : ocean);
            m.box({i * 16, j * 1.21f, 1.86f}, {21.94f, .077f, .142f}, index ? signalRed : ocean);
            hazard({i * 5.27f, j * 1.525f, 1.72f}, Z, X * j, 3.19f, .32f);
            m.box({i * 5.66f, j * 1.267f, 3.99f}, {.207f, .24f, 1.34f}, iron);
            m.box({i * 5.66f, j * 1.405f, 4.01f}, {.139f, .059f, 1.18f}, radiant);
        }
        for (int k = 0; k < 4; k++) {
            float x = i * (7.2f + k * 4.81f);
            m.box({x, 0, 3.25f}, {.34f, 2.74f, 6.55f}, sandWall);
        }
        rail({i * 5.4f, 0, 6.7f}, {i * 26.91f, 0, 6.7f});
    }
    block({0, 0, 4.88f}, {10.2f, 2.66f, 1.72f}, cement);
    m.box({0, 0, 6.63f}, {54.1f, 2.88f, .206f}, sandWall);
    for (float j : {-1.f, 1.f}) {
        m.box({0, j * 1.37f, 5.77f}, {9.48f, .176f, 1.41f}, charcoal);
        m.text({0, j * 1.47f, 5.79f}, X * (-j), Z, index ? "03   /   FLIGHT DECK" : "02   /   SIGNAL YARD",
               .655f, whitePaint, Display, .048f, .94f);
        m.box({0, j * 1.471f, 5.205f}, {9.44f, .02f, .084f}, goldPaint);
        for (float k : {-1.f, 1.f})
            m.box({k * 3.24f, j * 1.546f, 6.45f}, {1.18f, .244f, .071f}, radiant);
    }
    m.t = t;
}
void Level::perimeter() {
    m.box({0, 73, -.268f}, {520, 560, .531f}, {0xd6af7b, Sand});
    for (float i : {-1.f, 1.f}) {
        block({27.45f * i, 73, 0}, {.92f, 147, 3.3f}, cement);
        for (int j = 0; j < 29; j++) {
            float y = 2.5f + j * 5;
            m.box({27 * i, y, 3.12f}, {.18f, 5, .23f}, sandWall);
            m.box({27 * i, y, 1.28f}, {.134f, 5, .33f}, graphite);
            m.box({27 * i, y, 1.65f}, {.43f, .39f, 3.44f}, sandWall);
            m.rod({27 * i, y, 3.2f}, {27 * i, y, 4.46f}, .062f, iron, 6);
            m.rod({27 * i, y, 4.46f}, {26.68f * i, y, 4.85f}, .046f, iron, 5);
            for (float z : {3.73f, 4.06f, 4.42f, 4.81f})
                m.rod({i * (z > 4.46f ? 26.68f : 27), y - 2.51f, z},
                      {i * (z > 4.46f ? 26.68f : 27), y + 2.51f, z}, .017f, graphite, 4, -1, false);
        }
        float y = i < 0 ? -.48f : 146.48f;
        block({0, y, 0}, {55, .98f, 3.75f}, sandWall);
        m.box({0, y, 3.73f}, {55, 1.168f, .22f}, cement);
        for (int j = 0; j < 11; j++)
            m.box({j * 5.f - 25, y, 1.84f}, {.34f, 1.29f, 3.72f}, cement);
    }
    arch(southGate, 0);
    arch(northGate, 1);
    Mesh& g = world.shutter;
    g.box({0, 0, 2.45f}, {9.87f, .66f, 4.92f}, graphite);
    for (float side : {-1.f, 1.f}) {
        for (int i = 0; i < 14; i++)
            g.box({0, side * .35f, .178f + i * .352f}, {9.84f, .104f, .315f}, i % 4 == 0 ? iron : graphite);
        for (int i = -2; i <= 2; i++)
            g.box({i * 2.39f, side * .433f, 2.42f}, {.16f, .117f, 4.93f}, iron);
        for (float z : {.21f, 4.61f})
            g.box({0, 0, z}, {9.9f, 1.f, .19f}, goldPaint);
        for (float x : {-1.f, 1.f})
            g.stripe({x * 1.19f, side * .414f, 2.6f}, X * (-side * 1.49f), Z * .893f, whitePaint);
    }
}
} // namespace dl
