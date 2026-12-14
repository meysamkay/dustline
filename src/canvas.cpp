#include "graphics.hpp"
#include <webp/decode.h>
#include <webp/encode.h>
#include <stdexcept>
#include <cstring>

namespace dl {
static GLuint makeShader(GLenum mode, const char* data) {
    GLuint s = glCreateShader(mode);
    glShaderSource(s, 1, &data, nullptr);
    glCompileShader(s);
    GLint ok;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[8192]{};
        glGetShaderInfoLog(s, sizeof log, nullptr, log);
        throw std::runtime_error(log);
    }
    return s;
}
GLuint program(const char* vs, const char* fs) {
    auto p = glCreateProgram(), v = makeShader(GL_VERTEX_SHADER, vs), f = makeShader(GL_FRAGMENT_SHADER, fs);
    glAttachShader(p, v);
    glAttachShader(p, f);
    glLinkProgram(p);
    glDeleteShader(v);
    glDeleteShader(f);
    GLint ok;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[8192]{};
        glGetProgramInfoLog(p, sizeof log, nullptr, log);
        throw std::runtime_error(log);
    }
    return p;
}
void matrix(GLuint p, const char* name, const M4& m) {
    glUniformMatrix4fv(glGetUniformLocation(p, name), 1, GL_FALSE, m.a);
}
void vec(GLuint p, const char* name, V3 v) {
    glUniform3f(glGetUniformLocation(p, name), v.x, v.y, v.z);
}
void num(GLuint p, const char* name, float v) {
    glUniform1f(glGetUniformLocation(p, name), v);
}
void sampler(GLuint p, const char* name, int v) {
    glUniform1i(glGetUniformLocation(p, name), v);
}
void checkGL(const char* msg) {
    GLenum err = glGetError();
    if (err != GL_NO_ERROR)
        throw std::runtime_error(str("OpenGL error 0x%x at %s", err, msg));
}
void saveFrame(const std::string& path, int w, int h) {
    std::vector<uint8_t> data(w * h * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    uint8_t* bytes = nullptr;
    auto start = data.data() + 3 * w * (h - 1);
    size_t n = WebPEncodeRGB(start, w, h, -3 * w, 96, &bytes);
    if (!n)
        throw std::runtime_error("Could not encode screenshot");
    FILE* file = fopen(path.c_str(), "wb");
    if (!file) {
        WebPFree(bytes);
        throw std::runtime_error("Cannot write " + path);
    }
    fwrite(bytes, 1, n, file);
    fclose(file);
    WebPFree(bytes);
}
static const char* canvasVert = R"GLSL(#version 330 core
layout(location=0)in vec2 a;
layout(location=1)in vec2 uv;
layout(location=2)in vec4 color;
layout(location=3)in float kind;
out vec4 C;out vec2 V;flat out int K;
uniform vec2 screen;
void main(){
    gl_Position=vec4(a/screen*vec2(2,-2)+vec2(-1,1),0,1);
    C=color;V=uv;K=int(kind+.1);
}
)GLSL";
static const char* canvasFrag = R"GLSL(#version 330 core
in vec4 C;in vec2 V;flat in int K;
out vec4 color;
uniform sampler2D typeTex,artTex;
float hash(vec2 p){
    vec3 p3=fract(vec3(p.xyx)*.1031);
    p3+=dot(p3,p3.yzx+33.33);
    return fract((p3.x+p3.y)*p3.z);
}
void main(){
    color=C;
    if(K==1)color.a*=texture(typeTex,V).r;
    if(K==2)color.rgb*=texture(artTex,V).rgb;
    if(K==3||K==5){
        vec2 p=gl_FragCoord.xy;
        float n=hash(floor(p)),m=hash(floor(p*.44));
        float w=hash(floor(p*vec2(.11,1.3)));
        float dust=smoothstep(.83,.995,n*.54+m*.38+w*.08);
        color.rgb*=1.-(K==3?.12:.065)*(1.-n);
        color.a*=1.-dust*(K==3?.96:.55);
    }
    if(K==4){float r=length(V*2.-1.);color.a*=pow(max(0.,1.-r*r),3.);}
}
)GLSL";
static GLuint readWebp(const uint8_t* data, size_t size, bool mip) {
    int w = 0, h = 0;
    uint8_t* decoded = WebPDecodeRGB(data, size, &w, &h);
    if (!decoded)
        throw std::runtime_error("Invalid embedded texture");
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, decoded);
    WebPFree(decoded);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mip ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (mip) {
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, -.43f);
    }
    return tex;
}
void Canvas::init() {
    prog = program(canvasVert, canvasFrag);
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    int comps[] = {2, 2, 4, 1};
    size_t off = 0;
    for (int i = 0; i < 4; i++) {
        glVertexAttribPointer(i, comps[i], GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)off);
        glEnableVertexAttribArray(i);
        off += comps[i] * sizeof(float);
    }
    art = readWebp(menu_begin, menu_end - menu_begin, true);
    const uint8_t* imageData = type_begin + sizeof(Glyph) * 4 * 96;
    type = readWebp(imageData, type_end - imageData, true);
    glUseProgram(prog);
    sampler(prog, "typeTex", 0);
    sampler(prog, "artTex", 1);
    checkGL("menu initialization");
}
void Canvas::cleanup() {
    glDeleteTextures(1, &type);
    glDeleteTextures(1, &art);
    glDeleteProgram(prog);
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
}
void Canvas::resize(int width, int height) {
    pixelsX = std::max(1, width);
    pixelsY = std::max(1, height);
    w = std::max(1040.f, pixelsX * 900.f / pixelsY);
    h = w * pixelsY / pixelsX;
}
void Canvas::start(bool clear) {
    batch.clear();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, pixelsX, pixelsY);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    if (clear) {
        glClearColor(.02, .04, .05, 1);
        glClear(GL_COLOR_BUFFER_BIT);
    }
}
void Canvas::finish() {
    if (batch.empty())
        return;
    glUseProgram(prog);
    glUniform2f(glGetUniformLocation(prog, "screen"), w, h);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, type);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, art);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, batch.size() * sizeof(UIVertex), batch.data(), GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, GLsizei(batch.size()));
    glDisable(GL_BLEND);
    glActiveTexture(GL_TEXTURE0);
}
void Canvas::tri(V2 a, V2 b, V2 c, Color col, float kind) {
    vert(a, col, kind);
    vert(b, col, kind);
    vert(c, col, kind);
}
void Canvas::quad(V2 a, V2 b, V2 c, V2 d, Color col, float kind) {
    tri(a, b, c, col, kind);
    tri(a, c, d, col, kind);
}
void Canvas::rect(float x, float y, float width, float height, Color col, float kind) {
    quad({x, y}, {x + width, y}, {x + width, y + height}, {x, y + height}, col, kind);
}
void Canvas::image(Rect r, V2 uv, V2 extent, Color col, float kind) {
    V2 a{r.x, r.y}, b{r.x + r.w, r.y}, c{r.x + r.w, r.y + r.h}, d{r.x, r.y + r.h};
    V2 l = uv + V2{extent.x, 0}, m = uv + extent, n = uv + V2{0, extent.y};
    pt(a, uv, col, kind);
    pt(b, l, col, kind);
    pt(c, m, col, kind);
    pt(a, uv, col, kind);
    pt(c, m, col, kind);
    pt(d, n, col, kind);
}
void Canvas::gradient(float x, float y, float width, float height, Color a, Color b, bool vertical) {
    V2 p{x, y}, q{x + width, y}, r{x + width, y + height}, s{x, y + height};
    vert(p, a);
    vert(q, vertical ? a : b);
    vert(r, b);
    vert(p, a);
    vert(r, b);
    vert(s, vertical ? b : a);
}
void Canvas::line(V2 a, V2 b, float width, Color col) {
    V2 n = (b - a).unit().perp() * (width * .5f);
    quad(a - n, b - n, b + n, a + n, col);
}
void Canvas::border(Rect r, float width, Color col) {
    rect(r.x, r.y, r.w, width, col);
    rect(r.x, r.y + r.h - width, r.w, width, col);
    rect(r.x, r.y + width, width, r.h - 2 * width, col);
    rect(r.x + r.w - width, r.y + width, width, r.h - 2 * width, col);
}
void Canvas::cut(Rect r, float k, Color col, float kind) {
    float x = r.x, y = r.y, w0 = r.w, h0 = r.h;
    rect(x, y, w0 - k, h0, col, kind);
    quad({x + w0 - k, y}, {x + w0, y}, {x + w0, y + h0 - k}, {x + w0 - k, y + h0}, col, kind);
}
void Canvas::disc(V2 c, float radius, Color col, int sides) {
    V2 a = c + V2{radius, 0};
    for (int i = 1; i <= sides; i++) {
        float f = i * tau / sides;
        V2 b = c + V2{cosf(f), sinf(f)} * radius;
        tri(c, a, b, col);
        a = b;
    }
}
void Canvas::arc(V2 c, float r, float width, float from, float to, Color col, int sides) {
    V2 a{cosf(from), sinf(from)};
    for (int i = 1; i <= sides; i++) {
        float f = mix(from, to, float(i) / sides);
        V2 b{cosf(f), sinf(f)};
        quad(c + a * r, c + b * r, c + b * (r - width), c + a * (r - width), col);
        a = b;
    }
}
void Canvas::diamond(V2 c, float r, float width, Color col) {
    arc(c, r, width * 1.4142f, 0, tau, col, 4);
}
void Canvas::glow(V2 c, float r, Color col) {
    image({c.x - r, c.y - r, r * 2, r * 2}, {}, {1, 1}, col, 4);
}
void Canvas::text(int font, const std::string& msg, float x, float y, float height, Color col, float tracking,
                  float align, float stretch) {
    if (align != 0)
        x -= textWidth(font, msg, height, tracking) * stretch * align;
    for (char c : msg) {
        auto& g = glyph(font, c);
        float k = height / g.cap;
        if (g.w > 0)
            image({x + g.left * k * stretch, y + g.top * k, g.w * k * stretch, g.h * k},
                  {g.x / 2048.f, g.y / 1024.f}, {g.w / 2048.f, g.h / 1024.f}, col, 1);
        x += (g.advance * k + tracking) * stretch;
    }
}
void Canvas::shadowText(int font, const std::string& msg, float x, float y, float height, Color col,
                        float tracking, float align, float stretch) {
    text(font, msg, x + 1, y + 2, height, Color(0x05090b, .8f * col.a), tracking, align, stretch);
    text(font, msg, x, y, height, col, tracking, align, stretch);
}
void Canvas::artBackground(float offsetX, float offsetY) {
    float width = std::max(w, h * 1672.f / 941.f) * 1.018f, height = width * 941.f / 1672.f;
    float x = (w - width) * .64f + offsetX, y = (h - height) * .2f + offsetY;
    image({x, y, width, height}, {}, {1, 1}, 0xffffff, 2);
}
} // namespace dl
