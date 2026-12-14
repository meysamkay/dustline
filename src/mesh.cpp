#include "mesh.hpp"

namespace dl {
namespace {
V3 faceNormal(V3 a, V3 b) {
    // The cross product scales with area. A millimetre-wide bevel is still visible.
    V3 n = cross(a, b);
    float sqLen = n.len2();
    return sqLen > 1.e-22f ? n / std::sqrt(sqLen) : Z;
}
} // namespace
void Mesh::append(const Mesh& other, const TR& pose, V3 tint) {
    auto xf = t * pose;
    for (auto v : other.vertices) {
        v.p = xf(v.p);
        v.n = xf.vec(v.n);
        v.color = v.color * tint;
        vertices.push_back(v);
    }
}
void Mesh::tri(V3 a, V3 b, V3 c, Ink ink, V3 out) {
    V3 n = faceNormal(b - a, c - a);
    if (dot(n, out) < 0) {
        std::swap(b, c);
        n = -n;
    }
    float f = 1 / tile(ink.mat);
    emit(a, n, uv(a, n, f), ink);
    emit(b, n, uv(b, n, f), ink);
    emit(c, n, uv(c, n, f), ink);
}
void Mesh::quad(V3 a, V3 b, V3 c, V3 d, Ink ink, V3 out) {
    V3 n = faceNormal(b - a, d - a);
    if (dot(n, out) < 0) {
        std::swap(b, d);
        n = -n;
    }
    float f = 1 / tile(ink.mat);
    V2 A = uv(a, n, f), B = uv(b, n, f), C = uv(c, n, f), D = uv(d, n, f);
    emit(a, n, A, ink);
    emit(b, n, B, ink);
    emit(c, n, C, ink);
    emit(c, n, C, ink);
    emit(d, n, D, ink);
    emit(a, n, A, ink);
}

void Mesh::box(V3 p, V3 size, Ink ink, float bevel) {
    V3 h = size * .5f;
    float r = std::min({bevel, h.x * .96f, h.y * .96f, h.z * .96f});
    V3 in = h - white * r, axes[3] = {X, Y, Z};
    for (int k = 0; k < 3; k++) {
        V3 a = axes[k], b = axes[(k + 1) % 3], c = axes[(k + 2) % 3];
        V3 off = a * h.at(k), w = b * in.at((k + 1) % 3), v = c * in.at((k + 2) % 3);
        faceQuad(p + off, w, v, ink);
        faceQuad(p - off, -w, v, ink);
        if (r <= 0)
            continue;
        for (float i : {-1.f, 1.f})
            for (float j : {-1.f, 1.f}) {
                V3 o = p + w * i + v * j, u = a * in.at(k), d = b * (i * r), e = c * (j * r);
                quad(o + d - u, o + d + u, o + e + u, o + e - u, ink, d + e);
            }
    }
    if (r > 0)
        for (float i : {-1.f, 1.f})
            for (float j : {-1.f, 1.f})
                for (float k : {-1.f, 1.f}) {
                    V3 s{i, j, k}, q = p + in * s;
                    tri(q + X * i * r, q + Y * j * r, q + Z * k * r, ink, s);
                }
}

void Mesh::rod(V3 a, V3 b, float r, Ink ink, int sides, float endRadius, bool caps) {
    auto ax = axisZ(a, b - a);
    float r2 = endRadius < 0 ? r : endRadius;
    float slope = (r - r2) / std::max(.0001f, dist(a, b));
    float scale = 1 / tile(ink.mat);
    V3 prev = ax.x;
    for (int i = 1; i <= sides; i++) {
        float f = tau * i / sides;
        V3 next = ax.x * cosf(f) + ax.y * sinf(f);
        V3 A = a + prev * r, B = a + next * r, C = b + next * r2, D = b + prev * r2;
        V3 n = (prev + ax.z * slope).unit(), m = (next + ax.z * slope).unit();
        V3 uvn = (prev + next).unit();
        if (sides <= 7)
            n = m = (uvn + ax.z * slope).unit();
        V2 va = uv(A, uvn, scale), vb = uv(B, uvn, scale), vc = uv(C, uvn, scale), vd = uv(D, uvn, scale);
        emit(A, n, va, ink);
        emit(B, m, vb, ink);
        emit(C, m, vc, ink);
        emit(C, m, vc, ink);
        emit(D, n, vd, ink);
        emit(A, n, va, ink);
        if (caps) {
            tri(a, B, A, ink);
            tri(b, D, C, ink);
        }
        prev = next;
    }
}
void Mesh::beam(V3 a, V3 b, float width, float depth, Ink ink, float bevel) {
    TR prev = t;
    t = t * axisZ((a + b) * .5f, b - a);
    box({}, {width, depth, dist(a, b)}, ink, bevel);
    t = prev;
}
void Mesh::oval(V3 center, V3 radius, Ink ink, int sides, int rings, float low, float high) {
    float scale = 1 / tile(ink.mat);
    auto vertex = [&](float a, float b, V3 uvn) {
        V3 d{cosf(a) * cosf(b), sinf(a) * cosf(b), sinf(b)}, p = center + radius * d;
        V3 n = V3(d.x / radius.x, d.y / radius.y, d.z / radius.z).unit();
        emit(p, n, uv(p, uvn, scale), ink);
    };
    for (int j = 0; j < rings; j++)
        for (int i = 0; i < sides; i++) {
            float a = tau * i / sides, c = tau * (i + 1) / sides, b = mix(low, high, float(j) / rings),
                  d = mix(low, high, float(j + 1) / rings);
            V3 uvn{cosf((a + c) * .5f), sinf((a + c) * .5f), sinf((b + d) * .5f)};
            vertex(a, b, uvn);
            vertex(c, b, uvn);
            vertex(c, d, uvn);
            vertex(c, d, uvn);
            vertex(a, d, uvn);
            vertex(a, b, uvn);
        }
}

void Mesh::ring(V3 center, V3 axis, float outer, float inner, float length, Ink ink, int sides) {
    auto ax = axisZ(center, axis);
    V3 z = ax.z * (length * .5f), prev = ax.x;
    for (int i = 1; i <= sides; i++) {
        float f = tau * i / sides;
        V3 next = ax.x * cosf(f) + ax.y * sinf(f);
        V3 a = center + prev * outer, b = center + next * outer, c = center + next * inner,
           d = center + prev * inner;
        quad(a + z, b + z, c + z, d + z, ink);
        quad(d - z, c - z, b - z, a - z, ink);
        quad(a - z, b - z, b + z, a + z, ink);
        quad(c - z, d - z, d + z, c + z, ink);
        prev = next;
    }
}
void Mesh::text(V3 p, V3 r, V3 u, const std::string& msg, float h, Ink ink, int font, float spacing,
                float stretch) {
    V3 n = cross(r, u).unit();
    r = r * stretch;
    V3 q = p - r * (textWidth(font, msg, h, spacing * h) * .5f) + u * (h * .5f);
    ink.mat = ink.mat == Light ? LampLetter : Letter;
    for (char c : msg) {
        const auto& g = glyph(font, c);
        float k = h / g.cap;
        if (g.w > 0) {
            V3 a = q + r * (g.left * k) - u * (g.top * k), w = r * (g.w * k), v = u * (g.h * k);
            float x = g.x / 2048.f, y = g.y / 1024.f, x2 = (g.x + g.w) / 2048.f, y2 = (g.y + g.h) / 1024.f;
            emit(a, n, {x, y}, ink);
            emit(a - v, n, {x, y2}, ink);
            emit(a + w - v, n, {x2, y2}, ink);
            emit(a + w - v, n, {x2, y2}, ink);
            emit(a + w, n, {x2, y}, ink);
            emit(a, n, {x, y}, ink);
        }
        q += r * (g.advance * k + spacing * h);
    }
}
void Mesh::stripe(V3 p, V3 r, V3 u, Ink ink, int n) {
    for (int i = 0; i < n; i++) {
        V3 q = p + r * ((i - (n - 1) * .5f) / n), d = r * (.325f / n), s = u * .5f + r * .083f;
        quad(q - d - s, q + d - s, q + d + s, q - d + s, ink);
    }
}
void Mesh::profile(V3 p, const std::vector<V2>& yz, float width, Ink ink) {
    if (yz.size() < 3)
        return;
    V3 u = X * (width * .5f), center{};
    for (auto a : yz)
        center += V3{0, a.x, a.y};
    center = center / float(yz.size());
    V3 prev = {0, yz.back().x, yz.back().y};
    for (auto a : yz) {
        V3 next{0, a.x, a.y};
        tri(p + center + u, p + prev + u, p + next + u, ink, X);
        tri(p + center - u, p + prev - u, p + next - u, ink, -X);
        quad(p + prev + u, p + prev - u, p + next - u, p + next + u, ink, prev - center);
        prev = next;
    }
}
} // namespace dl
