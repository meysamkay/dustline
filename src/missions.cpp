#include "game.hpp"
namespace dl {
void Game::sound(Sfx id, float gain, float pitch) {
    if (audio.size() < 80)
        audio.push_back({id, gain, 0, pitch});
}
void Game::spatialSound(Sfx id, V3 p, float gain) {
    if (replayPlaying())
        return;
    V3 v = p - player.eye();
    float d = v.len();
    if (d > 75 || audio.size() > 76)
        return;
    float pan = dot(right(player.yaw), v.unit()) * .87f;
    audio.push_back({id, gain / (1 + d * .063f), pan, fxRand.span(.922f, 1.071f)});
}
void Game::say(const std::string& msg) {
    radio = msg;
    radioTime = 4.25f;
    sound(Sfx::Radio);
}
void Game::tell(const std::string& line, float duration) {
    prompt = line;
    promptTime = duration;
}
void Game::announce(const std::string& title, const std::string& detail, float duration) {
    message = title;
    subtitle = detail;
    messageTime = duration;
}
void Game::award(int points, const std::string& label) {
    score += points;
    bonus = points;
    bonusText = label;
    bonusTime = 1.12f;
}
void Player::refill() {
    for (int i = 0; i < 3; i++) {
        mag[i] = guns[i].size;
        reserve[i] = guns[i].reserve;
    }
    grenades = 2;
}
void Game::respawn(V3 p, float yaw, bool fresh) {
    int weapon = fresh ? 0 : player.weapon;
    player = {};
    player.p = p;
    player.yaw = yaw;
    player.refill();
    player.safety = fresh ? 2.7f : 1.83f;
    player.weapon = player.pending = weapon;
    player.swapping = .167f;
    player.cooldown = .12f;
    history.clear();
    killer = noTarget;
    lastReplay = -1;
    directions.clear();
    mark = 0;
    streak = 0;
    combo = 0;
    interaction = 0;
    engaged = 0;
}
void Game::begin(Mode gameMode, int checkpoint, Profile& data, uint32_t seed, int arena) {
    static_cast<Session&>(*this) = Session{};
    rng.s = seed ? seed : 1;
    fxRand.s = rng.s ^ 0xa0b3403fu;
    profile = &data;
    mode = gameMode;
    difficulty = data.opt.difficulty;
    map.gates.fill(0);
    fade = .285f;
    bots.reserve(40);
    particles.reserve(400);
    if (mode == Mode::Campaign) {
        checkpoint = clamp(checkpoint, 0, 3);
        if (checkpoint > 0) {
            difficulty = data.checkpointSkill;
            kills = data.checkpointKills;
            score = data.checkpointScore;
            shots = data.checkpointShots;
            hits = data.checkpointHits;
        } else {
            data.checkpoint = 0;
            data.save();
        }
        startPhase(checkpoint, true);
    } else if (squadMode(mode)) {
        region = arena < 0 ? 1 : clamp(arena, 0, 2);
        deployTeam();
        if (mode == Mode::Control) {
            announce(modeName(mode), "First squad to 75  /  5 minutes", 3.3f);
            say("Hold the marked zone. It moves every 40 seconds.");
        } else {
            announce(modeName(mode), "First squad to 30  /  5 minutes", 3.3f);
            say("You are on blue squad. Look for red visors.");
        }
    } else {
        region = arena < 0 ? 2 : clamp(arena, 0, 2);
        respawn({0, arenas[region].south + 10, 0}, 0, true);
        waveWait = 2.88f;
        announce("SURVIVAL", str("%s   /   Survive the waves", arenas[region].name), 2.69f);
        say("Waves are inbound. Restock at the blue supply cases.");
    }
    sound(Sfx::Launch);
}
void Game::savePoint(int stage) {
    cp = stage;
    if (!profile)
        return;
    profile->checkpoint = stage;
    profile->checkpointSkill = difficulty;
    profile->checkpointKills = kills;
    profile->checkpointScore = score;
    profile->checkpointShots = shots;
    profile->checkpointHits = hits;
    profile->save();
    checkpointTime = 2.6f;
}
void Game::startPhase(int stage, bool resume) {
    cp = stage;
    region = std::min(2, stage);
    if (resume) {
        map.gates = {stage > 0 ? 1.f : 0.f, stage > 1 ? 1.f : 0.f};
        used = {stage > 0, stage > 1, stage > 1, stage > 2};
        const V3 points[] = {deployment, {0, 45.6f, 0}, {0, 97.41f, 0}, {0, 108.93f, 0}};
        respawn(points[stage], 0, true);
    } else {
        savePoint(stage);
        player.health = 100;
        player.recovery = 0;
        player.grenades = 2;
        for (int i = 0; i < 3; i++)
            player.reserve[i] = guns[i].reserve;
        if (stage <= 2)
            sound(Sfx::Gate, .8f);
    }
    switch (stage) {
        case 0:
            phase = Phase::Clear;
            player.safety = 6.8f;
            spawn({-.76f, 16.84f, 0}, Raider, 1, 4.85f);
            spawn({1.79f, 23.62f, 0}, Raider, 1, 7.23f);
            spawn({-5.29f, 28.38f, 0}, Runner, 1, 7.8f);
            spawn({6.92f, 27.7f, 0}, Raider, 1, 9.38f);
            spawn({-9.52f, 34.27f, 0}, Raider, 1, 10.34f);
            spawn({3.68f, 34.75f, 0}, Guard, 1, 11.7f);
            if (difficulty == 2)
                spawn({16.11f, 35.14f, 2.6f}, Scout, 1, 7);
            announce("GLASS SKY", "01   /   Motor pool", 2.7f);
            say("Clear the motor pool. The gate control is on the left.");
            break;
        case 1:
            phase = Phase::Relays;
            spawn({-2, 60, 0}, Raider, 1, 2);
            spawn({9, 55, 0}, Runner, 1, 3.1f);
            spawn({-14, 63.5f, 0}, Raider, 1, 9);
            spawn({-19, 68, 2.4f}, Guard, 1, 40);
            spawn({2.35f, 66.3f, 3.4f}, Scout, 1, 20);
            spawn({-.73f, 70.13f, 0}, Raider, 1, 13);
            spawn({14.22f, 66.82f, 0}, Raider, 1, 16);
            spawn({21.61f, 68.55f, 0}, Guard, 1, 39);
            spawn({9.691f, 80.56f, 0}, Runner, 1, 16);
            if (difficulty == 2)
                spawn({-6.86f, 72.14f, 3.4f}, Raider, 1, 18);
            announce("SIGNAL YARD", "02   /   Disable both relays");
            say("Two relays jam our uplink. Take A and B in either order.");
            break;
        case 2:
            phase = Phase::Upload;
            spawn({4.5f, 106.91f, 0}, Raider, 1, 2.43f);
            spawn({-4.88f, 112.64f, 0}, Runner, 1, 3.41f);
            spawn({2.64f, 115.07f, 0}, Guard, 1, 5.15f);
            spawn({-10.2f, 117.5f, 0}, Raider, 1, 5);
            spawn({10.5f, 110.52f, 0}, Raider, 1, 3.75f);
            announce("FLIGHT DECK", "03   /   Secure the uplink");
            say("Both relays are down. Start the upload on the flight deck.");
            break;
        case 3:
            phase = Phase::Evacuate;
            spawn({-6.89f, 135.68f, .16f}, Raider, 1, 1.8f);
            spawn({6.03f, 133.41f, .16f}, Raider, 1, 2.2f);
            spawn({.73f, 139.71f, .16f}, Guard, 1, 1.93f);
            announce("UPLOAD COMPLETE", "04   /   Reach the extraction pad");
            say("We have the data. Get to the helicopter on the north pad.");
            break;
    }
}
void Game::finish(bool victory) {
    if (ending)
        return;
    ending = true;
    won = victory;
    endCountdown = victory ? 1.21f : 1.55f;
    if (mode == Mode::Campaign) {
        if (victory) {
            award(1000, "EXTRACTED");
            profile->checkpoint = 0;
            profile->bestMission = std::max(score, profile->bestMission);
        }
        result.headline = victory ? "MISSION COMPLETE" : "MISSION FAILED";
        result.detail = victory ? "Relay data secured. Your squad made it out."
                        : cp    ? "Retry from your last checkpoint."
                                : "Regroup and clear the motor pool.";
    } else if (squadMode(mode)) {
        if (victory)
            profile->wins++;
        result.headline = squad[0] == squad[1] ? "DRAW" : victory ? "VICTORY" : "DEFEAT";
        result.detail = str("Blue squad   %02d    /    %02d   Red squad", squad[0], squad[1]);
    } else {
        result.headline = "LAST STAND";
        result.detail = str("%s    /    Wave %02d", arenas[region].name, wave);
        if (score > profile->record)
            result.detail += "  New best score!";
        profile->record = std::max(score, profile->record);
        profile->wave = std::max(wave, profile->wave);
    }
    result.eliminations = kills;
    result.downs = deaths;
    result.shots = shots;
    result.hits = hits;
    result.points = score;
    result.wave = wave;
    result.onZone = int(zoneTime);
    result.won = victory;
    result.time = elapsed;
    profile->save();
    sound(victory ? Sfx::Win : Sfx::Lose);
}
int Game::hostileCount() const {
    int n = 0;
    for (auto& a : bots)
        if (a.team == 1 && a.alive())
            n++;
    return n;
}
std::string Game::task() const {
    if (mode == Mode::Team)
        return "Team deathmatch";
    if (mode == Mode::Control)
        return "Hold the zone";
    if (mode == Mode::Survival)
        return str("Wave %02d", std::max(1, wave));
    switch (phase) {
        case Phase::Clear: return "Clear the motor pool";
        case Phase::Gate: return "Open the north gate";
        case Phase::Relays: return "Disable both relays";
        case Phase::Upload: return "Access the uplink";
        case Phase::Defend: return inZone ? "Defend the uplink" : "Return to the uplink";
        case Phase::Evacuate: return "Reach extraction";
    }
    return "";
}
std::string Game::progress() const {
    if (mode == Mode::Survival && waveWait > 0)
        return str("INBOUND IN %d", int(ceilf(waveWait)));
    if (mode == Mode::Team)
        return "FIRST TO 30";
    if (mode == Mode::Control)
        return zoneOwner == -2  ? "CONTESTED"
               : zoneOwner == 0 ? "HOLDING"
               : zoneOwner == 1 ? "ENEMY HELD"
                                : "NEUTRAL";
    if (mode == Mode::Survival || phase == Phase::Clear)
        return str("%02d HOSTILE%s", hostileCount(), hostileCount() == 1 ? "" : "S");
    if (phase == Phase::Relays)
        return str("%d / 2 OFFLINE", int(used[1]) + int(used[2]));
    if (phase == Phase::Defend)
        return str("%d%% UPLOADED", int(defended * 100 / defendTime));
    if (phase == Phase::Evacuate)
        return heli < 8 ? "HELO INBOUND" : "HELO ON STATION";
    return phase == Phase::Gate ? "GATE CONTROL" : "FLIGHT DECK";
}
std::vector<Objective> Game::goals() const {
    std::vector<Objective> out;
    if (mode == Mode::Control)
        return {{zone(), std::string(1, char('A' + zoneIndex))}};
    if (mode != Mode::Campaign)
        return out;
    switch (phase) {
        case Phase::Gate: out.push_back({gateSwitch, "GATE"}); break;
        case Phase::Relays:
            if (!used[1])
                out.push_back({relayA, "A"});
            if (!used[2])
                out.push_back({relayB, "B"});
            break;
        case Phase::Upload: out.push_back({uplink, "LINK"}); break;
        case Phase::Defend: out.push_back({uplink, "HOLD"}); break;
        case Phase::Evacuate: out.push_back({extract, "LZ"}); break;
        default: break;
    }
    return out;
}
void Game::campaign(const Input& in, float dt) {
    for (int i = 0; i < 2; i++)
        if ((i ? used[1] && used[2] : used[0]))
            map.gates[i] = std::min(1.f, map.gates[i] + dt * .62f);
    if (phase == Phase::Clear && hostileCount() == 0) {
        phase = Phase::Gate;
        say("Motor pool clear. Use the gate terminal.");
        sound(Sfx::Chime);
    }
    if (phase == Phase::Evacuate) {
        heli += dt;
        rotorVolume = .6f * smooth(0, 8, heli) * sat(24 / (dist(player.p, extract) + 8));
        if (flatDist(player.p, extract) < 5.6f) {
            if (heli >= 8) {
                boarding += dt;
                if (boarding >= 1.24f)
                    finish(true);
            } else
                tell(str("HELICOPTER  /  %d S", int(ceilf(8 - heli))), .15f);
        } else
            boarding = 0;
        return;
    }
    if (phase == Phase::Defend) {
        inZone = flatDist(uplink, player.p) <= 8.95f;
        if (inZone)
            defended += dt;
        if (defenseWaves < 3 && defended >= defenseWaves * 10.74f) {
            int n = 3 + (difficulty == 2) + (defenseWaves >= 1);
            for (int i = 0; i < n; i++) {
                V3 p = findSpawn(1, 2, true);
                spawn(p, i == 1 && defenseWaves > 0 ? Guard : i == 0 ? Runner : Raider);
                bots.back().alert = 30;
            }
            defenseWaves++;
            if (defenseWaves > 1)
                say(defenseWaves == 2 ? "More contacts on the deck. Stay near the uplink."
                                      : "Final packet. Hold the zone.");
        }
        if (defended >= defendTime) {
            award(750, "UPLOAD COMPLETE");
            startPhase(3, false);
        }
        return;
    }
    int prev = focused;
    focused = -1;
    V3 points[] = {gateSwitch, relayA, relayB, uplink};
    for (int i = 0; i < 4; i++) {
        if (used[i] || ((i == 0 && phase != Phase::Gate) || ((i == 1 || i == 2) && phase != Phase::Relays) ||
                        (i == 3 && phase != Phase::Upload)))
            continue;
        if (flatDist(points[i], player.p) < 2.49f && fabsf(points[i].z - player.p.z) < 1.12f)
            focused = i;
    }
    if (prev != focused)
        interaction = 0;
    if (focused < 0)
        return;
    if (in.use || in.usePressed || interaction > 0)
        interaction += dt;
    if (interaction < .64f)
        return;
    interaction = 0;
    used[focused] = true;
    sound(Sfx::Chime);
    award(300, "OBJECTIVE");
    int id = focused;
    focused = -1;
    if (id == 0)
        startPhase(1, false);
    else if (id == 3) {
        phase = Phase::Defend;
        inZone = true;
        defended = 0;
        announce("TRANSMITTING", "Stay inside the yellow circle");
        say("Hold the uplink until the transfer finishes.");
    } else if (used[1] && used[2])
        startPhase(2, false);
    else {
        say(id == 1 ? "West array offline. Get to relay B."
                    : "East array offline. Take the stairs to relay A.");
        for (int i = 0; i < 3; i++)
            spawn(findSpawn(1, 1, true), i == 2 ? Runner : Raider);
    }
}
void Game::suppliesCheck(float dt) {
    nearSupply = false;
    for (int i = 0; i < 6; i++) {
        auto& wait = supplyTimes[i];
        wait = std::max(0.f, wait - dt);
        if (flatDist(player.p, supplies[i]) > 2.17f || fabsf(player.p.z - supplies[i].z) > 1.3f)
            continue;
        nearSupply = true;
        if (wait > 0 || lootDelay > 0)
            continue;
        bool need = player.grenades < 2 || player.health < 100;
        for (int j = 0; j < 3; j++)
            if (player.reserve[j] < guns[j].reserve)
                need = true;
        if (!need)
            continue;
        for (int j = 0; j < 3; j++)
            player.reserve[j] = guns[j].reserve;
        player.health = 100;
        player.grenades = 2;
        wait = mode == Mode::Survival ? 21.f : 28.f;
        lootDelay = 2.4f;
        sound(Sfx::Supply);
        tell("HEALTH AND AMMO RESTORED", 1.8f);
    }
}
void Game::spawnWave() {
    wave++;
    killedInWave = 0;
    bots.clear();
    player.health = 100;
    player.grenades = 2;
    for (int i = 0; i < 3; i++)
        player.reserve[i] = guns[i].reserve;
    int count = std::min(4 + (wave - 1) * 2 + difficulty / 2 - (wave == 1 && difficulty < 2), 16);
    for (int i = 0; i < count; i++) {
        int role = wave > 1 && i % 6 == 3   ? Guard
                   : wave > 2 && i % 8 == 6 ? Scout
                   : i % 4 == 0             ? Runner
                                            : Raider;
        spawn(findSpawn(1, region, true), role);
        auto& a = bots.back();
        a.health *= 1.f + .06f * std::min(wave - 1, 10);
        a.maxHealth = a.health;
        a.alert = 60;
        a.safety = .51f;
    }
    sound(Sfx::Wave);
    announce(str("WAVE %02d", wave), str("%d hostiles inbound", count), 1.88f);
}
void Game::controlZone(float dt) {
    remaining -= dt;
    if (remaining <= 0) {
        remaining += zoneInterval;
        zoneIndex = (zoneIndex + 1) % 3;
        for (auto& a : bots)
            a.plan = 0;
        sound(Sfx::Chime, .78f);
        tell(str("ZONE %c ACTIVE", 'A' + zoneIndex), 1.43f);
    }
    inZone = player.alive() && onZone(player.p);
    bool occupying[2] = {inZone, false};
    for (auto& a : bots)
        if (a.alive() && onZone(a.p))
            occupying[a.team] = true;
    int next = occupying[0] ? (occupying[1] ? -2 : 0) : (occupying[1] ? 1 : -1);
    if (next != zoneOwner && next >= 0)
        sound(next == 0 ? Sfx::Chime : Sfx::Alert, .42f);
    zoneOwner = next;
    if (zoneOwner < 0)
        return;
    held[zoneOwner] += dt;
    squad[zoneOwner] = int(held[zoneOwner]);
    if (inZone) {
        int last = int(zoneTime);
        zoneTime += dt;
        if (last != int(zoneTime))
            score += 20;
    }
    for (auto& a : bots)
        if (a.team == zoneOwner && a.alive() && onZone(a.p))
            a.zoneTime += dt;
}
void Game::objectives(const Input& in, float dt) {
    if (squadMode(mode)) {
        if (mode == Mode::Control)
            controlZone(dt);
        int limit = mode == Mode::Control ? goalControl : goalTDM;
        if (squad[0] >= limit || squad[1] >= limit || elapsed >= 300) {
            finish(squad[0] > squad[1]);
            return;
        }
    }
    if (!player.alive())
        return;
    suppliesCheck(dt);
    if (mode == Mode::Campaign)
        campaign(in, dt);
    if (mode == Mode::Survival) {
        if (waveWait > 0) {
            waveWait = std::max(0.f, waveWait - dt);
            if (waveWait <= 0)
                spawnWave();
        } else if (hostileCount() == 0) {
            waveWait = 5.1f;
            award(300, "WAVE SECURED");
            announce("WAVE CLEAR", "Resupply and prepare for the next wave", 2.8f);
            sound(Sfx::Chime);
        }
    }
}
} // namespace dl
