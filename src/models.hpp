#pragma once
#include "graphics.hpp"

namespace dl {
enum Weapon { Kestrel, Ember, Vantage, WeaponCount };
enum Role { Raider, Runner, Guard, Scout, RoleCount };
struct GunInfo {
    const char *name, *style;
    int size, reserve, pellets;
    float delay, reload, damage, spread, kick, zoom;
};
inline constexpr GunInfo guns[] = {{"KESTREL", "AUTO", 30, 180, 1, .094f, 1.54f, 34, .014f, 1, .68f},
                                   {"EMBER", "SCATTER", 8, 48, 9, .61f, 1.91f, 22, .075f, 2.2f, .81f},
                                   {"VANTAGE", "PRECISION", 6, 36, 1, .831f, 1.86f, 143, .0026f, 2.33f, .288f}};
struct HandPose {
    int weapon = 0;
    float ads = 0, reload = 0, switching = 0, sprint = 0, kick = 0, flash = 0, clock = 0;
    float stride = 0, speed = 0, swayX = 0, swayY = 0, tilt = 0, landing = 0, toss = 0, mantle = 0;
};
struct ActorPose {
    V3 pos;
    float yaw = 0, pitch = 0, phase = 0, move = 0, down = 0, hit = 0, fire = 0, strength = 1;
    int role = 0, team = 1;
    V3 velocity{};
};
struct Uniform {
    Mesh torso, head, upper, lower, boot, weapon, arms, extra;
    void build(int team);
};
struct Models {
    Mesh gun[WeaponCount], cell[WeaponCount], glove[WeaponCount], grenade;
    Mesh helicopter, rotor, tailRotor, caseMesh;
    Uniform suit[2];
    void build();
    void buildGuns();
    void buildAircraft();
    void hands(Frame& f, const HandPose& a) const;
    void actor(Frame& f, const ActorPose& pose) const;
    void aircraft(Frame& f, V3 p, float yaw, float pitch, float roll, float rotorPhase) const;
};
} // namespace dl
