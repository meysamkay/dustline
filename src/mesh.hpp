#pragma once
#include "math.hpp"

namespace dl {
// First group indexes the tiled surface textures, the rest have special shaders.
enum Surface {
    Plain,
    Sand,
    Stucco,
    Concrete,
    Paint,
    Iron,
    Plank,
    Rubber,
    Cloth,
    Camo,
    Road,
    Rock,
    Grate,
    Glass,
    Rib,
    TileCount,
    Light = TileCount,
    Letter,
    LampLetter,
    Mirror
};
struct Ink {
    V3 col;
    int mat;
    constexpr Ink(unsigned c = 0xffffff, int m = Plain) : col(rgb(c)), mat(m) {}
    constexpr Ink(V3 c, int m = Plain) : col(c), mat(m) {}
    Ink shade(float f) const { return {col * f, mat}; }
};
struct Vertex {
    V3 p, n;
    V2 uv;
    V3 color;
    float surface;
};
struct Mesh {
    std::vector<Vertex> vertices;
    TR t;
    void clear() {
        vertices.clear();
        t = {};
    }
    int count() const { return int(vertices.size()); }
    void append(const Mesh& other, const TR& pose = {}, V3 tint = white);
    void emit(V3 pos, V3 normal, V2 uv, Ink ink) {
        vertices.push_back({t(pos), t.vec(normal), uv, ink.col, float(ink.mat)});
    }
    static float tile(int m) {
        constexpr float sizes[] = {1, 4.2f, 3, 3.5f, 2, .62f, 1.4f, .24f, .29f, .82f, 4.5f, 5, 1, 2, .66f};
        return m >= 0 && m < TileCount ? sizes[m] : 1.f;
    }
    V2 uv(V3 p, V3 n, float scale) const {
        V3 a = t.p + p;
        if (fabsf(n.z) > .7f)
            return {a.x * scale, a.y * scale};
        return {(fabsf(n.y) > .7f ? a.x : a.y) * scale, a.z * scale};
    }
    void tri(V3 a, V3 b, V3 c, Ink ink, V3 out = {});
    void quad(V3 a, V3 b, V3 c, V3 d, Ink ink, V3 out = {});
    void faceQuad(V3 p, V3 r, V3 u, Ink ink) { quad(p - r - u, p + r - u, p + r + u, p - r + u, ink); }
    void box(V3 p, V3 size, Ink ink, float bevel = 0);
    void rod(V3 a, V3 b, float r, Ink ink, int sides = 10, float endRadius = -1, bool caps = true);
    void beam(V3 a, V3 b, float width, float depth, Ink ink, float bevel = 0);
    void oval(V3 center, V3 radius, Ink ink, int sides = 12, int rings = 7, float low = -pi / 2,
              float high = pi / 2);
    void ring(V3 center, V3 axis, float outer, float inner, float length, Ink ink, int sides = 20);
    void text(V3 p, V3 right, V3 up, const std::string& msg, float height, Ink ink, int font = Display,
              float spacing = .08f, float stretch = 1);
    void stripe(V3 p, V3 r, V3 u, Ink ink, int n = 3);
    void profile(V3 p, const std::vector<V2>& yz, float width, Ink ink);
};
struct Instance {
    const Mesh* mesh;
    TR pose;
    V3 tint;
};
struct Poses {
    std::vector<Instance> list;
    void add(const Mesh& m, TR t = {}, V3 tint = white) { list.push_back({&m, t, tint}); }
    void clear() { list.clear(); }
};
} // namespace dl
