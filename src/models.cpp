#include "models.hpp"
namespace dl {
namespace {
constexpr Ink armor{0x343e44, Paint}, pad{0x292f32, Rubber}, steel{0x444d52, Iron}, dark{0x161c22, Cloth},
    webbing{0x484a3e, Cloth}, silver{0x858885, Iron}, charcoal{0x242a2e, Iron}, orange{0xee722a, Paint},
    ice{0x62e2f6, Light}, red{0xff3020, Light};
}
void Uniform::build(int team) {
    Ink fabric = team ? Ink(0x8d8066, Camo) : Ink(0x4d6c71, Camo);
    Ink marking = team ? Ink(0xd6361b, Paint) : Ink(0x32a7c0, Paint);
    Ink lamp = team ? red : ice;
    // Body coordinates use the pelvis as the origin.
    auto& m = torso;
    m.oval({0, 0, .024f}, {.215f, .145f, .161f}, fabric, 10, 5);
    m.rod({0, 0, .064f}, {0, .016f, .456f}, .174f, fabric, 11, .213f);
    m.box({0, .032f, .305f}, {.438f, .327f, .438f}, armor, .073f);
    m.box({0, -.159f, .316f}, {.379f, .135f, .478f}, webbing, .049f);
    m.box({0, -.236f, .387f}, {.295f, .077f, .178f}, pad, .022f);
    m.box({0, -.266f, .406f}, {.23f, .034f, .038f}, marking);
    m.box({0, -.283f, .406f}, {.122f, .011f, .016f}, lamp);
    m.box({0, -.236f, .175f}, {.301f, .072f, .167f}, fabric, .019f);
    m.box({0, .191f, .411f}, {.331f, .049f, .133f}, pad, .025f);
    m.stripe({0, .216f, .418f}, -X * .139f, Z * .057f, marking);
    for (float j : {-1.f, 1.f}) {
        m.box({.154f * j, .016f, .474f}, {.081f, .332f, .122f}, pad, .02f);
        m.box({.148f * j, .181f, .425f}, {.063f, .051f, .167f}, webbing, .009f);
        m.oval({.237f * j, .043f, .432f}, {.123f, .135f, .144f}, fabric, 9, 5);
        m.box({.274f * j, .039f, .464f}, {.157f, .227f, .149f}, armor, .037f);
        m.box({.281f * j, .061f, .446f}, {.155f, .221f, .062f}, marking, .013f);
        m.box({.287f * j, .169f, .451f}, {.091f, .016f, .031f}, lamp);
        m.box({.216f * j, .021f, .071f}, {.083f, .151f, .139f}, webbing, .015f);
        m.box({.19f * j, -.209f, .302f}, {.063f, .073f, .322f}, dark, .012f);
    }
    m.rod({-.185f, -.207f, .433f}, {-.197f, -.21f, .862f}, .009f, steel, 5);
    for (int i = 0; i < 4; i++) {
        float x = (i - 1.5f) * .096f;
        m.box({x, .189f, .224f}, {.09f, .091f, .19f}, i % 2 ? webbing : fabric, .011f);
        m.box({x, .201f, .28f}, {.093f, .091f, .053f}, pad);
    }
    m.box({0, 0, .073f}, {.441f, .336f, .092f}, pad, .026f);
    m.box({0, .168f, .073f}, {.097f, .027f, .071f}, steel, .006f);
    m.oval({0, .028f, .544f}, {.201f, .178f, .094f}, team ? Ink(0x6f4737, Cloth) : fabric, 12, 5);
    m.oval({0, .034f, .586f}, {.175f, .152f, .081f}, webbing, 12, 4);
    // Head and helmet, raised edge, plates, headset, wraparound luminous face shield.
    head.oval({0, .015f, 0}, {.144f, .148f, .186f}, dark, 12, 8);
    head.oval({0, 0, .078f}, {.18f, .19f, .148f}, armor, 12, 6, -.25f, pi * .5f);
    head.ring({0, .006f, .063f}, Z, .184f, .158f, .044f, steel, 14);
    head.box({0, .129f, .022f}, {.274f, .113f, .119f}, pad, .038f);
    head.box({0, .166f, .031f}, {.254f, .051f, .074f}, marking, .021f);
    head.box({0, .194f, .032f}, {.209f, .021f, .047f}, lamp, .009f);
    head.box({0, .167f, .118f}, {.081f, .033f, .076f}, charcoal, .014f);
    head.box({0, .164f, -.062f}, {.107f, .035f, .069f}, armor, .014f);
    for (int i = -1; i <= 1; i++)
        head.box({0, .182f, -.061f + i * .013f}, {.073f, .01f, .006f}, dark);
    for (float s : {-1.f, 1.f}) {
        head.rod({s * .139f, .018f, 0}, {s * .181f, .018f, 0}, .069f, pad, 9);
        head.rod({s * .176f, .018f, 0}, {s * .192f, .018f, 0}, .047f, steel, 9);
        head.box({s * .149f, -.024f, .105f}, {.049f, .175f, .048f}, webbing, .008f);
    }
    head.box({0, -.175f, .094f}, {.109f, .049f, .057f}, charcoal, .008f);
    head.box({0, -.201f, .1f}, {.077f, .008f, .022f}, lamp);
    // Separate upper and lower legs allow a planted foot through a full walk cycle.
    upper.rod({0, 0, 0}, {0, 0, -.414f}, .115f, fabric, 10, .093f);
    upper.box({0, .047f, -.222f}, {.198f, .149f, .158f}, fabric, .021f);
    upper.rod({0, 0, -.211f}, {0, 0, -.257f}, .112f, pad, 10);
    lower.oval({}, {.101f, .104f, .117f}, fabric, 9, 5);
    lower.box({0, .078f, -.017f}, {.159f, .089f, .189f}, armor, .032f);
    lower.rod({0, 0, -.02f}, {0, -.013f, -.319f}, .094f, fabric, 10, .076f);
    lower.rod({0, -.009f, -.208f}, {0, -.009f, -.361f}, .082f, pad, 9);
    boot.box({0, .042f, .001f}, {.172f, .282f, .147f}, dark, .042f);
    boot.box({0, .043f, -.068f}, {.18f, .288f, .041f}, pad, .012f);
    boot.box({0, .109f, .005f}, {.178f, .153f, .092f}, charcoal, .031f);
    for (int i = 0; i < 3; i++)
        lower.box({0, .065f, -.29f + .023f * i}, {.105f, .037f, .013f}, steel);
    // Forward pose is rotated with the aim separately from the torso.
    arms.rod({.224f, 0, .016f}, {.286f, .176f, -.223f}, .093f, fabric, 9, .074f);
    arms.rod({.286f, .176f, -.213f}, {.091f, .31f, -.078f}, .085f, fabric, 9, .065f);
    arms.rod({-.229f, 0, .022f}, {-.241f, .239f, -.168f}, .094f, fabric, 9, .076f);
    arms.rod({-.241f, .239f, -.168f}, {.017f, .52f, -.03f}, .078f, fabric, 9, .054f);
    for (auto pos : {V3{.089f, .298f, -.051f}, V3{.008f, .526f, -.036f}})
        arms.oval(pos, {.067f, .085f, .074f}, dark, 9, 5);
    weapon.box({.077f, .203f, .018f}, {.083f, .38f, .103f}, charcoal, .011f);
    weapon.box({.063f, .443f, .05f}, {.102f, .476f, .107f}, steel, .013f);
    weapon.box({.063f, .329f, .126f}, {.064f, .116f, .065f}, pad);
    weapon.box({.063f, .561f, .045f}, {.109f, .231f, .111f}, armor, .014f);
    weapon.box({.066f, .393f, -.058f}, {.063f, .105f, .144f}, pad, .009f);
    weapon.rod({.063f, .559f, .061f}, {.063f, .873f, .061f}, .027f, charcoal, 9);
    weapon.rod({.063f, .791f, .061f}, {.063f, .888f, .061f}, .039f, steel, 9);
    weapon.box({.063f, .671f, .032f}, {.111f, .036f, .077f}, marking);
    for (float j : {-1.f, 1.f}) {
        extra.box({j * .314f, .057f, .483f}, {.196f, .25f, .207f}, armor, .047f);
        extra.box({j * .316f, .187f, .501f}, {.142f, .024f, .088f}, marking, .012f);
        extra.box({j * .316f, .204f, .502f}, {.09f, .011f, .024f}, lamp);
    }
    extra.box({0, .189f, .264f}, {.414f, .121f, .39f}, steel, .045f);
    extra.stripe({0, .253f, .289f}, -X * .203f, Z * .091f, marking);
}
void Models::actor(Frame& f, const ActorPose& a) const {
    const Uniform& u = suit[a.team];
    float d = ease(a.down), run = a.move * (1 - d), cycle = sinf(a.phase);
    float breath = sinf(f.time * 2.69f + a.phase * 1.75f) * (1 - run) * (1 - d);
    float crouch = 1 - a.strength;
    float height = .834f - run * (.048f + .037f * cosf(2 * a.phase)) + .007f * breath - .488f * crouch;
    float lean = -.051f - .197f * run + .172f * a.hit + .032f * a.fire + .014f * breath - .342f * crouch;
    V3 tint = mix(white, {1.87f, 1.24f, 1.1f}, a.hit);
    if (a.role == Runner)
        tint = tint * V3{1.28f, 1.07f, .85f};
    if (a.role == Scout)
        tint = tint * V3{.83f, 1.09f, 1.24f};
    TR base = face(a.pos, a.yaw) * at({0, -d * .246f, height - d * .626f}) * rx(d * 1.488f) * ry(-.14f * d);
    V3 stride = V3{dot(a.velocity, right(a.yaw)), dot(a.velocity, forward(a.yaw)), 0}.unit();
    auto segment = [&](V3 root, V3 end) {
        V3 z = (root - end).unit(), x = cross(Y, z).unit();
        return base * TR{x, cross(z, x), z, root};
    };
    // The planted portion advances opposite the actor's motion, also when strafing.
    // Solve a two-link knee bend with the boot and the pelvis as endpoints.
    for (float s : {-1.f, 1.f}) {
        float t = periodic(a.phase / tau + (s > 0 ? .5f : 0), 1);
        float lift = sat((t - .4f) / .6f), swing = t < .4f ? 1 - 5 * t : 2 * ease(lift) - 1;
        float airborne = sinf(pi * lift) * run;
        V3 hip{.118f * s, 0, 0};
        V3 ankle{(.19f - .047f * run) * s, (.109f * (1 - run) + .11f * d) * s,
                 .0885f - height + .187f * airborne + .16f * d * (.62f + .38f * s)};
        ankle += stride * (.325f * swing * run);
        V3 direction = (ankle - hip).unit();
        float length = std::min(.769f, dist(hip, ankle));
        ankle = hip + direction * length;
        float along = (sq(.412f) - sq(.359f) + sq(length)) / (2 * length);
        V3 bend = (Y - direction * dot(Y, direction)).unit();
        V3 knee = hip + direction * along + bend * sqrtf(std::max(0.f, sq(.412f) - sq(along)));
        f.scene.add(u.upper, segment(hip, knee), tint);
        f.scene.add(u.lower, segment(knee, ankle), tint);
        f.scene.add(u.boot, base * at(ankle) * rz(-s * .126f) * rx(-airborne * .74f * (1 - lift) - d * .53f),
                    tint);
    }
    TR chest = base * rx(lean) * rz(cycle * run * .093f + .041f * breath);
    f.scene.add(u.torso, chest, tint);
    if (a.role == Guard)
        f.scene.add(u.extra, chest, tint);
    TR headPose = chest * at({.016f, .068f, .754f}) * rx(a.pitch * .57f - lean * .5f) * rz(-breath * .052f);
    f.scene.add(u.head, headPose, tint);
    if (a.role == Scout) {
        f.dynamic.rod(headPose({0, .115f, .15f}), headPose({0, .23f, .15f}), .041f, pad, 8);
        f.dynamic.rod(headPose({0, .23f, .15f}), headPose({0, .24f, .15f}), .034f, red, 8);
    }
    TR aim = chest * at({0, .054f, .421f}) * rx(a.pitch - lean - .014f + a.fire * .133f - d * .74f);
    f.scene.add(u.arms, aim, tint);
    f.scene.add(u.weapon, aim * at({0, -a.fire * .074f, 0}));
    if (a.fire > 0 && d < .1f) {
        V3 tip = aim({.063f, .916f, .061f});
        f.sprites.push_back({tip, .67f, {0xff862b, a.fire * .79f}, 1});
        f.fx.rod(tip, tip + aim.y * (a.fire * .36f), .087f, {V3{3.2f, 1.65f, .58f}, Light}, 7, .007f);
    }
    if (!d) {
        V3 lamp = headPose({0, .228f, .048f});
        float vis = sat(dot((f.view.eye.p - lamp).unit(), headPose.y) * 1.8f);
        if (vis > .1f)
            f.sprites.push_back({lamp, .279f, {a.team ? 0xff3524u : 0x26d9ffu, vis * .54f}, 1});
    }
}
void Models::buildAircraft() {
    auto& m = helicopter;
    Ink body{0x414b43, Paint}, window{0x142c36, Glass};
    m.oval({0, 0, .24f}, {1.491f, 3.846f, 1.32f}, body, 14, 9);
    m.box({0, -.18f, .265f}, {2.771f, 3.614f, 2.381f}, body, .42f);
    m.oval({0, 2.051f, .525f}, {1.369f, 1.85f, 1.077f}, window, 14, 8);
    m.oval({0, 2.35f, -.176f}, {1.319f, 1.83f, .719f}, body, 15, 7);
    m.beam({0, 3.98f, .11f}, {0, 3.49f, 1.231f}, .121f, .196f, body);
    m.beam({0, 3.55f, 1.23f}, {0, 2.24f, 1.63f}, .121f, .161f, body);
    m.rod({0, -2.167f, .33f}, {0, -9.57f, 1.603f}, .93f, body, 11, .208f);
    m.profile({}, {{-8.792f, 1.41f}, {-9.947f, 1.5f}, {-10.27f, 3.6f}, {-9.566f, 3.49f}}, .187f, body);
    m.box({0, -7.09f, 1.47f}, {3.39f, .638f, .113f}, body, .034f);
    m.box({0, -.5f, 1.503f}, {1.997f, 3.12f, .681f}, body, .211f);
    for (float s : {-1.f, 1.f}) {
        m.rod({.712f * s, -2.31f, 1.4f}, {.712f * s, .83f, 1.518f}, .448f, steel, 12);
        m.rod({.712f * s, -2.337f, 1.4f}, {.712f * s, -2.54f, 1.4f}, .345f, charcoal, 12);
        m.box({1.394f * s, -.147f, .29f}, {.098f, 2.096f, 1.863f}, armor, .048f);
        for (float y : {-.597f, .345f})
            m.box({s * 1.453f, y, .66f}, {.059f, .79f, .673f}, window, .026f);
        m.stripe({1.447f * s, -.21f, -.196f}, Y * (1.071f * s), Z * .456f, orange);
        m.rod({1.071f * s, 1.512f, .062f}, {1.622f * s, 1.768f, -1.349f}, .091f, steel, 8);
        m.rod({.691f * s, -2.184f, .033f}, {1.213f * s, -2.41f, -1.328f}, .089f, steel, 8);
        for (auto pos : {V3{1.611f * s, 1.77f, -1.34f}, V3{1.223f * s, -2.42f, -1.34f}}) {
            m.rod(pos - X * .132f, pos + X * .132f, .366f, pad, 14);
            m.rod(pos - X * .14f, pos + X * .14f, .171f, steel, 12);
        }
        m.rod({.712f * s, 3.731f, -.437f}, {.712f * s, 3.85f, -.437f}, .167f, {0xffe4a3, Light}, 10);
        m.oval({s * 1.466f, -.71f, -.37f}, {.103f, .127f, .092f}, s < 0 ? ice : red, 8, 4);
    }
    m.rod({0, 0, 1.71f}, {0, 0, 2.52f}, .162f, steel, 10);
    m.rod({0, 0, 2.201f}, {0, 0, 2.43f}, .385f, armor, 10);
    for (int i = 0; i < 4; i++) {
        rotor.t = rz(i * pi / 2);
        rotor.box({3.46f, .087f, 0}, {6.93f, .367f, .052f}, charcoal);
        rotor.box({6.704f, .087f, .001f}, {.419f, .389f, .055f}, orange);
        tailRotor.t = rx(i * pi / 2);
        tailRotor.box({0, .598f, 0}, {.049f, 1.19f, .153f}, charcoal);
    }
    rotor.t = {};
    tailRotor.t = {};
}
void Models::aircraft(Frame& f, V3 p, float yaw, float pitch, float roll, float rotorPhase) const {
    TR pose = face(p, yaw, pitch, roll);
    f.scene.add(helicopter, pose);
    f.scene.add(rotor, pose * at({0, 0, 2.528f}) * rz(rotorPhase));
    f.scene.add(tailRotor, pose * at({-.27f, -9.75f, 2.706f}) * rx(rotorPhase * 2.74f));
    for (float j : {-1.f, 1.f})
        f.sprites.push_back({pose({j * .712f, 3.861f, -.439f}), 1.3f, {0xffd591, .67f}, 1});
}
void Models::build() {
    buildGuns();
    buildAircraft();
    suit[0].build(0);
    suit[1].build(1);
}
} // namespace dl
