#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <cstdio>
#include <vector>

namespace dl {
constexpr float pi = 3.14159265359f, tau = 2 * pi, deg = pi / 180;
template <class T> inline T clamp(T a, T lo, T hi) {
    return std::min(hi, std::max(lo, a));
}
template <class T> inline T mix(T a, T b, float t) {
    return a + (b - a) * t;
}
inline float sat(float a) {
    return clamp(a, 0.f, 1.f);
}
inline float sq(float a) {
    return a * a;
}
inline float ease(float t) {
    t = sat(t);
    return t * t * (3 - 2 * t);
}
inline float smooth(float a, float b, float t) {
    return ease((t - a) / (b - a));
}
inline float approach(float a, float b, float d) {
    return a + clamp(b - a, -d, d);
}
inline float response(float rate, float dt) {
    return 1 - std::exp(-rate * dt);
}
inline float periodic(float a, float length) {
    return a - length * std::floor(a / length);
}
inline float hypot2(float a, float b) {
    return std::sqrt(a * a + b * b);
}
inline float wrap(float a) {
    return a - std::floor((a + pi) / tau) * tau;
}
inline float turn(float a, float b, float s) {
    return a + clamp(wrap(b - a), -s, s);
}
struct V2 {
    float x = 0, y = 0;
    constexpr V2() = default;
    constexpr V2(float x_, float y_) : x(x_), y(y_) {}
    V2 operator+(V2 v) const { return {x + v.x, y + v.y}; }
    V2 operator-(V2 v) const { return {x - v.x, y - v.y}; }
    V2 operator-() const { return {-x, -y}; }
    V2 operator*(float f) const { return {x * f, y * f}; }
    V2 operator/(float f) const { return *this * (1.f / f); }
    V2& operator+=(V2 v) {
        x += v.x;
        y += v.y;
        return *this;
    }
    V2& operator-=(V2 v) {
        x -= v.x;
        y -= v.y;
        return *this;
    }
    float len2() const { return x * x + y * y; }
    float len() const { return std::sqrt(len2()); }
    V2 unit() const {
        float l = len();
        return l > .00001f ? *this / l : V2();
    }
    V2 perp() const { return {-y, x}; }
};
struct V3 {
    float x = 0, y = 0, z = 0;
    constexpr V3() = default;
    constexpr V3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    constexpr V3(V2 v, float z_) : x(v.x), y(v.y), z(z_) {}
    V2 xy() const { return {x, y}; }
    V3 operator+(V3 v) const { return {x + v.x, y + v.y, z + v.z}; }
    V3 operator-(V3 v) const { return {x - v.x, y - v.y, z - v.z}; }
    V3 operator-() const { return {-x, -y, -z}; }
    V3 operator*(float f) const { return {x * f, y * f, z * f}; }
    V3 operator/(float f) const { return *this * (1.f / f); }
    V3 operator*(V3 v) const { return {x * v.x, y * v.y, z * v.z}; }
    V3& operator+=(V3 v) {
        x += v.x;
        y += v.y;
        z += v.z;
        return *this;
    }
    V3& operator-=(V3 v) {
        x -= v.x;
        y -= v.y;
        z -= v.z;
        return *this;
    }
    V3& operator*=(float f) {
        x *= f;
        y *= f;
        z *= f;
        return *this;
    }
    float len2() const { return x * x + y * y + z * z; }
    float len() const { return std::sqrt(len2()); }
    V3 unit() const {
        float l = len();
        return l > .00001f ? *this / l : V3();
    }
    float at(int i) const { return i == 0 ? x : i == 1 ? y : z; }
    float& operator[](int i) { return i == 0 ? x : i == 1 ? y : z; }
};
constexpr V3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1}, white{1, 1, 1}, black{};
inline V3 operator*(float a, V3 v) {
    return v * a;
}
inline V2 operator*(float a, V2 v) {
    return v * a;
}
inline float dot(V2 a, V2 b) {
    return a.x * b.x + a.y * b.y;
}
inline float dot(V3 a, V3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline V3 cross(V3 a, V3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline V3 vmin(V3 a, V3 b) {
    return {std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)};
}
inline V3 vmax(V3 a, V3 b) {
    return {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)};
}
inline float dist(V3 a, V3 b) {
    return (a - b).len();
}
inline float flatDist(V3 a, V3 b) {
    return (a - b).xy().len();
}
inline V3 forward(float yaw, float pitch = 0) {
    return {sinf(yaw) * cosf(pitch), cosf(yaw) * cosf(pitch), sinf(pitch)};
}
inline V3 right(float yaw) {
    return {cosf(yaw), -sinf(yaw), 0};
}
inline float angle(V3 a) {
    return float(std::atan2(double(a.x), double(a.y)));
}
inline float elevation(V3 a) {
    return float(std::atan2(double(a.z), double(a.xy().len())));
}
constexpr V3 rgb(unsigned hex) {
    return {((hex >> 16) & 255) / 255.f, ((hex >> 8) & 255) / 255.f, (hex & 255) / 255.f};
}

struct Rand {
    uint32_t s = 6531;
    uint32_t bits() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return s;
    }
    float next() { return (bits() >> 8) * (1.f / 16777216); }
    float span(float a, float b) { return mix(a, b, next()); }
    int index(int count) { return int(bits() % unsigned(std::max(1, count))); }
    bool coin(float p = .5f) { return next() < p; }
    V3 direction() {
        float a = next() * tau, z = span(-1, 1), r = sqrtf(1 - z * z);
        return {r * cosf(a), r * sinf(a), z};
    }
};
template <typename... Args> std::string str(const char* fmt, Args... args) {
    char buf[512];
    std::snprintf(buf, sizeof buf, fmt, args...);
    return buf;
}

// Local +Y faces forward, +Z is up. TR composes parent and child poses.
struct TR {
    V3 x = X, y = Y, z = Z, p{};
    V3 vec(V3 v) const { return x * v.x + y * v.y + z * v.z; }
    V3 invVec(V3 v) const { return {dot(x, v), dot(y, v), dot(z, v)}; }
    V3 operator()(V3 v) const { return p + vec(v); }
    TR operator*(const TR& t) const { return {vec(t.x), vec(t.y), vec(t.z), (*this)(t.p)}; }
};
inline TR at(V3 p) {
    return {X, Y, Z, p};
}
inline TR rx(float a) {
    float c = cosf(a), s = sinf(a);
    return {X, {0, c, s}, {0, -s, c}, {}};
}
inline TR ry(float a) {
    float c = cosf(a), s = sinf(a);
    return {{c, 0, -s}, Y, {s, 0, c}, {}};
}
inline TR rz(float a) {
    float c = cosf(a), s = sinf(a);
    return {{c, s, 0}, {-s, c, 0}, Z, {}};
}
inline TR face(V3 p, float yaw, float pitch = 0, float roll = 0) {
    return at(p) * rz(-yaw) * rx(pitch) * ry(roll);
}
inline TR axisZ(V3 p, V3 dir) {
    V3 z = dir.unit(), x = cross(fabsf(z.y) < .94f ? Y : X, z).unit();
    return {x, cross(z, x), z, p};
}

struct M4 {
    float a[16]{};
    M4 operator*(const M4& r) const {
        M4 out;
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++)
                for (int k = 0; k < 4; k++)
                    out.a[4 * i + j] += a[4 * k + j] * r.a[4 * i + k];
        return out;
    }
    static M4 model(TR t) {
        return {
            {t.x.x, t.x.y, t.x.z, 0, t.y.x, t.y.y, t.y.z, 0, t.z.x, t.z.y, t.z.z, 0, t.p.x, t.p.y, t.p.z, 1}};
    }
    static M4 view(TR t) {
        return {{t.x.x, t.z.x, -t.y.x, 0, t.x.y, t.z.y, -t.y.y, 0, t.x.z, t.z.z, -t.y.z, 0, -dot(t.p, t.x),
                 -dot(t.p, t.z), dot(t.p, t.y), 1}};
    }
    static M4 perspective(float fov, float aspect, float n, float f) {
        float d = 1 / tanf(fov / 2);
        return {{d / aspect, 0, 0, 0, 0, d, 0, 0, 0, 0, (f + n) / (n - f), -1, 0, 0, 2 * f * n / (n - f), 0}};
    }
    static M4 ortho(float w, float h, float n, float f) {
        return {{2 / w, 0, 0, 0, 0, 2 / h, 0, 0, 0, 0, -2 / (f - n), 0, 0, 0, -(f + n) / (f - n), 1}};
    }
};
struct Box {
    V3 lo, hi;
    static Box from(V3 center, V3 size) { return {center - size * .5f, center + size * .5f}; }
    V3 mid() const { return (lo + hi) * .5f; }
    V3 size() const { return hi - lo; }
    bool nearXY(V3 p, float r) const {
        return p.x >= lo.x - r && p.x <= hi.x + r && p.y >= lo.y - r && p.y <= hi.y + r;
    }
    float ray(V3 o, V3 d, float limit, V3* normal = nullptr) const {
        float tmin = 0, tmax = limit;
        int axis = -1;
        for (int i = 0; i < 3; i++) {
            float e = d.at(i), v = o.at(i), l = lo.at(i), h = hi.at(i);
            if (fabsf(e) < 1e-7f) {
                if (v < l || v > h)
                    return limit;
                continue;
            }
            float a = (l - v) / e, b = (h - v) / e;
            if (a > b)
                std::swap(a, b);
            if (a > tmin) {
                tmin = a;
                axis = i;
            }
            tmax = std::min(tmax, b);
            if (tmin > tmax)
                return limit;
        }
        if (normal && axis >= 0) {
            *normal = {};
            (*normal)[axis] = d.at(axis) < 0 ? 1.f : -1.f;
        }
        return tmin;
    }
};
inline float raySphere(V3 o, V3 d, V3 p, float radius) {
    V3 v = o - p;
    float b = dot(v, d), h = b * b - v.len2() + radius * radius;
    if (h < 0 || b > 0)
        return 1e5f;
    return std::max(0.f, -b - sqrtf(h));
}

struct Glyph {
    int16_t x, y, w, h, left, top, advance, cap;
};
enum Font { Display, Bold, Body, Mono };
extern "C" const uint8_t menu_begin[], menu_end[], type_begin[], type_end[], notices_begin[];
inline const Glyph& glyph(int font, char c) {
    return reinterpret_cast<const Glyph*>(type_begin)[font * 96 + clamp(int(c) - 32, 0, 94)];
}
inline float textWidth(int font, const std::string& text, float h, float tracking = 0) {
    float w = 0;
    for (char c : text) {
        auto& g = glyph(font, c);
        w += h * g.advance / g.cap + tracking;
    }
    return std::max(0.f, w - tracking);
}
} // namespace dl
