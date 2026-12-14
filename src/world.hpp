#pragma once
#include "graphics.hpp"
#include <array>

namespace dl {
constexpr float southGate = 42, northGate = 94, wallX = 27, farWall = 146;
constexpr V3 deployment{0, 4, 0}, gateSwitch{-5.8f, 40.3f, 0};
constexpr V3 relayA{-19, 65, 2.4f}, relayB{19, 71, 0}, uplink{0, 111.5f, 0}, extract{0, 134, .16f};
constexpr V3 supplies[] = {{7.2f, 31, 0}, {-9, 48, 0},    {11, 86, 0},
                           {-9, 104, 0},  {7.9f, 115, 0}, {-16, 132, 0}};
struct Arena {
    const char* name;
    const char* conditions;
    const char* description;
    float south, north;
    Lighting lighting;
    V3 camera;
    float yaw, pitch;
    constexpr float center() const { return (south + north) * .5f; }
};
constexpr Arena arenas[] = {{"MOTOR POOL",
                             "SANDSTORM",
                             "Tight cover along a central road",
                             0,
                             southGate,
                             Lighting::Sand,
                             {-9.5f, 3.3f, 6.8f},
                             16,
                             -11},
                            {"SIGNAL YARD",
                             "LATE AFTERNOON",
                             "A rooftop above three crossing routes",
                             southGate,
                             northGate,
                             Lighting::Sun,
                             {-9.f, 46.f, 7.5f},
                             11,
                             -10},
                            {"FLIGHT DECK",
                             "NIGHT",
                             "Open ground under the floodlights",
                             northGate,
                             farWall,
                             Lighting::Night,
                             {9.1f, 144.5f, 6.6f},
                             217,
                             -13}};
inline int area(float y) {
    return y < southGate ? 0 : y < northGate ? 1 : 2;
}
struct SurfaceHit {
    float d = 1e4f;
    V3 n{};
    int id = -1;
};
struct Node {
    V3 p;
    std::array<int, 10> edge{};
    int count = 0;
};
struct World {
    static constexpr float cell = 4;
    static constexpr int cols = 16, rows = 40;
    std::array<std::vector<int>, cols * rows> spatial;
    std::vector<Box> solids;
    std::vector<bool> floors;
    std::vector<Node> nodes;
    std::vector<Mesh> scenery;
    Mesh shutter, terminalActive, terminalIdle, beacon, smoke;
    std::array<Mesh, 3> radio;
    std::vector<V3> lights, venting;
    std::array<float, 2> gates{};
    void build();
    void addBox(V3 center, V3 size, bool walk = false);
    static int cellX(float x) { return clamp(int((x + 32) / cell), 0, cols - 1); }
    static int cellY(float y) { return clamp(int((y + 6) / cell), 0, rows - 1); }
    Box door(int gate) const {
        float y = gate ? northGate : southGate, z = gates[gate] * 4.9f;
        return {{-5, y - .4f, z}, {5, y + .4f, 5.1f}};
    }
    template <typename F> void nearby(V3 p, float radius, F fn) const {
        int x0 = cellX(p.x - radius), x1 = cellX(p.x + radius), y0 = cellY(p.y - radius),
            y1 = cellY(p.y + radius);
        for (int j = y0; j <= y1; j++)
            for (int i = x0; i <= x1; i++) {
                for (int k : spatial[j * cols + i])
                    fn(solids[k], k);
            }
        for (int i = 0; i < 2; i++)
            if (fabsf(p.y - (i ? northGate : southGate)) < radius + .4f)
                fn(door(i), -2 - i);
    }
    bool free(V3 p, float radius = .35f, float height = 1.83f) const;
    float floorAt(V3 p, float radius = .32f, float rise = .3f) const;
    void move(V3& p, V3& vel, bool& grounded, float height, float radius, float dt) const;
    SurfaceHit cast(V3 start, V3 dir, float range = 130) const;
    bool visible(V3 a, V3 b) const {
        V3 v = b - a;
        float length = v.len();
        return length < .001f || cast(a, v / length, length).d >= length - .002f;
    }
    void navigation();
    int nearest(V3 pos, int region = -1) const;
    std::vector<V3> route(V3 start, V3 end) const;
    void draw(Frame& f, const std::array<bool, 4>& used, float time) const;
};
} // namespace dl
