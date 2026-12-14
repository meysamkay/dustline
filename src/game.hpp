#pragma once
#include "world.hpp"
#include "models.hpp"
#include "menu.hpp"
#include "audio.hpp"
#include <deque>
namespace dl {
constexpr float tickSeconds = 1.f / 120.f;
constexpr int goalTDM = 30, goalControl = 75;
constexpr float zoneInterval = 40, zoneRadius = 4.35f;
constexpr V3 zones[3][3] = {{{0, 17, 0}, {17.6f, 35.65f, 2.6f}, {-8.2f, 30.5f, 0}},
                            {{0, 68, 0}, {19.0f, 68.74f, 0}, {-19.8f, 64.14f, 2.4f}},
                            {{0, 108.5f, 0}, {0, 134, .16f}, {-1.85f, 122, 0}}};
constexpr float defendTime = 32;
constexpr int you = -2, noTarget = -1;
enum class Phase { Clear, Gate, Relays, Upload, Defend, Evacuate };
struct Input {
    V2 stick{};
    bool gamepad = false;
    bool up = false, down = false, left = false, right = false, aim = false, fire = false, run = false,
         crouch = false, jump = false, reload = false, throwItem = false, use = false, usePressed = false,
         tab = false, pressFire = false, crouchPressed = false;
    int weapon = -1;
    void edges() {
        jump = reload = throwItem = usePressed = pressFire = crouchPressed = false;
        weapon = -1;
    }
};
struct Player {
    V3 p{}, vel{}, climbFrom{}, climbTo{};
    float yaw = 0, pitch = 0, health = 100, safety = 0, recovery = 0, down = 0;
    float crouch = 0, run = 0, slide = 0, climb = 0, stepOffset = 0, footTimer = 0, phase = 0, speed = 0;
    bool grounded = true;
    int weapon = 0, pending = 0, grenades = 2;
    int mag[3]{}, reserve[3]{};
    float cooldown = 0, swapping = 0, loading = 0, toss = 0, ads = 0, bloom = 0, back = 0, flash = 0;
    float rise = 0, kickYaw = 0, swayX = 0, swayY = 0, roll = 0, land = 0, pain = 0;
    float height() const { return 1.79f - .632f * crouch; }
    V3 eye() const { return p + Z * (height() - .157f + stepOffset); }
    V3 dir() const { return forward(yaw + kickYaw, pitch + rise); }
    bool alive() const { return health > 0; }
    void refill();
};
struct Agent {
    V3 p{}, vel{}, last{}, goal{}, origin{};
    int team = 1, role = Raider, target = noTarget, burst = 0, kills = 0, deaths = 0, name = 0, pathIndex = 0;
    float health = 100, maxHealth = 100, yaw = pi, pitch = 0, phase = 0, death = 0, hit = 0, flash = 0;
    float cooldown = 0, think = 0, alert = 0, acquire = 0, seen = 0, plan = 0, strafe = 0, guard = 0,
          safety = 0;
    float stuck = 0, steer = 0, confidence = 0, mark = 0;
    double zoneTime = 0;
    bool sight = false, grounded = true;
    std::vector<V3> path;
    bool alive() const { return health > 0; }
    V3 eye() const { return p + Z * 1.56f; }
};
struct Pulse {
    V3 p, vel;
    float timer;
};
enum class Effect { Dust, Spark, Smoke, Ember, Fragment, Blast, Shell };
struct Particle {
    V3 p, vel;
    float age, life, radius;
    Effect kind;
};
struct Impact {
    V3 p, normal;
    float age;
};
struct Streak {
    V3 a, b;
    float age;
    bool hostile;
};
struct AngleHit {
    float yaw, age;
};
struct Feed {
    std::string a, b;
    int team;
    float age;
    bool head;
};
struct Objective {
    V3 p;
    std::string tag;
    bool active = true;
};
struct Target {
    int id = noTarget;
    float d = 0;
    V3 n{};
    bool head = false;
    float scale = 1;
};
struct ReplayMoment {
    // Entries 0..8 are bot poses. Entry 9 is the local player's body.
    std::array<ActorPose, 10> actors;
    float time = 0;
};
struct Session {
    Mode mode = Mode::Campaign;
    Phase phase = Phase::Clear;
    int difficulty = 1, region = 0, cp = 0, kills = 0, deaths = 0, score = 0, shots = 0, hits = 0;
    int zoneIndex = 0, zoneOwner = -1;
    float recon = 0;
    double remaining = zoneInterval, zoneTime = 0, held[2]{};
    int wave = 0, killedInWave = 0, squad[2]{}, defenseWaves = 0, streak = 0, combo = 0;
    float time = 0, elapsed = 0, waveWait = 0, defended = 0, boarding = 0, heli = 0, rotorVolume = 0;
    float interaction = 0, lootDelay = 0, engaged = 0, comboTimer = 0;
    float mark = 0, bonusTime = 0, messageTime = 0, radioTime = 0, promptTime = 0, checkpointTime = 0;
    float fade = 0, endCountdown = 0;
    bool markKill = false, markHead = false, finished = false, ending = false, won = false, nearSupply = false;
    bool grenadeReady = false, inZone = false;
    int focused = -1, bonus = 0;
    std::array<bool, 4> used{};
    std::array<float, 6> supplyTimes{};
    std::string bonusText, message, subtitle, radio, prompt;
    Result result;
    Player player;
    std::vector<Agent> bots;
    std::vector<Pulse> pulses;
    std::vector<Particle> particles;
    std::vector<Impact> impacts;
    std::vector<Streak> tracers;
    std::vector<AngleHit> directions;
    std::vector<Feed> feed;
    std::vector<SoundEvent> audio;
    std::deque<ReplayMoment> history;
    int killer = noTarget, lastReplay = -1;
    Rand rng, fxRand;
    Profile* profile = nullptr;
};
struct Game : Session {
    World& map;
    explicit Game(World& world) : map(world) {}
    void begin(Mode gameMode, int checkpoint, Profile& data, uint32_t seed, int arena = -1);
    void startPhase(int stage, bool resume);
    void savePoint(int stage);
    void finish(bool victory);
    void say(const std::string& msg);
    void announce(const std::string& title, const std::string& detail, float duration = 2.45f);
    void tell(const std::string& line, float duration = 1.4f);
    void award(int points, const std::string& label);
    int hostileCount() const;
    std::string task() const;
    std::string progress() const;
    std::vector<Objective> goals() const;
    void spawnWave();
    void objectives(const Input& controls, float dt);
    void campaign(const Input& controls, float dt);
    V3 zone() const { return zones[region][zoneIndex]; }
    bool onZone(V3 p) const { return flatDist(p, zone()) < zoneRadius && fabsf(p.z - zone().z) < 1.22f; }
    void controlZone(float dt);
    void suppliesCheck(float dt);
    void respawn(V3 p, float yaw, bool fresh);
    void spawn(V3 p, int role = Raider, int team = 1, float guard = 0);
    void respawnAgent(int idx);
    V3 findSpawn(int team, int zone, bool reinforcement = false);
    void deployTeam();
    void decide(Agent& a, int id);
    void simulateAgents(float dt);
    void botFire(Agent& a, int id);
    void look(float dx, float dy, bool controller = false);
    void move(const Input& controls, float dt);
    void weapons(const Input& controls, float dt);
    void fire();
    void reload();
    void select(int id);
    void hurt(float damage, V3 origin, int source);
    void hitAgent(int idx, float damage, bool head, int source);
    Target trace(V3 from, V3 dir, int owner, float reach = 150.f) const;
    void impact(V3 where, V3 normal, bool body, bool full = true);
    void explode(V3 p);
    void effects(float dt);
    void step(Input& controls, float dt = tickSeconds);
    void sound(Sfx id, float gain = 1, float pitch = 1);
    void spatialSound(Sfx id, V3 p, float gain = 1);
    void record();
    bool replayPlaying() const;
    float replayPosition() const;
    void updateReplay();
    void replay(Frame& f, const Models& models, float aspect) const;
    void replayHud(Canvas& c, const Frame& f) const;
    void draw(Frame& f, const Models& models, float aspect) const;
    void hud(Canvas& c, const Frame& frame, const Input& controls) const;
    std::string nameOf(int id) const;
};
} // namespace dl
