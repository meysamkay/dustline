#include "level.hpp"
#include <map>

namespace dl {
void Level::terminal(V3 p, const std::string& name) {
    TR t = m.t;
    m.t = t * at(p);
    collider({}, {1.27f, .704f, 1.89f});
    m.box({0, 0, .923f}, {1.237f, .691f, 1.819f}, graphite, .073f);
    m.box({0, 0, 1.295f}, {1.224f, .75f, .92f}, iron, .045f);
    m.box({0, -.418f, 1.382f}, {.947f, .152f, .612f}, shadow, .043f);
    m.box({0, -.489f, .919f}, {1.204f, .36f, .103f}, iron, .02f);
    m.box({-.156f, -.522f, .978f}, {.603f, .214f, .018f}, {0x414849, Grate});
    m.box({.392f, -.521f, .981f}, {.156f, .137f, .028f}, goldPaint);
    for (float i : {-1.f, 1.f}) {
        m.box({i * .569f, 0, .937f}, {.102f, .753f, 1.854f}, goldPaint, .019f);
        m.rod({i * .462f, .186f, 1.68f}, {i * .462f, .186f, 2.259f + i * .25f}, .026f, iron, 6);
        m.box({i * .617f, 0, 1.263f}, {.036f, .391f, .541f}, {0x182430, Grate});
    }
    m.text({0, -.352f, .471f}, X, Z, name, .212f, whitePaint);
    m.box({0, 0, 1.861f}, {1.221f, .811f, .086f}, charcoal);
    m.t = t;
}
void Level::motorPool() {
    // The approach starts with short cover, then fans out around the maintenance lane.
    m.box({0, 22, -.036f}, {9.34f, 44, .083f}, {0x77736b, Road});
    for (float i : {-1.f, 1.f}) {
        m.box({i * 4.387f, 21, .009f}, {.115f, 42, .008f}, Ink(0xd6c398, Paint));
        m.box({i * 4.579f, 21, .009f}, {.051f, 42, .009f}, Ink(0xd6c398, Paint));
        for (int j = 0; j < 31; j++) {
            float x = i * rng.span(4.68f, 4.95f), y = j * 1.38f;
            m.box({x, y, -.009f}, {rng.span(.122f, .66f), rng.span(.21f, 1.68f), .04f}, Ink(0xc59d6e, Sand));
        }
    }
    for (int i = 0; i < 12; i++)
        m.box({0, i * 3.62f, .01f}, {.143f, 1.94f, .008f}, Ink(0xd2b671, Paint));
    for (float x : {-2.16f, 2.16f}) {
        m.faceQuad({x, 15, .015f}, X * .188f, Y * .94f, whitePaint);
        m.tri({x - .64f, 15.89f, .016f}, {x + .64f, 15.89f, .016f}, {x, 16.85f, .016f}, whitePaint);
    }
    m.text({0, 36, .016f}, X, Y, "STOP", 1.26f, whitePaint);
    m.box({0, 37.1f, .012f}, {8.61f, .277f, .009f}, whitePaint);
    for (int i = 0; i < 6; i++)
        m.box({i * 1.45f - 3.625f, 38.02f, .012f}, {.65f, 1.22f, .009f}, Ink(0xcbb27d, Paint));

    container({-8.85f, 10.7f, 0}, 0, Ink(0x397071, Paint), "DL 3206");
    crate({-5.05f, 9.24f, 0}, 1, 1.45f);
    crate({-6.68f, 8.44f, 0}, 0, 1.61f);
    crate({-6.68f, 8.44f, 1.61f}, 1, 1.11f);
    barrier({-3.15f, 10.66f, 0}, 0, 3.01f);
    barrel({-4.39f, 11.48f, 0});
    barrel({-5.235f, 11.52f, 0}, 1);
    barrier({3.49f, 8.71f, 0}, 0, 3.86f);
    barrel({5.81f, 8.87f, 0}, 2);
    barrel({6.57f, 9.083f, 0}, 0);
    crate({3.94f, 12.12f, 0}, 0, 1.48f);
    crate({5.387f, 12.18f, 0}, 2, 1.36f);
    crate({4.079f, 12.152f, 1.48f}, 1, 1.17f);
    lamp({-5.37f, 14.22f, 0}, 1);
    lamp({5.31f, 33.61f, 0}, 3);
    cable({-5.37f, 14.22f, 6.25f}, {11.88f, 16.95f, 7.46f}, 1.06f);
    cable({-5.37f, 14.3f, 6.14f}, {11.88f, 17.06f, 7.38f}, 1.69f, .018f);
    cable({-5.37f, 14.24f, 6.28f}, {-16.3f, 21.75f, 6.5f}, 1.42f);
    depot({-20.7f, 7.36f, 0}, 1, 10.96f, 9.16f, 4.91f, ocean, "01");
    depot({-20.6f, 22, 0}, 1, 12.04f, 9.95f, 6.17f, signalRed, "05");
    aerial({-16.3f, 21.75f, 6.22f}, 8.1f);
    truck({-9.01f, 21.74f, 0}, 2);
    barrel({-10.98f, 25.37f, 0});
    barrel({-10.22f, 25.57f, 0}, 2);
    sacks({-12.51f, 16.44f, 0}, 0, 3.44f);
    barrier({-3.4f, 20.61f, 0}, 1, 4.62f);
    crate({-3.7f, 24.53f, 0}, 1, 1.6f);
    tree({-13.3f, 26.8f, 0}, 8.16f);
    collider({-13.3f, 26.8f, 0}, {.52f, .53f, 4.2f});
    container({-16.91f, 32.45f, 0}, 1, signalRed, "CU 9311");
    container({-16.91f, 32.45f, 2.73f}, 1, Ink(0x417076, Paint), "KK 0234");
    crate({-14.54f, 29.47f, 0}, 0, 1.68f);
    crate({-12.61f, 32.33f, 0}, 1, 1.54f);
    mast({-23.08f, 36.41f, 0}, 22.81f);
    sacks({-7.28f, 35.02f, 0});
    container({20.4f, 5.86f, 0}, 0, signalRed, "MX 2019");
    truck({11.56f, 8.34f, 0}, 1);
    depot({17.23f, 19.41f, 0}, 0, 13.12f, 6.59f, 7.118f, ocean, "01");
    windows({17.68f, 16.106f, 5.04f}, 0, 5, 9.38f);
    dish({17.32f, 20.26f, 7.28f}, 4.59f, -.63f);
    aerial({11.91f, 16.91f, 7.27f}, 6.79f);
    for (int i = 0; i < 3; i++) {
        V3 a{10.58f, 17.33f + .33f * i, .13f};
        m.rod(a, a + Z * 5.04f, .12f, iron, 10);
        m.rod(a + Z * 5.04f, a + Z * 5.04f + X * .48f, .12f, iron, 10);
    }
    container({7.13f, 21.72f, 0}, 1, Ink(0x985338, Paint), "KE 4335");
    barrel({6.77f, 17.86f, 0}, 1);
    barrel({7.62f, 17.92f, 0}, 2);
    crate({2.17f, 20.51f, 0}, 2, 1.32f);
    crate({3.57f, 20.49f, 0}, 0, 1.4f);
    crate({3.57f, 20.49f, 1.4f}, 0, 1.36f);
    barrier({.39f, 26.74f, 0}, 0, 4.67f);
    barrel({2.97f, 26.74f, 0});
    sacks({4.51f, 30.41f, 0}, 1, 3.86f);
    crate({10.04f, 29.41f, 0}, 2, 1.61f);
    // Raised eastern guard post.
    block({19.16f, 35.53f, 0}, {11.7f, 7.93f, 2.6f}, cement, 0, true);
    stairs({17.31f, 25.06f, 0}, 0, 13, 3.61f);
    rail({13.4f, 31.64f, 2.6f}, {15.49f, 31.64f, 2.6f});
    rail({19.27f, 31.64f, 2.6f}, {24.94f, 31.64f, 2.6f});
    crate({22.93f, 33.38f, 2.6f}, 1);
    sacks({13.84f, 35.56f, 2.6f}, 1, 4.39f);
    m.text({13.291f, 35.40f, 1.47f}, -Y, Z, "01", 1.37f, ocean);
    lamp({24.82f, 34.49f, 2.6f});
    barrier({10.17f, 36.19f, 0});
    terminal(gateSwitch, "GATE");
    cable({5.31f, 33.61f, 6.2f}, {-7.25f, 42, 7.31f}, 1.53f);
    cable({-5.37f, 14.24f, 6.29f}, {-7.36f, 42, 7.57f}, 2.11f);
}
void Level::compound() {
    // The signal hub has an accessible roof above a four-way room.
    const float y = 68;
    m.box({0, y, .008f}, {12, 10, .027f}, cement);
    block({0, y, 3.01f}, {12.2f, 10.12f, .39f}, cement, 0, true);
    for (float i : {-1.f, 1.f}) {
        for (float j : {-1.f, 1.f}) {
            block({3.86f * i, y + j * 4.81f, 0}, {4.31f, .38f, 3.02f}, sandWall);
            block({i * 5.83f, y + 3.2f * j, 0}, {.36f, 3.36f, 3.02f}, sandWall);
            m.box({i * 3.871f, y + 4.834f * j, .68f}, {4.36f, .408f, 1.36f}, ocean);
            m.box({i * 3.871f, y + 4.834f * j, 1.489f}, {4.36f, .408f, .086f}, ocean);
            m.box({i * 5.852f, y + 3.19f * j, .683f}, {.377f, 3.37f, 1.368f}, ocean);
            m.box({i * 1.716f, y + 4.81f * j, 1.48f}, {.161f, .541f, 3.04f}, iron);
            m.box({i * 5.831f, y + 1.55f * j, 1.48f}, {.533f, .169f, 3.04f}, iron);
            m.text({3.87f * i, y + 5.012f * j, 2.24f}, X * (-j), Z, i > 0 ? "02" : "C-7", .874f, graphite);
        }
        m.box({0, y + 5.051f * i, 3.155f}, {12.267f, .126f, .31f}, ocean);
        m.box({0, y + 4.9f * i, 2.947f}, {3.54f, .641f, .139f}, graphite);
        m.box({0, y + 4.903f * i, 2.871f}, {1.56f, .171f, .062f}, radiant);
        m.box({i * 3.312f, y, 2.971f}, {.41f, 4.16f, .081f}, iron);
        m.box({i * 3.312f, y, 2.923f}, {.306f, 3.92f, .024f}, radiant);
        rail({-5.97f, y + 4.89f * i, 3.4f}, {5.97f, y + 4.89f * i, 3.4f});
    }
    block({-1.81f, 68.72f, 0}, {.69f, 2.176f, 3.02f}, graphite);
    for (int i = 0; i < 2; i++) {
        m.box({-1.39f, 68.21f + i, 1.58f}, {.202f, .865f, 2.617f}, {0x18262b, Grate});
        for (int j = 0; j < 9; j++)
            m.box({-1.27f, 68.24f + i, .61f + j * .239f}, {.054f, .37f, .021f}, j % 3 == 0 ? goldPaint : aqua);
    }
    crate({2.9f, 66.26f, 0}, 2, 1.38f);
    crate({3.87f, 69.84f, 0}, 1, 1.19f);
    stairs({-7.41f, 61.55f, 0}, 0, 17, 2.76f);
    block({-7.437f, 71.52f, 0}, {2.886f, 2.96f, 3.401f}, cement, 0, true);
    rail({-8.81f, 70.06f, 3.4f}, {-8.81f, 72.87f, 3.4f});
    rail({-8.81f, 72.87f, 3.4f}, {-5.91f, 72.87f, 3.4f});
    rail({5.93f, 63.12f, 3.4f}, {5.93f, 72.89f, 3.4f});
    sacks({2.91f, 63.79f, 3.4f}, 0, 3.79f);
    barrier({-.342f, 72.42f, 3.4f}, 0, 4.52f);
    crate({-3.98f, 65.19f, 3.4f}, 1);
    block({1.41f, 68, 3.4f}, {3.1f, 2.73f, 1.268f}, iron, .037f);
    vent({1.41f, 66.63f, 4.08f}, 0, 2.36f);
    dish({1.41f, 68, 4.686f}, 4.364f, .98f);
    aerial({-5.49f, 63.77f, 3.4f}, 7.44f);
}
void Level::signalYard() {
    m.box({0, 68, -.047f}, {39.42f, 52.22f, .11f}, {0xae9e85, Concrete});
    for (float i : {-1.f, 1.f}) {
        m.box({i * 9.93f, 68, .012f}, {.09f, 49.68f, .014f}, whitePaint);
        for (int k = 0; k < 12; k++)
            m.box({i * 10.18f, 45.13f + 4.197f * k, .012f}, {.085f, 2.45f, .014f}, goldPaint);
    }
    depot({-19.76f, 48.84f, 0}, 1, 9.98f, 11.13f, 5.92f, signalRed, "08");
    mast({-23.76f, 50.91f, 6.13f}, 19.51f, false);
    depot({20.28f, 49.48f, 0}, 2, 10.87f, 10.16f, 4.78f, ocean, "07");
    dish({19.68f, 50.48f, 4.953f}, 3.4f, 2.17f);
    truck({-6.29f, 52.29f, 0}, 1);
    barrier({3.87f, 49.91f, 0}, 0, 4.1f);
    crate({6.63f, 49.41f, 0}, 0, 1.49f);
    sacks({1.14f, 56.42f, 0}, 0, 5.71f);
    crate({-1.72f, 57.41f, 0}, 2, 1.486f);
    crate({-1.72f, 57.41f, 1.486f}, 0, 1.28f);
    lamp({-10.77f, 56.78f, 0}, 1);
    lamp({10.667f, 79.83f, 0}, 3);
    container({11.64f, 57.17f, 0}, 1, Ink(0x306675, Paint), "KR 3040");
    container({11.64f, 57.17f, 2.73f}, 1, Ink(0xbe6730, Paint), "KR 1935");
    crate({9.637f, 58.23f, 0}, 1, 1.341f);
    barrel({9.69f, 59.73f, 0});
    barrel({9.68f, 60.5f, 0}, 2);
    compound();
    // Western relay and its two stair approaches.
    block({-20.5f, 65, 0}, {9, 10, 2.4f}, cement, 0, true);
    stairs({-19.57f, 54, 0}, 0, 12, 3.41f);
    stairs({-21.07f, 76, 0}, 2, 12, 3.41f);
    for (float i : {-1.f, 1.f}) {
        float x = i < 0 ? -23.64f : -17.119f;
        for (float j : {-1.f, 1.f})
            block({x, 65 + j * 4.72f, 2.4f}, {.184f, .184f, 4.29f}, iron);
    }
    // Open-sided awning above station A.
    m.box({-20.47f, 65, 6.78f}, {9.66f, 10.39f, .175f}, graphite);
    m.box({-20.47f, 65, 6.96f}, {9.57f, 10.28f, .194f}, {0xb77947, Rib});
    m.box({-15.68f, 65, 6.51f}, {.21f, 10.32f, .628f}, ocean);
    m.text({-15.55f, 65, 6.52f}, Y, Z, "A  /  WEST ARRAY", .39f, whitePaint);
    rail({-16.16f, 60.22f, 2.4f}, {-16.16f, 69.79f, 2.4f});
    terminal(relayA, "A");
    m.text({-15.981f, 65, 1.36f}, Y, Z, "A", 1.64f, ocean);
    barrier({-12.191f, 60.7f, 0}, 0, 4.17f);
    crate({-12.98f, 66.9f, 0}, 1, 1.62f);
    barrel({-13.04f, 65.428f, 0}, 0);
    container({-11.63f, 75.84f, 0}, 1, signalRed, "KM 9837");
    crate({-9.56f, 76.73f, 0}, 0, 1.53f);
    barrier({-16.41f, 79, 0}, 0, 4.52f);
    // Eastern array.
    mast({23.171f, 71.952f, 0}, 25.89f);
    block({19.2f, 73.52f, 0}, {4.14f, 1.31f, 3.37f}, cement);
    m.box({19.2f, 72.841f, 2.17f}, {4.08f, .066f, 1.85f}, signalRed);
    m.text({19.2f, 72.79f, 2.33f}, X, Z, "B", 1.32f, whitePaint);
    terminal(relayB, "B");
    crate({17.67f, 65.48f, 0}, 2, 1.401f);
    crate({18.99f, 65.48f, 0}, 1);
    crate({17.67f, 65.48f, 1.401f});
    truck({22.39f, 60.046f, 0});
    sacks({13.44f, 69.17f, 0}, 1, 5.91f);
    container({17.11f, 78.12f, 0}, 0, Ink(0xb07938, Paint), "AC 7132");
    barrel({13.02f, 77.73f, 0});
    barrel({13.78f, 76.25f, 0}, 1);
    barrier({6.27f, 76.95f, 0}, 0, 4.37f);
    crate({7.96f, 78.52f, 0}, 1, 1.45f);
    container({-1.07f, 81.12f, 0}, 0, Ink(0x336878, Paint), "MX 7291");
    barrier({-6.61f, 86.738f, 0});
    crate({5.43f, 85.71f, 0}, 0, 1.68f);
    crate({5.49f, 85.69f, 1.68f}, 1);
    sacks({7.946f, 85.928f, 0}, 0, 3.41f);
    depot({-20.34f, 87.115f, 0}, 0, 11.34f, 9.75f, 6.33f, ocean, "02");
    dish({-19.42f, 88.11f, 6.52f}, 4.97f, -.43f);
    depot({20.35f, 87.13f, 0}, 3, 10.1f, 11.68f, 6.25f, signalRed, "03");
    aerial({17.43f, 87.6f, 6.37f}, 9.11f);
    cable({-10.77f, 56.78f, 6.31f}, {12.21f, 56.821f, 5.42f}, 1.21f);
    cable({-10.77f, 56.78f, 6.18f}, {-16.73f, 61.09f, 6.62f}, .817f);
    cable({10.667f, 79.83f, 6.27f}, {-11.02f, 77.374f, 5.51f}, 1.18f);
    cable({10.667f, 79.83f, 6.31f}, {23.16f, 71.32f, 9.92f}, 2.24f, .041f);
}
} // namespace dl
namespace dl {
// Paired lamps above the four hangars. The last two lights mark the pad and uplink.
static constexpr std::array<V3, 10> deckLights{{{-10.2f, 98.5f, 6.23f},
                                                {10.74f, 98.5f, 6.51f},
                                                {-10.2f, 108.3f, 6.23f},
                                                {10.74f, 108.3f, 6.51f},
                                                {-12.8f, 134.2f, 7.21f},
                                                {11.79f, 134.2f, 6.45f},
                                                {-12.8f, 143.1f, 7.21f},
                                                {11.79f, 143.1f, 6.45f},
                                                {0, 134, 4.8f},
                                                {0, 112.4f, 3.3f}}};
void Level::flightDeck() {
    for (int i = 0; i < 8; i++) {
        auto p = deckLights[i];
        float side = p.x > 0 ? 1 : -1;
        m.rod(p + Z * .27f, p + X * side * 2.22f + Z * .27f, .087f, iron, 8);
        m.rod(p + Z * .27f, p + X * side * 2.22f - Z * .93f, .058f, iron, 8);
        TR original = m.t;
        m.t = at(p + X * side * .12f + Z * .16f) * rz(-side * pi * .5f) * rx(.64f);
        m.box({}, {1.72f, .245f, .744f}, charcoal, .061f);
        for (int j = -1; j <= 1; j++) {
            m.box({.53f * j, -.144f, .0f}, {.48f, .055f, .54f}, radiant, .021f);
            m.box({.53f * j, -.179f, .0f}, {.503f, .026f, .029f}, iron);
        }
        m.t = original;
    }
    m.box({0, 120, -.047f}, {49.93f, 51.98f, .119f}, {0xa19c8b, Concrete});
    for (float j : {-1.f, 1.f}) {
        m.box({14 * j, 120, .02f}, {.131f, 50.24f, .011f}, goldPaint);
        m.box({14.28f * j, 120, .02f}, {.061f, 50.24f, .011f}, whitePaint);
        for (int i = 0; i < 9; i++)
            m.box({18 * j, 98 + 5.23f * i, .019f}, {7.4f, .123f, .008f}, whitePaint);
        for (int i = 0; i < 7; i++)
            m.box({2.8f * j, 96 + i * 3.87f, .017f}, {.175f, 2.1f, .01f}, whitePaint);
    }
    depot({19.11f, 102.93f, 0}, 3, 13.76f, 14.16f, 6.63f, signalRed, "09");
    mast({20.243f, 105.42f, 6.79f}, 22.86f, false);
    depot({-18.747f, 102.71f, 0}, 1, 13.72f, 14.231f, 6.18f, ocean, "04");
    dish({-18.17f, 101.7f, 6.34f}, 5.43f, -1.77f);
    barrier({-5.69f, 100.48f, 0}, 0, 4.26f);
    crate({6.81f, 102.3f, 0}, 0, 1.57f);
    crate({6.81f, 102.3f, 1.57f}, 2, 1.43f);
    barrel({8.19f, 102.46f, 0}, 1);
    container({-8.26f, 110.46f, 0}, 1, Ink(0x996446, Paint), "RK 7048");
    crate({-6.278f, 112.81f, 0}, 2, 1.284f);
    terminal(uplink, "LINK");
    for (float j : {-1.f, 1.f}) {
        block({j * 1.318f, 112.39f, 0}, {1.39f, .82f, 1.25f}, graphite, .062f);
        m.box({j * 1.318f, 111.955f, .664f}, {1.03f, .108f, .664f}, {0x293339, Grate});
        m.rod({j * 1.28f, 112.4f, 1.1f}, {j * 1.28f, 112.4f, 3.22f}, .052f, alloy, 8);
        light({j * 1.28f, 112.4f, 3.22f}, .091f);
    }
    for (int i = 0; i < 48; i++) {
        float a = tau * i / 48, b = tau * (i + .74f) / 48;
        V3 o{0, 111.5f, .034f};
        m.quad(o + forward(a) * 8.79f, o + forward(b) * 8.79f, o + forward(b) * 8.901f, o + forward(a) * 8.901f,
               goldPaint, Z);
    }
    sacks({6.19f, 109.12f, 0}, 1, 5.14f);
    barrier({-3.56f, 116.497f, 0});
    barrel({-5.841f, 116.1f, 0});
    crate({3.4f, 116.38f, 0}, 1, 1.276f);
    crate({4.72f, 116.4f, 0}, 2, 1.31f);
    barrier({10.72f, 116.9f, 0}, 1, 5.2f);
    truck({15.87f, 114.92f, 0}, 1);
    mast({-19.051f, 115.342f, 0}, 25.02f);
    crate({-17.13f, 112.31f, 0});
    crate({-14.28f, 111.82f, 0}, 1);
    container({-15.69f, 120.1f, 0}, 0, Ink(0x316266, Paint), "G2 0545");
    container({-15.69f, 120.1f, 2.73f}, 0, signalRed, "PM 9851");
    barrier({-7.85f, 123.841f, 0}, 0, 5.72f);
    truck({8.14f, 122.89f, 0}, 1);
    barrel({11.642f, 124.918f, 0}, 0);
    container({19.69f, 123.57f, 0}, 1, Ink(0x38757d, Paint), "LX 2131");
    lamp({13.814f, 126.316f, 0}, 3);
    depot({19.9f, 138.31f, 0}, 3, 12.941f, 12.43f, 6.46f, ocean, "H1");
    depot({-20.537f, 138.94f, 0}, 1, 11.983f, 11.944f, 7.41f, signalRed, "H2");
    aerial({-17.81f, 135.75f, 7.61f}, 9.4f);
    crate({-12.17f, 136.73f, 0}, 2, 1.457f);
    crate({-12.17f, 136.73f, 1.457f}, 0);
    sacks({10.85f, 139.39f, 0}, 1, 6.42f);
    V3 o = extract;
    block(o - Z * .16f, {16.05f, 16.05f, .16f}, graphite, .044f, true);
    m.ring(o + Z * .01f, Z, 7.28f, 6.89f, .014f, whitePaint, 64);
    m.ring(o + Z * .01f, Z, 6.665f, 6.59f, .014f, goldPaint, 64);
    for (float i : {-1.f, 1.f}) {
        m.box(o + X * (1.617f * i) + Z * .02f, {1.027f, 5.616f, .022f}, whitePaint);
        m.text(o + Y * 4.836f * i + Z * .032f, X * i, Y * i, "H - 07", .69f, goldPaint);
    }
    m.box(o + Z * .02f, {2.43f, 1.035f, .022f}, whitePaint);
    for (int i = 0; i < 16; i++) {
        V3 p = o + forward(i * tau / 16) * 7.64f;
        m.rod(p, p + Z * .093f, .14f, iron, 8);
        m.rod(p + Z * .085f, p + Z * .131f, .102f, radiant, 8);
    }
    cable({-19.051f, 115.342f, 13.15f}, {-17.81f, 135.75f, 12.83f}, 2.75f);
    cable({-19.051f, 115.342f, 13.15f}, {20.5f, 105.42f, 15.27f}, 3.38f);
}
void World::build() {
    Level l(*this);
    auto& m = l.m;
    m.vertices.reserve(1100000);
    l.perimeter();
    l.motorPool();
    l.signalYard();
    l.flightDeck();
    for (auto p : supplies)
        l.cases(p);
    for (int i = 0; i < 2; i++) {
        Mesh& part = i ? terminalActive : terminalIdle;
        Ink color = i ? Ink(0x23e9be, Light) : Ink(0xff8726, Light);
        part.box({0, -.506f, 1.38f}, {.839f, .041f, .512f}, i ? Ink(0x163833) : Ink(0x3c2820));
        part.box({0, -.39f, 1.778f}, {.69f, .034f, .048f}, color);
        part.text({0, -.537f, 1.41f}, X, Z, i ? "ONLINE" : "LOCKED", .146f, color);
        for (int j = 0; j < 6; j++)
            part.box({(j - 2.5f) * .112f, -.531f, 1.228f}, {.09f, .015f, .035f}, color);
    }
    l.mountains();
    l.mast({-33.1f, 31.4f, 0}, 30.622f, false);
    l.mast({47.4f, 89.41f, 0}, 32.697f, false);
    for (float i : {-1.f, 1.f}) {
        for (int j = 0; j < 9; j++) {
            V3 p{i * 30.19f, 3.35f + 16.5f * j, 0};
            l.aerial(p, 12.652f);
            if (j < 8)
                for (int k = 0; k < 2; k++)
                    l.cable(p + Z * (10.75f + k * .49f), p + Y * 16.5f + Z * (10.75f + k * .49f),
                            1.28f + k * .4f);
        }
    }
    // Scattered gravel and dry scrub at wall bases. Keep central paths clear.
    for (int i = 0; i < 820; i++) {
        V3 p{l.rng.span(-26.7f, 26.7f), l.rng.span(.5f, 144.83f), .007f};
        float s = l.rng.span(.021f, .115f);
        if (fabsf(p.x) < 5 || p.y > 94)
            s *= .53f;
        if (i % 9 == 0 && fabsf(p.x) > 6 && p.y < 94 && free(p, .2f, .09f)) {
            l.bush(p, l.rng.span(.401f, 1.16f));
            continue;
        }
        m.oval(p, {s, s * .78f, s * .438f}, Ink(0x988267, Rock).shade(l.rng.span(.66f, 1.29f)), 5, 2, -.6f);
    }
    for (auto p : {V3{-5.8f, 7.8f, 0}, V3{-4.76f, 8.33f, 0}, V3{5.39f, 7.8f, 0}, V3{9.15f, 17.91f, 0},
                   V3{-11.67f, 53.98f, 0}, V3{8.98f, 39.18f, 0}})
        l.bush(p, 1.13f);
    venting = {{-31, 78, 5}, {35, 46, 5}, {-38, 133, 12}, {21, 165, 7}};
    // Group by spatial cell for coarse view and shadow culling.
    std::map<std::pair<int, int>, int> chunks;
    for (size_t i = 0; i < m.vertices.size(); i += 3) {
        V3 p = m.vertices[i].p;
        auto key = std::make_pair(int(floorf(p.x / 16)), int(floorf(p.y / 16)));
        auto [it, newCell] = chunks.try_emplace(key, int(scenery.size()));
        if (newCell)
            scenery.emplace_back();
        auto& dest = scenery[it->second].vertices;
        dest.insert(dest.end(), m.vertices.begin() + i, m.vertices.begin() + i + 3);
    }
    navigation();
}
void World::draw(Frame& f, const std::array<bool, 4>& used, float time) const {
    for (auto& m : scenery)
        f.scene.add(m);
    for (int i = 0; i < 2; i++)
        if (gates[i] < .997f) {
            TR t = at({0, i ? northGate : southGate, gates[i] * 4.9f});
            t.z *= 1 - gates[i];
            f.scene.add(shutter, t);
        }
    if (f.lighting == Lighting::Night) {
        f.floodlights = deckLights;
        for (int i = 0; i < 8; i++) {
            V3 pos = deckLights[i];
            f.sprites.push_back({pos, 3.56f, {0xffba72, .16f}, 1});
            f.sprites.push_back({pos, 1.37f, {0xffe0ad, .41f}, 1});
        }
        for (int i = 0; i < 16; i++) {
            V3 p = extract + forward(i * tau / 16) * 7.64f + Z * .15f;
            f.sprites.push_back({p, .94f, {0xffba59, .49f}, 1});
        }
    }
    if (f.lighting == Lighting::Sand) {
        Rand wind{2371};
        for (int j = 0; j < 95; j++) {
            float phase = periodic(wind.next() + time * wind.span(.06f, .133f), 1.f);
            float h = wind.next();
            V3 pos{-34 + 68 * phase, wind.span(0, 42) + 2.4f * phase, h * h * 4.8f + .22f * sinf(j + time)};
            float r = wind.span(.64f, 3.6f);
            float a = .16f * sat((dist(pos, f.view.eye.p) - 1.2f) * .21f) * sinf(pi * phase);
            f.sprites.push_back({pos, r, {0xffb268, a}, 0, j + time * .38f});
        }
    }
    int i = 0;
    for (auto p : {gateSwitch, relayA, relayB, uplink}) {
        f.scene.add(used[i++] ? terminalActive : terminalIdle, at(p));
    }
    for (auto p : lights) {
        float a = smooth(.64f, .95f, sinf(time * 4 + p.y * .05f));
        if (a > 0)
            f.sprites.push_back({p, .92f, {0xff461e, .83f * a}, 1});
    }
    for (auto p : venting) {
        for (int j = 0; j < 15; j++) {
            float t = periodic(time * .054f + j / 15.f, 1.f);
            V3 pos = p + Z * t * 30 + X * (t * t * 22 + sinf(j * 173.6f) * 1.4f) + Y * (sinf(j * 9.3f) * 2);
            f.sprites.push_back({pos, 4 + t * 10, {0x564f49, .31f * (1 - t)}, 0, t * 1.86f + j});
        }
    }
}
} // namespace dl
