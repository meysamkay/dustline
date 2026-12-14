#include "models.hpp"
namespace dl {
namespace {
constexpr Ink casing{0x343d43, Iron}, shell{0x51585a, Iron}, dark{0x1a2025, Paint}, blackSteel{0x212830, Iron},
    titanium{0x949a98, Iron}, grip{0x22262a, Rubber}, dune{0xa38966, Paint}, ember{0xf27b25, Paint},
    glow{0xf46924, Light}, stencil{0xc6c7b8, Paint}, cloth{0x37332d, Cloth}, gloves{0x25292b, Cloth},
    palm{0x151c20, Rubber}, sleeve{0x857459, Camo};
constexpr float tips[] = {.668f, .657f, .819f};
constexpr float gripY[] = {.31f, .293f, .357f};
constexpr float opticHeight[] = {.151f, .111f, .157f};

void rivet(Mesh& m, V3 p, V3 dir, float r = .0053f) {
    m.rod(p, p + dir * .003f, r, blackSteel, 10);
    m.rod(p + dir * .003f, p + dir * .0034f, r * .48f, shell, 6);
}
void band(Mesh& m, float y, float z, float width, float length, float height, Ink c) {
    m.box({0, y, z}, {width, length, height}, c, .005f);
}
void sight(Mesh& m, float center, Ink frame) {
    float z = center;
    // Octagonal hood. The sight picture is left open for the centered aiming reticle.
    auto hood = [&](float y, float w, float h, float thick, float deep, Ink shade) {
        auto pts = [&](float width, float height, int i) {
            float x[] = {-width, -width * .63f, width * .63f,   width,
                         width,  width * .705f, -width * .705f, -width};
            float zz[] = {height * .58f,   height,  height,  height * .58f,
                          -height * .692f, -height, -height, -height * .692f};
            return V3{x[i], y, z + zz[i]};
        };
        for (int i = 0; i < 8; i++) {
            int j = (i + 1) % 8;
            V3 a = pts(w, h, i), b = pts(w, h, j), c = pts(w - thick, h - thick, j),
               d = pts(w - thick, h - thick, i), v = Y * deep;
            m.quad(a, b, c, d, shade, -Y);
            m.quad(a + v, b + v, c + v, d + v, shade, Y);
            m.quad(a, b, b + v, a + v, shade, (a + b) * .5f - V3{0, y, z});
            m.quad(d, c, c + v, d + v, blackSteel, V3{0, y, z} - (d + c) * .5f);
        }
    };
    hood(-.019f, .053f, .05f, .0095f, .058f, frame);
    hood(-.022f, .051f, .048f, .0045f, .005f, blackSteel);
    hood(.037f, .0515f, .049f, .01f, .005f, blackSteel);
    m.box({0, .018f, .088f}, {.099f, .147f, .039f}, blackSteel, .009f);
    m.box({0, .009f, .091f}, {.11f, .115f, .019f}, casing, .006f);
    m.box({0, -.053f, .092f}, {.082f, .027f, .03f}, frame, .005f);
    m.box({0, -.067f, .091f}, {.066f, .003f, .016f}, dark, .001f);
    for (float i : {-1.f, 1.f}) {
        m.rod({i * .043f, .004f, .113f}, {i * .061f, .004f, .113f}, .013f, grip, 14);
        m.rod({i * .061f, .004f, .113f}, {i * .063f, .004f, .113f}, .008f, titanium, 12);
        rivet(m, {i * .052f, .028f, .088f}, X * i);
        m.box({i * .043f, -.023f, z + .013f}, {.004f, .004f, .005f}, stencil);
    }
    m.stripe({0, -.069f, .091f}, X * .026f, Z * .008f, glow);
}
void scope(Mesh& m, float z) {
    for (float y : {-.011f, .152f}) {
        m.box({0, y, .098f}, {.062f, .048f, .045f}, blackSteel, .006f);
        m.ring({0, y, z}, Y, .049f, .037f, .029f, blackSteel, 20);
    }
    V3 o{0, 0, z};
    m.rod(o - Y * .074f, o + Y * .21f, .041f, casing, 22);
    m.rod(o + Y * .193f, o + Y * .29f, .041f, casing, 22, .067f);
    m.rod(o + Y * .284f, o + Y * .346f, .065f, grip, 22);
    m.rod(o - Y * .068f, o - Y * .112f, .048f, blackSteel, 22, .061f);
    m.rod(o - Y * .109f, o - Y * .152f, .061f, grip, 22);
    m.rod(o - Y * .15f, o - Y * .153f, .0525f, {0x294551, Glass}, 28);
    m.ring(o - Y * .151f, Y, .064f, .051f, .028f, blackSteel, 28);
    for (int i = 0; i < 5; i++) {
        m.ring(o - Y * (.112f + i * .007f), Y, .064f, .06f, .003f, i == 1 ? ember : shell, 24);
    }
    m.rod(o + Y * .056f + Z * .026f, o + Y * .056f + Z * .069f, .022f, grip, 18);
    for (int i = 0; i < 3; i++)
        m.ring(o + Y * .056f + Z * (.049f + i * .007f), Z, .023f, .019f, .003f, shell);
    m.rod(o + Y * .06f + X * .025f, o + Y * .06f + X * .073f, .026f, grip, 16);
    m.ring(o + Y * .06f + X * .066f, X, .027f, .023f, .004f, ember, 16);
    m.rod(o + Y * .06f - X * .03f, o + Y * .06f - X * .067f, .026f, casing, 16);
    m.rod(o + Y * .06f - X * .068f, o + Y * .06f - X * .07f, .017f, blackSteel, 16);
}
void supportHand(Mesh& m, float y) {
    // The palm and curved fingertips wrap around the lower shroud.
    V3 center{-.064f, y, -.052f};
    m.oval(center, {.067f, .081f, .058f}, gloves, 14, 7);
    m.oval(center + V3{-.029f, -.02f, -.006f}, {.046f, .066f, .06f}, palm, 12, 7);
    m.oval(center + V3{-.031f, -.031f, .011f}, {.043f, .05f, .044f}, cloth, 12, 6);
    for (int i = 0; i < 4; i++) {
        float yy = y + .052f - .029f * i;
        V3 a{-.062f, yy, -.071f}, b{.001f, yy, -.091f}, d{.051f, yy, -.067f}, e{.059f, yy, -.035f + .004f * i};
        m.rod(a, b, .018f, gloves, 9, .016f);
        m.rod(b, d, .016f, gloves, 9, .015f);
        m.rod(d, e, .015f, palm, 8, .012f);
        m.oval(e, {.012f, .012f, .014f}, palm, 8, 5);
        m.oval(a + V3{-.039f, 0, -.006f}, {.031f, .016f, .023f}, grip, 9, 5);
    }
    V3 a{-.104f, y - .048f, -.048f}, b{-.097f, y - .012f, .011f}, q{-.071f, y + .053f, .018f};
    m.rod(a, b, .03f, gloves, 11, .024f);
    m.rod(b, q, .024f, gloves, 10, .018f);
    m.oval(q, {.019f, .023f, .018f}, palm, 11, 6);
    m.oval(b, {.025f, .027f, .024f}, grip, 12, 6);
    m.rod(mix(b, q, .56f), mix(b, q, .65f), .0213f, palm, 10);
    m.stripe({-.138f, y - .04f, -.053f}, Y * (-.032f), Z * .014f, dune);
}
void arm(Mesh& m, V3 wrist, V3 elbow) {
    TR hold = m.t;
    m.t = m.t * axisZ(wrist, elbow - wrist);
    float length = dist(elbow, wrist);
    m.rod(Z * (-.013f), Z * .156f, .052f, gloves, 14, .069f);
    m.rod(Z * .077f, Z * length, .072f, sleeve, 15, .107f);
    for (int i = 0; i < 7; i++) {
        float f = i * .131f, o = .108f + f * (length - .11f), r = .077f + .032f * f;
        m.rod(Z * o, Z * (o + .029f), r, sleeve.shade(.77f + .08f * cosf(i * 7)), 14, r * .968f);
    }
    m.rod(Z * .04f, Z * .096f, .069f, palm, 16, .072f);
    m.rod(Z * .054f, Z * .079f, .074f, cloth, 16);
    m.box({-.058f, .016f, .067f}, {.037f, .067f, .048f}, grip, .007f);
    m.t = hold;
}
void flare(Mesh& m, V3 o, float strength) {
    for (int i = 0; i < 9; i++) {
        float a = .1f + i * 2.4f;
        V3 n = X * cosf(a) + Z * sinf(a), u = cross(n, Y) * .017f;
        V3 tip = o + (n * (.097f + .04f * sinf(56 * i)) + Y * (i % 2 == 0 ? .215f : .074f)) * strength;
        m.tri(o - u, o + u, tip, {V3{3.6f, 1.79f, .44f} * strength, Light});
    }
    m.oval(o + Y * .015f, {.049f, .173f, .053f}, {V3{3.44f, 2.5f, 1.26f} * strength, Light}, 7, 4);
}
} // namespace
void Models::buildGuns() {
    for (int i = 0; i < WeaponCount; i++) {
        Mesh& m = gun[i];
        auto& magazine = cell[i];
        Ink trim = i == Kestrel ? dune : i == Ember ? Ink(0xa54024, Paint) : Ink(0x78806d, Paint);
        float end = tips[i], gripDepth = gripY[i];
        // Deliberately fictional silhouettes and industrial markings.
        m.profile({},
                  {{-.26f, .004f},
                   {-.198f, .047f},
                   {-.088f, .051f},
                   {-.074f, -.044f},
                   {-.199f, -.061f},
                   {-.26f, -.11f}},
                  .081f, grip);
        m.box({0, -.149f, .034f}, {.085f, .136f, .049f}, blackSteel, .012f);
        m.box({0, -.151f, .055f}, {.081f, .102f, .019f}, grip, .008f);
        m.profile({},
                  {{-.101f, -.017f},
                   {-.09f, .032f},
                   {.181f, .029f},
                   {.173f, -.068f},
                   {.089f, -.083f},
                   {.016f, -.031f}},
                  .08f, blackSteel);
        m.profile({}, {{-.079f, -.021f}, {-.018f, -.027f}, {-.051f, -.159f}, {-.108f, -.141f}}, .053f, grip);
        band(m, .052f, .03f, .098f, .326f, .073f, i == Vantage ? trim : casing);
        band(m, .047f, .063f, .073f, .339f, .014f, blackSteel);
        band(m, -.11f, .021f, .09f, .015f, .063f, blackSteel);
        m.box({0, -.12f, .028f}, {.06f, .007f, .022f}, shell, .004f);
        for (int k = 0; k < 5; k++)
            m.box({-.02f + k * .01f, -.125f, .028f}, {.004f, .005f, .017f}, dark);
        band(m, .115f, -.04f, .094f, .125f, .076f, trim);
        band(m, .115f, -.075f, .093f, .117f, .016f, blackSteel);
        // Energy cell with longitudinal ribs.
        magazine.profile({}, {{.07f, -.055f}, {.158f, -.055f}, {.185f, -.226f}, {.096f, -.236f}}, .061f,
                         casing);
        magazine.box({0, .14f, -.228f}, {.071f, .102f, .027f}, grip, .005f);
        for (float j : {-1.f, 1.f}) {
            for (int k = 0; k < 3; k++)
                magazine.beam({j * .03f, .086f + k * .026f, -.09f}, {j * .03f, .104f + k * .026f, -.212f},
                              .009f, .007f, blackSteel);
            magazine.box({j * .029f, .144f, -.211f}, {.007f, .085f, .012f}, ember);
        }
        m.rod({0, .14f, .012f}, {0, end - .038f, .012f}, i == Ember ? .037f : .023f, blackSteel, 16);
        if (i == Ember) {
            m.rod({0, .16f, -.043f}, {0, end - .06f, -.043f}, .026f, shell, 14);
            m.box({0, .337f, -.008f}, {.118f, .292f, .127f}, trim, .024f);
            for (int k = 0; k < 12; k++)
                band(m, .223f + .018f * k, -.018f, .124f, .011f, .11f, blackSteel);
        } else {
            float s = i == Vantage ? .082f : 0;
            band(m, .344f + s * .5f, .006f, .106f, .292f + s, .113f, i == Vantage ? casing : trim);
            band(m, .465f + s, .009f, .116f, .036f, .119f, blackSteel);
            band(m, .386f + s * .5f, .056f, .077f, .306f + s, .013f, casing);
            m.rod({0, .46f + s, .012f}, {0, end - .077f, .012f}, .03f, casing, 14);
            for (float side : {-1.f, 1.f}) {
                for (int k = 0; k < (i == Vantage ? 9 : 7); k++) {
                    float y = .238f + k * .033f;
                    m.box({side * .053f, y, .028f}, {.005f, .024f, .025f}, dark, .002f);
                    m.box({side * .053f, y, -.019f}, {.005f, .023f, .014f}, blackSteel);
                }
                m.box({side * .055f, .312f, -.003f}, {.007f, .168f, .017f}, casing);
            }
        }
        float tipWidth = i == Vantage ? .033f : i == Ember ? .043f : .029f;
        m.rod({0, end - .117f, .012f}, {0, end, .012f}, tipWidth, grip, 16);
        for (int k = 0; k < 4; k++)
            m.ring({0, end - .02f - k * .022f, .012f}, Y, tipWidth + .003f, tipWidth - .002f, .01f,
                   k == 3 ? trim : casing, 14);
        int n = i == Ember ? 19 : i == Vantage ? 34 : 30;
        for (int k = 0; k < n; k++) {
            float y = -.091f + k * .0198f;
            m.box({0, y, .069f}, {.049f, .012f, .012f}, k % 7 == 0 ? shell : casing, .0019f);
        }
        for (float side : {-1.f, 1.f}) {
            m.box({side * .05f, -.007f, .028f}, {.006f, .141f, .029f}, dark, .002f);
            m.box({side * .054f, -.012f, .03f}, {.003f, .074f, .022f}, casing, .001f);
            m.box({side * .052f, .126f, .019f}, {.007f, .139f, .062f}, casing, .003f);
            m.text({side * .056f, .128f, .027f}, Y * side, Z, guns[i].name, .014f, stencil, Display, .045f);
            m.stripe({side * .057f, .161f, .004f}, Y * side * .036f, Z * .013f, ember);
            m.box({side * .055f, .107f, .003f}, {.003f, .057f, .005f}, trim);
            m.box({side * .046f, -.061f, -.016f}, {.019f, .05f, .018f}, titanium, .004f);
            for (float y : {-.084f, .049f, .188f})
                rivet(m, {side * .054f, y, .044f}, X * side);
            m.box({side * .048f, .127f, -.045f}, {.005f, .073f, .029f}, blackSteel, .002f);
            m.text({side * .052f, .127f, -.045f}, Y * side, Z, "DL-07", .012f, stencil, Mono, .08f);
            m.box({side * .042f, -.105f, .053f}, {.018f, .043f, .016f}, shell, .002f);
        }
        if (i == Kestrel)
            sight(m, opticHeight[i], casing);
        if (i == Vantage)
            scope(m, opticHeight[i]);
        if (i == Ember) {
            for (float j : {-1.f, 1.f}) {
                m.box({j * .031f, -.041f, .092f}, {.016f, .048f, .04f}, blackSteel, .004f);
                m.box({j * .031f, -.066f, .102f}, {.008f, .004f, .008f}, glow);
            }
            m.box({0, .47f, .085f}, {.01f, .041f, .047f}, blackSteel, .003f);
            m.box({0, .448f, .106f}, {.009f, .009f, .008f}, glow);
        }
        supportHand(glove[i], gripDepth);
    }
    grenade.oval({}, {.092f, .092f, .118f}, casing, 10, 6);
    grenade.ring({}, Z, .101f, .083f, .044f, glow, 12);
    grenade.rod(Z * .082f, Z * .146f, .048f, grip, 8);
    caseMesh.rod({}, Y * .052f, .008f, {0xd19749, Iron}, 7);
}
void Models::hands(Frame& f, const HandPose& a) const {
    int w = a.weapon;
    float ads = ease(a.ads), hip = 1 - ads;
    float cycle = sinf(a.stride) * a.speed, step = cosf(a.stride * 2) * a.speed;
    float reload = smooth(0, .23f, a.reload) * (1 - smooth(.654f, 1, a.reload));
    float tossing = sinf(a.toss * pi), swapping = a.switching;
    float motion = (.16f + .84f * hip), sprint = ease(a.sprint);
    float side = .149f + .011f * cycle + .0024f * sinf(a.clock * 1.4f);
    V3 pos{hip * side, .431f + .016f * cycle * motion, -.221f + .008f * step + .0035f * sinf(a.clock * 2.5f)};
    pos.z = mix(pos.z, -opticHeight[w], ads);
    pos.y -= .043f * ads;
    pos.x += a.swayX * motion;
    pos.z += a.swayY * motion;
    pos += V3{.033f, -.026f, -.178f} * swapping + V3{.033f, .013f, -.111f} * tossing;
    pos += V3{.009f, .037f, .02f} * reload + V3{-.01f, -.041f, -.088f} * sprint;
    pos.z -= a.mantle * .135f;
    pos.y -= a.kick * .061f;
    pos.z += a.kick * .018f + a.landing * .37f;
    float tilt = -hip * .025f + a.tilt * .12f + .012f * motion * cycle + reload * .96f - sprint * .693f;
    float yaw = -.149f * hip + a.swayX * .92f * motion - sprint * .86f - .378f * reload;
    float pitch = .061f * hip + a.kick * .125f + a.swayY * .68f * motion + .233f * reload +
                  (.15f + .11f * step) * sprint - .416f * swapping;
    TR pose = face(pos, yaw, pitch, tilt);
    f.handFov = mix(57.f, 49.f, ads) * deg;
    if (w == Vantage && ads > .85f)
        return;
    f.hand.add(gun[w], pose);
    float remove = smooth(.16f, .391f, a.reload) * (1 - smooth(.445f, .69f, a.reload));
    f.hand.add(cell[w], pose * at({.003f, -.029f * remove, -.34f * remove}));
    float release = smooth(.03f, .29f, a.reload) * (1 - smooth(.71f, .97f, a.reload));
    TR left = pose * at({-.019f * release - .14f * tossing, -.227f * release - .16f * tossing,
                         -(.137f + .282f * remove) * release - .17f * tossing});
    f.hand.add(glove[w], left);
    V3 wrist = left({-.106f, gripY[w] - .074f, -.084f});
    arm(f.handFx, wrist, {-.23f, .16f, -.313f - .1f * release});
    V3 rightPalm = pose({.044f, -.081f, -.088f});
    f.handFx.oval(rightPalm, {.066f, .074f, .073f}, gloves, 12, 7);
    arm(f.handFx, rightPalm, {.227f, .028f, -.366f});
    if (a.flash > 0)
        flare(f.handFx, pose({0, tips[w], .012f}), a.flash);
}
} // namespace dl
