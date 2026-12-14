#pragma once
#include "world.hpp"
namespace dl {
constexpr Ink iron{0x424950, Iron}, charcoal{0x272e32, Paint}, alloy{0x899490, Iron},
    sandWall{0xddc9a3, Stucco}, cement{0xacaa99, Concrete}, whitePaint{0xe4e0d1, Paint},
    graphite{0x414444, Paint}, goldPaint{0xec9a29, Paint}, signalRed{0xb8502b, Paint}, ocean{0x437677, Paint},
    glass{0x243d46, Glass}, blackTyre{0x191e21, Rubber}, shadow{0x1f2425, Plain}, radiant{0xffda91, Light},
    aqua{0x43e6dd, Light};
struct Level {
    World& world;
    Mesh m;
    Rand rng{78123};
    explicit Level(World& w) : world(w) {}
    void collider(V3 base, V3 dimensions, bool walk = false);
    void block(V3 base, V3 dimensions, Ink ink, float bevel = 0, bool walk = false);
    void crate(V3 p, int style = 0, float size = 1.26f);
    void cases(V3 p, float yaw = 0);
    void barrel(V3 p, int color = 0);
    void container(V3 p, int rotation, Ink ink, const std::string& code);
    void hazard(V3 p, V3 r, V3 up, float width, float height);
    void barrier(V3 p, int rotation = 0, float length = 3.6f);
    void sacks(V3 p, int rotation = 0, float length = 4.2f);
    void truck(V3 p, int rotation = 0);
    void dish(V3 p, float r, float yaw);
    void aerial(V3 p, float h);
    void cable(V3 a, V3 b, float sag, float radius = .025f);
    void mast(V3 p, float h, bool solid = true);
    void lamp(V3 p, int rotation = 0);
    void tree(V3 p, float h);
    void bush(V3 p, float size);
    void stone(V3 p, float r, bool solid = false);
    void mountains();
    void light(V3 p, float size = .13f);
    void stairs(V3 p, int rotation, int count, float width);
    void rail(V3 a, V3 b, float h = 1.03f, bool collide = false);
    void windows(V3 p, int rotation, int n, float width, float h = 1.26f);
    void door(V3 p, int rotation, float width, float h = 2.65f);
    void vent(V3 p, int rotation, float w = 1.42f);
    void roof(V3 p, float w, float d);
    void depot(V3 p, int rotation, float w, float d, float h, Ink accent, const std::string& id);
    void arch(float y, int index);
    void perimeter();
    void motorPool();
    void signalYard();
    void flightDeck();
    void terminal(V3 pos, const std::string& name);
    void compound();
};
} // namespace dl
