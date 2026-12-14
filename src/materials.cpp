#include "graphics.hpp"

namespace dl {
namespace {
uint32_t hash2(int x, int y) {
    uint32_t n = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + 37932677u;
    n = (n ^ (n >> 13)) * 1274126177u;
    return n ^ (n >> 16);
}
float noise2(float x, float y, int period) {
    x *= period;
    y *= period;
    int i = int(floorf(x)), j = int(floorf(y));
    float a = ease(x - i), b = ease(y - j);
    auto n = [&](int xx, int yy) {
        return (hash2((xx + period * 16) % period, (yy + period * 16) % period) >> 8) / 16777216.f;
    };
    return mix(mix(n(i, j), n(i + 1, j), a), mix(n(i, j + 1), n(i + 1, j + 1), a), b);
}
float repeat(float v) {
    return v - floorf(v);
}
float edge(float x) {
    return std::abs(repeat(x + .5f) - .5f);
}
float lines(float t, float d, float feather = .005f) {
    return 1 - smooth(d, d + feather, edge(t));
}
constexpr int N = 256;
uint8_t pack(float f) {
    return uint8_t(sat(f) * 255 + .5f);
}
// R carries albedo variation, GB the tangent-space slope and A the material's sheen.
void layer(int mat, std::vector<uint8_t>& out) {
    std::vector<float> heights(N * N);
    for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
            int idx = y * N + x;
            float u = (x + .5f) / N, v = (y + .5f) / N, g = (hash2(x, y) >> 8) / 16777216.f - .5f;
            float a = noise2(u, v, 4), b = noise2(u, v, 12), d = noise2(u, v, 40), e = noise2(u, v, 110);
            float grain = (a - .5f) + .53f * (b - .5f) + .32f * (d - .5f) + .29f * (e - .5f) + g * .34f;
            float albedo = 1, relief = 0, sheen = .025f;
            switch (mat) {
                case Sand: {
                    float rip = sinf(tau * (v * 16 + 2 * a + .6f * b + u * 4));
                    float peb = smooth(.77, .92, e + g * .17f);
                    albedo = .98f + .145f * grain + .045f * rip + .12f * g - .25f * peb;
                    relief = .45f * grain + .19f * rip + .2f * g + .9f * peb;
                    sheen = .032f;
                    break;
                }
                case Stucco: {
                    float rough = d * .27f + .92f * e + g * .6f, pits = smooth(.85, 1.2, rough);
                    albedo = .98f + .14f * grain - .18f * pits + .085f * g;
                    relief = rough * .4f - pits * .47f;
                    break;
                }
                case Concrete: {
                    float joint = lines(u, .002f) + lines(v * 2, .004f, .009f);
                    float hole = 1 - smooth(.018f, .034f, hypot2(edge(u * 2 + .5f), edge(v * 4 + .5f) * .5f));
                    float rain = noise2(u, v / 8, 64);
                    albedo = .955f + .21f * grain + .065f * rain - .26f * joint - .48f * hole + .09f * g;
                    relief = .3f * grain + .11f * g - .74f * joint - .9f * hole;
                    sheen = .052f;
                    break;
                }
                case Paint:
                case Iron: {
                    float cut = lines(u * .0f + v * 7, .015f) * smooth(.56, .8, d);
                    float chip = smooth(.815f, .93f, e * .4f + d * .28f + b * .32f + .32f * g);
                    albedo = 1 + .11f * grain + .052f * g - .27f * chip - .14f * cut;
                    relief = .16f * grain + .07f * g - .28f * chip - .17f * cut;
                    sheen = (mat == Iron ? .37f : .135f) + .05f * grain;
                    break;
                }
                case Plank: {
                    float ring = .5f + .5f * cosf(112 * (v + .046f * a + .013f * d)),
                          gap = lines(v * 6, .018f, .019f);
                    float nail = (1 - smooth(.008f, .015f, hypot2(edge(u + .08f), edge(v * 6 + .5f) / 6)));
                    albedo = .925f + .25f * grain - .37f * gap + .118f * ring - .48f * nail;
                    relief = .28f * grain + .21f * ring - .91f * gap - nail;
                    break;
                }
                case Rubber: {
                    float dotPattern = lines((u + v) * 28, .25f, .15f) * lines((u - v) * 28, .25f, .15f);
                    albedo = .92f + .11f * dotPattern + .07f * grain;
                    relief = .19f * dotPattern + .08f * g;
                    sheen = .087f;
                    break;
                }
                case Cloth:
                case Camo: {
                    float woven = cosf(40 * tau * v) * cosf(40 * tau * u);
                    float camo = mat == Camo ? ((a * .5f + b * .35f + d * .15f > .58f ? -.2f : .04f) +
                                                (b * .5f + d * .5f < .33f ? -.37f : 0))
                                             : 0;
                    albedo = 1 + grain * .115f + woven * .083f + g * .08f + camo;
                    relief = woven * .15f + .23f * g + grain * .31f;
                    break;
                }
                case Road: {
                    float t =
                        lines(u + a * .32f + b * .11f + d * .04f + g * .015f, .002f) * smooth(.23, .58, b);
                    albedo = .97f + grain * .16f + g * .24f + .26f * smooth(.75, .92, e) - .4f * t;
                    relief = .32f * grain + .52f * g - .87f * t;
                    sheen = .052f;
                    break;
                }
                case Rock: {
                    float layerV = v * 9 + a * .43f + b * .16f + d * .07f;
                    float strata = lines(layerV, .024f, .11f);
                    albedo = .99f + grain * .25f + g * .07f - .16f * strata + .038f * cosf(layerV * tau);
                    relief = grain * .83f - .69f * strata + .32f * sinf(layerV * tau);
                    break;
                }
                case Grate: {
                    float f = std::max(lines(u * 15, .094f, .06f), lines(v * 5, .042f, .02f));
                    albedo = .27f + .75f * f + g * .04f;
                    relief = .35f * f;
                    sheen = .23f;
                    break;
                }
                case Glass:
                    albedo = .99f + .04f * grain;
                    relief = .018f * grain;
                    sheen = .66f;
                    break;
                case Rib: {
                    float seam = lines(u * 4, .13f, .12f);
                    albedo = 1 + .12f * grain - .16f * seam;
                    relief = -1.7f * seam + .1f * grain;
                    sheen = .17f;
                    break;
                }
                default: break;
            }
            heights[idx] = relief;
            out[idx * 4] = pack(albedo * .66f);
            out[idx * 4 + 3] = pack(sheen);
        }
    auto height = [&](int x, int y) { return heights[(y & (N - 1)) * N + (x & (N - 1))]; };
    for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
            int i = (y * N + x) * 4;
            out[i + 1] = pack(.5f + .38f * (height(x - 1, y) - height(x + 1, y)));
            out[i + 2] = pack(.5f + .38f * (height(x, y - 1) - height(x, y + 1)));
        }
}
} // namespace
void Renderer::materials() {
    glGenTextures(1, &textures);
    glBindTexture(GL_TEXTURE_2D_ARRAY, textures);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, N, N, TileCount, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    std::vector<uint8_t> bytes(4 * N * N);
    for (int i = 0; i < TileCount; i++) {
        layer(i, bytes);
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, i, N, N, 1, GL_RGBA, GL_UNSIGNED_BYTE, bytes.data());
    }
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_LOD_BIAS, -.38f);
    if (SDL_GL_ExtensionSupported("GL_EXT_texture_filter_anisotropic")) {
        GLfloat aniso = 1;
        glGetFloatv(0x84ff, &aniso);
        glTexParameterf(GL_TEXTURE_2D_ARRAY, 0x84fe, std::min(aniso, 8.f));
    }
    glGenTextures(1, &occlusion);
    bakeAO({});
}
void Renderer::bakeAO(const std::vector<Box>& solids) {
    constexpr int w0 = 800, h0 = 1600;
    std::vector<uint8_t> tex(w0 * h0, 255);
    for (auto& box : solids) {
        if (box.lo.z > .5f || box.hi.z <= .1f)
            continue;
        int x0 = std::max(0, int((box.lo.x + 40) * 10) - 24), x1 = std::min(w0, int((box.hi.x + 40) * 10) + 24);
        int y0 = std::max(0, int((box.lo.y + 5) * 10) - 24), y1 = std::min(h0, int((box.hi.y + 5) * 10) + 24);
        for (int j = y0; j < y1; j++)
            for (int i = x0; i < x1; i++) {
                float x = (i + .5f) * .1f - 40, y = (j + .5f) * .1f - 5;
                float d = hypot2(x - clamp(x, box.lo.x, box.hi.x), y - clamp(y, box.lo.y, box.hi.y));
                float ao = 1 - .34f * expf(-d * 4.8f) - .16f * sat(box.hi.z * .45f) * expf(-d * 1.2f);
                auto& v = tex[j * w0 + i];
                v = std::min(v, pack(ao));
            }
    }
    glBindTexture(GL_TEXTURE_2D, occlusion);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, w0, h0, 0, GL_RED, GL_UNSIGNED_BYTE, tex.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}
} // namespace dl
