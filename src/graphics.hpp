#pragma once
#include "mesh.hpp"
#define GL_GLEXT_PROTOTYPES 1
#include <SDL.h>
#include <SDL_opengl.h>
#include <unordered_map>

namespace dl {
GLuint program(const char* vs, const char* fs);
void matrix(GLuint p, const char* name, const M4& m);
void vec(GLuint p, const char* name, V3 v);
void num(GLuint p, const char* name, float v);
void sampler(GLuint p, const char* name, int v);
void checkGL(const char* msg);
void saveFrame(const std::string& path, int w, int h);

struct Color {
    V3 c;
    float a;
    constexpr Color(unsigned hex = 0xffffff, float alpha = 1) : c(rgb(hex)), a(alpha) {}
    constexpr Color(V3 color, float alpha = 1) : c(color), a(alpha) {}
    Color fade(float opacity) const { return {c, a * opacity}; }
    Color shade(float f) const { return {c * f, a}; }
};
struct Rect {
    float x, y, w, h;
    bool contains(V2 p) const { return p.x >= x && p.y >= y && p.x < x + w && p.y < y + h; }
};
struct UIVertex {
    V2 p, uv;
    V3 c;
    float alpha, kind;
};
struct Canvas {
    float w = 1600, h = 900;
    int pixelsX = 1600, pixelsY = 900;
    GLuint vao = 0, vbo = 0, prog = 0, art = 0, type = 0;
    std::vector<UIVertex> batch;
    void init();
    void resize(int width, int height);
    void start(bool clear = true);
    void finish();
    void cleanup();
    void pt(V2 p, V2 uv, Color col, float kind) { batch.push_back({p, uv, col.c, col.a, kind}); }
    void vert(V2 p, Color col, float kind = 0) { pt(p, {}, col, kind); }
    void tri(V2 a, V2 b, V2 c, Color col, float kind = 0);
    void quad(V2 a, V2 b, V2 c, V2 d, Color col, float kind = 0);
    void image(Rect r, V2 uv, V2 extent, Color col, float kind);
    void rect(float x, float y, float width, float height, Color col, float kind = 0);
    void gradient(float x, float y, float width, float height, Color a, Color b, bool vertical = false);
    void line(V2 a, V2 b, float width, Color col);
    void border(Rect r, float width, Color col);
    void cut(Rect r, float cut, Color col, float kind = 0);
    void disc(V2 c, float r, Color col, int sides = 32);
    void arc(V2 c, float r, float width, float from, float to, Color col, int sides = 48);
    void diamond(V2 c, float r, float width, Color col);
    void glow(V2 c, float r, Color col);
    void text(int font, const std::string& msg, float x, float y, float height, Color col = 0xffffff,
              float tracking = 0, float align = 0, float stretch = 1);
    void shadowText(int font, const std::string& msg, float x, float y, float height, Color col = 0xffffff,
                    float tracking = 0, float align = 0, float stretch = 1);
    void artBackground(float offsetX = 0, float offsetY = 0);
};
struct Sprite {
    V3 p;
    float size;
    Color color;
    float style;
    float angle = 0;
};
struct View {
    TR eye;
    float fov = 65 * deg;
    float aspect = 16.f / 9;
    V2 project(V3 world, float w, float h, float* depth = nullptr) const {
        V3 v = eye.invVec(world - eye.p);
        if (depth)
            *depth = v.y;
        float k = h * .5f / (tanf(fov * .5f) * std::max(v.y, .01f));
        return {w * .5f + v.x * k, h * .5f - v.z * k};
    }
};
enum class Lighting { Sand, Sun, Night };
struct Frame {
    Lighting lighting = Lighting::Sun;
    std::array<V3, 10> floodlights{};
    View view;
    Poses scene, hand;
    Mesh dynamic, fx, handFx;
    std::vector<Sprite> sprites;
    float time = 0, damage = 0, low = 0, flash = 0, dark = 0, handFov = 57 * deg;
    V3 source{}, tracked{};
    float energy = 0;
    void clear() {
        scene.clear();
        hand.clear();
        dynamic.clear();
        fx.clear();
        handFx.clear();
        sprites.clear();
        damage = low = flash = energy = dark = 0;
        lighting = Lighting::Sun;
    }
};
struct Geometry {
    GLuint vao = 0, vbo = 0;
    int count = 0;
    V3 center{};
    float radius = 0;
    void set(const Mesh& mesh, bool stream);
    void destroy();
};
struct Renderer {
    GLuint shadowProg = 0, worldProg = 0, skyProg = 0, postProg = 0, spriteProg = 0;
    GLuint fullscreenVao = 0, shadowBuffer = 0, shadowTex = 0, hdr = 0, colorTex = 0, depth = 0;
    GLuint textures = 0, occlusion = 0, spriteVao = 0, spriteVbo = 0;
    int w = 0, h = 0, res = 0, quality = 2;
    Geometry stream;
    std::unordered_map<const Mesh*, Geometry> cache;
    void init();
    void targets(int width, int height, int setting);
    void materials();
    void bakeAO(const std::vector<Box>& solids);
    void render(Frame& frame, const Canvas& canvas, int setting);
    void draw(const Poses& poses, GLuint shader, const M4& vp, bool shadows = false);
    void drawMesh(const Mesh& mesh, GLuint shader);
    void drawSprites(Frame& frame, const M4& vp);
    void cleanup();
};
} // namespace dl
