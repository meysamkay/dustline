#include "graphics.hpp"
#include "shaders.hpp"
#include <stdexcept>

namespace dl {
namespace {

struct SpriteVertex {
    V3 p;
    V2 uv;
    Color color;
    float kind;
};
template <typename T> void attributes(std::initializer_list<int> widths) {
    size_t offset = 0;
    int idx = 0;
    for (auto n : widths) {
        glVertexAttribPointer(idx, n, GL_FLOAT, GL_FALSE, sizeof(T), reinterpret_cast<const void*>(offset));
        glEnableVertexAttribArray(idx++);
        offset += n * sizeof(float);
    }
}
void checkBuffer() {
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("Incomplete 3D render target");
}
void textureMode(int mode) {
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mode);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}
bool culled(V3 c, float radius, const M4& vp) {
    for (int i = 0; i < 3; i++)
        for (float s : {-1.f, 1.f}) {
            V3 n{vp.a[3] + vp.a[i] * s, vp.a[7] + vp.a[i + 4] * s, vp.a[11] + vp.a[i + 8] * s};
            float d = vp.a[15] + vp.a[i + 12] * s + dot(n, c);
            if (d < 0 && d * d > radius * radius * n.len2())
                return true;
        }
    return false;
}
} // namespace
void Geometry::set(const Mesh& mesh, bool dynamic) {
    count = mesh.count();
    if (!vao) {
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        attributes<Vertex>({3, 3, 2, 3, 1});
    }
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Vertex) * count, mesh.vertices.data(),
                 dynamic ? GL_STREAM_DRAW : GL_STATIC_DRAW);
    if (!dynamic && count) {
        V3 l = mesh.vertices.front().p, h = l;
        for (auto& v : mesh.vertices) {
            l = vmin(v.p, l);
            h = vmax(v.p, h);
        }
        center = (h + l) * .5f;
        radius = dist(l, h) * .501f;
    }
}
void Geometry::destroy() {
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
}
void Renderer::init() {
    using namespace shaders;
    worldProg = program(worldVert, worldFrag);
    shadowProg = program(depthVert, depthFrag);
    skyProg = program(fullVert, skyFrag);
    postProg = program(fullVert, postFrag);
    spriteProg = program(spriteVert, spriteFrag);
    glGenVertexArrays(1, &fullscreenVao);
    glGenVertexArrays(1, &spriteVao);
    glBindVertexArray(spriteVao);
    glGenBuffers(1, &spriteVbo);
    glBindBuffer(GL_ARRAY_BUFFER, spriteVbo);
    attributes<SpriteVertex>({3, 2, 4, 1});
    glGenFramebuffers(1, &shadowBuffer);
    glGenTextures(1, &shadowTex);
    glGenFramebuffers(1, &hdr);
    glGenTextures(1, &colorTex);
    glGenRenderbuffers(1, &depth);
    glActiveTexture(GL_TEXTURE0);
    materials();
    glUseProgram(worldProg);
    sampler(worldProg, "mats", 0);
    sampler(worldProg, "depthTex", 1);
    sampler(worldProg, "typeTex", 2);
    sampler(worldProg, "aoMap", 3);
    glUseProgram(postProg);
    sampler(postProg, "scene", 0);
    glUseProgram(spriteProg);
    sampler(spriteProg, "mats", 0);
    checkGL("scene initialization");
}
void Renderer::targets(int width, int height, int setting) {
    int r = setting == 2 ? 3072 : setting == 1 ? 2048 : 1024;
    float scale = setting == 0 ? .7f : setting == 1 ? .9f : 1;
    int desiredW = std::max(32, int(width * scale)), desiredH = std::max(32, int(height * scale));
    if (w == desiredW && h == desiredH && res == r)
        return;
    w = desiredW;
    h = desiredH;
    quality = setting;
    glActiveTexture(GL_TEXTURE0);
    if (res != r) {
        res = r;
        glBindFramebuffer(GL_FRAMEBUFFER, shadowBuffer);
        glBindTexture(GL_TEXTURE_2D, shadowTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, res, res, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT,
                     nullptr);
        textureMode(GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowTex, 0);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
        checkBuffer();
    }
    glBindFramebuffer(GL_FRAMEBUFFER, hdr);
    glBindTexture(GL_TEXTURE_2D, colorTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_FLOAT, nullptr);
    textureMode(quality == 2 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colorTex, 0);
    glBindRenderbuffer(GL_RENDERBUFFER, depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
    checkBuffer();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}
void Renderer::draw(const Poses& poses, GLuint shader, const M4& vp, bool shadows) {
    int model = glGetUniformLocation(shader, "model"), tint = glGetUniformLocation(shader, "tint");
    for (auto& t : poses.list) {
        auto& g = cache[t.mesh];
        if (!g.vao)
            g.set(*t.mesh, false);
        if (!g.count || culled(t.pose(g.center), g.radius, vp))
            continue;
        M4 m = M4::model(t.pose);
        glUniformMatrix4fv(model, 1, GL_FALSE, m.a);
        if (!shadows)
            glUniform3f(tint, t.tint.x, t.tint.y, t.tint.z);
        glBindVertexArray(g.vao);
        glDrawArrays(GL_TRIANGLES, 0, g.count);
    }
}
void Renderer::drawMesh(const Mesh& mesh, GLuint shader) {
    if (!mesh.count())
        return;
    stream.set(mesh, true);
    glBindVertexArray(stream.vao);
    matrix(shader, "model", M4::model({}));
    vec(shader, "tint", white);
    glDrawArrays(GL_TRIANGLES, 0, mesh.count());
}
void Renderer::drawSprites(Frame& frame, const M4& vp) {
    if (frame.sprites.empty())
        return;
    TR cam = frame.view.eye;
    std::sort(frame.sprites.begin(), frame.sprites.end(),
              [&](const Sprite& a, const Sprite& b) { return dot(a.p - b.p, cam.y) > 0; });
    std::vector<SpriteVertex> v;
    v.reserve(frame.sprites.size() * 6);
    for (auto& s : frame.sprites) {
        if (dot(s.p - cam.p, cam.y) < .1f)
            continue;
        float a = s.size * cosf(s.angle), b = s.size * sinf(s.angle);
        V3 r = cam.x * a + cam.z * b, u = cam.z * a - cam.x * b;
        auto pt = [&](float x, float y) {
            v.push_back({s.p + r * x + u * y, {.5f + x * .5f, .5f + y * .5f}, s.color, s.style});
        };
        pt(-1, -1);
        pt(1, -1);
        pt(1, 1);
        pt(-1, -1);
        pt(1, 1);
        pt(-1, 1);
    }
    glUseProgram(spriteProg);
    matrix(spriteProg, "vp", vp);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glBindVertexArray(spriteVao);
    glBindBuffer(GL_ARRAY_BUFFER, spriteVbo);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(SpriteVertex), v.data(), GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, GLsizei(v.size()));
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}
void Renderer::render(Frame& f, const Canvas& canvas, int setting) {
    targets(canvas.pixelsX, canvas.pixelsY, setting);
    auto& view = f.view;
    TR cam = view.eye;
    float scale = tanf(view.fov * .5f);
    M4 vp = M4::perspective(view.fov, view.aspect, .048f, 480) * M4::view(cam);
    // Snap the light camera to shadow texels so slow movement doesn't crawl.
    V3 sun = f.lighting == Lighting::Night  ? V3(.39f, .88f, .473f).unit()
             : f.lighting == Lighting::Sand ? V3(.18f, .83f, .238f).unit()
                                            : V3(.63f, .76f, .595f).unit();
    TR light = face({}, angle(-sun), elevation(-sun));
    float width = 93, step = width / res;
    V3 p = light.invVec(cam.p + cam.y * 12);
    p.x = roundf(p.x / step) * step;
    p.z = roundf(p.z / step) * step;
    light.p = light.vec(p) + sun * 115;
    M4 lvp = M4::ortho(width, width, 3, 235) * M4::view(light);

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowBuffer);
    glViewport(0, 0, res, res);
    glClear(GL_DEPTH_BUFFER_BIT);
    glDisable(GL_CULL_FACE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.8f, 2.f);
    glUseProgram(shadowProg);
    matrix(shadowProg, "vp", lvp);
    draw(f.scene, shadowProg, lvp, true);
    glDisable(GL_POLYGON_OFFSET_FILL);

    glBindFramebuffer(GL_FRAMEBUFFER, hdr);
    glViewport(0, 0, w, h);
    glClear(GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glUseProgram(skyProg);
    vec(skyProg, "front", cam.y);
    vec(skyProg, "side", cam.x * (scale * view.aspect));
    vec(skyProg, "up", cam.z * scale);
    vec(skyProg, "sun", sun);
    num(skyProg, "time", f.time);
    num(skyProg, "lighting", float(f.lighting));
    glBindVertexArray(fullscreenVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glUseProgram(worldProg);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D_ARRAY, textures);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, shadowTex);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, canvas.type);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, occlusion);
    glActiveTexture(GL_TEXTURE0);
    matrix(worldProg, "vp", vp);
    matrix(worldProg, "lightVP", lvp);
    vec(worldProg, "eye", cam.p);
    vec(worldProg, "sun", sun);
    vec(worldProg, "source", f.source);
    num(worldProg, "hand", 0);
    num(worldProg, "quality", float(quality));
    num(worldProg, "lighting", float(f.lighting));
    if (f.lighting == Lighting::Night) {
        static_assert(sizeof(V3) == 3 * sizeof(float));
        glUniform3fv(glGetUniformLocation(worldProg, "flood"), GLsizei(f.floodlights.size()),
                     &f.floodlights[0].x);
    }
    num(worldProg, "flash", f.flash);
    num(worldProg, "energy", f.energy);
    draw(f.scene, worldProg, vp);
    drawMesh(f.dynamic, worldProg);
    glDisable(GL_CULL_FACE);
    drawMesh(f.fx, worldProg);
    drawSprites(f, vp);

    // Separate depth and projection keep the hands clear of nearby walls.
    if (!f.hand.list.empty() || f.handFx.count()) {
        glClear(GL_DEPTH_BUFFER_BIT);
        glUseProgram(worldProg);
        float handAngle = 2 * atanf(tanf(f.handFov * .5f) * clamp(sqrtf(1.44f / view.aspect), 1.f, 1.39f));
        M4 hvp = M4::perspective(handAngle, view.aspect, .012f, 6) * M4::view({});
        matrix(worldProg, "vp", hvp);
        num(worldProg, "hand", 1);
        vec(worldProg, "eye", {});
        vec(worldProg, "sun", cam.invVec(sun));
        glEnable(GL_CULL_FACE);
        draw(f.hand, worldProg, hvp);
        glDisable(GL_CULL_FACE);
        drawMesh(f.handFx, worldProg);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, canvas.pixelsX, canvas.pixelsY);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glUseProgram(postProg);
    glBindTexture(GL_TEXTURE_2D, colorTex);
    if (quality == 2)
        glGenerateMipmap(GL_TEXTURE_2D);
    num(postProg, "quality", float(quality));
    num(postProg, "time", f.time);
    num(postProg, "damage", f.damage);
    num(postProg, "low", f.low);
    num(postProg, "flash", f.flash);
    num(postProg, "dark", f.dark);
    glBindVertexArray(fullscreenVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}
void Renderer::cleanup() {
    for (auto& entry : cache)
        entry.second.destroy();
    cache.clear();
    stream.destroy();
    for (GLuint shader : {shadowProg, worldProg, skyProg, postProg, spriteProg})
        glDeleteProgram(shader);
    GLuint tex[] = {textures, colorTex, shadowTex, occlusion};
    glDeleteTextures(4, tex);
    glDeleteFramebuffers(1, &shadowBuffer);
    glDeleteFramebuffers(1, &hdr);
    glDeleteRenderbuffers(1, &depth);
    glDeleteVertexArrays(1, &fullscreenVao);
    glDeleteVertexArrays(1, &spriteVao);
    glDeleteBuffers(1, &spriteVbo);
}
} // namespace dl
