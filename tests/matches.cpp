// Let the AI play full matches and verify that offscreen rules match the HUD.
#include "game.hpp"
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <filesystem>
#include <fstream>
using namespace dl;
namespace {
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

void saves(World& world) {
    char temp[] = "/tmp/dustline-save-XXXXXX";
    require(mkdtemp(temp) != nullptr, "temporary save dir");
    SDL_setenv("XDG_DATA_HOME", temp, 1);
    Profile one;
    one.load();
    require(one.path.rfind(std::string(temp) + "/", 0) == 0, "tests are isolated from user saves");
    one.opt.difficulty = 2;
    one.opt.fov = 111;
    one.opt.muted = true;
    one.opt.shake = 45;
    one.wave = 11;
    one.record = 7240;
    one.wins = 4;
    Game g(world);
    g.begin(Mode::Campaign, 0, one, 73);
    g.score = 995;
    g.kills = 9;
    g.shots = 40;
    g.hits = 23;
    g.savePoint(2);
    Profile two;
    two.load();
    require(two.opt.muted && two.opt.shake == 45 && two.opt.fov == 111, "read settings");
    require(two.record == 7240 && two.wave == 11 && two.wins == 4, "read records");
    two.opt.difficulty = 0;
    g.begin(Mode::Campaign, two.checkpoint, two, 73);
    require(g.cp == 2 && g.phase == Phase::Upload && g.difficulty == 2 && g.kills == 9 && g.score == 995 &&
                g.hits == 23,
            "restore campaign");
    require(world.gates[0] == 1 && world.gates[1] == 1, "restored open gates");
    two.opt.fov = 135;
    two.checkpoint = 9;
    two.save();
    Profile three;
    three.load();
    require(three.opt.fov == 115 && three.checkpoint == 3, "clamp invalid fields");
    std::ofstream(three.path) << "DUSTLINE_1\n4 110";
    Profile broken;
    broken.load();
    require(broken.checkpoint == 0 && broken.opt.difficulty == 1 && broken.opt.fov == 96,
            "partial save never applied");
    std::filesystem::remove_all(temp);
    puts("PASS  profile round trip, restored objectives, malformed save fallback");
}

void rules(World& world) {
    Profile profile;
    Game game(world);
    game.begin(Mode::Control, 0, profile, 471, 0);
    game.player.p = game.zone();
    for (int i = 0; i < 120; i++)
        game.controlZone(tickSeconds);
    require(game.squad[0] == 1 && game.inZone && game.score == 20, "score by controlling only");
    game.bots[4].p = game.zone();
    for (int i = 0; i < 480; i++)
        game.controlZone(tickSeconds);
    require(game.zoneOwner == -2 && game.squad[0] == 1 && game.squad[1] == 0, "contested zone freezes scores");
    game.player.p = deployment;
    for (int i = 0; i < 120; i++)
        game.controlZone(tickSeconds);
    require(game.squad[1] == 1 && game.squad[0] == 1, "other team control");
    for (int i = 4; i < 9; i++)
        game.hitAgent(i, 500, false, you);
    require(game.recon > 0 && game.kills == 5 && game.squad[0] == 1,
            "eliminations earn recon but not zone points");
    puts("PASS  zone ownership, contested scoring and elimination streaks");
}

void match(World& world, int arena, Mode mode, int repeats) {
    Profile profile;
    Game g(world);
    float duration = 0;
    int wins = 0, total[2] = {}, zonesSeen = 0;
    for (int seed = 1; seed <= repeats; seed++) {
        g.begin(mode, 0, profile, 273 * seed + 115, arena);
        Input keys;
        for (int t = 0; t < 120 * 306 && !g.finished; t++) {
            g.step(keys);
            g.audio.clear();
            if (t % 30 != 0)
                continue;
            auto check = [&](V3 p) {
                require(area(p.y) == arena && std::isfinite(p.len2()) && fabsf(p.x) < 27 && p.y > 0 &&
                            p.y < 146,
                        "character in bounds");
            };
            check(g.player.p);
            for (auto& b : g.bots)
                check(b.p);
            if (mode == Mode::Control && g.zoneOwner >= 0)
                zonesSeen |= 1 << g.zoneIndex;
        }
        require(g.finished, "match failed to end");
        require(g.result.won == (g.squad[0] > g.squad[1]), "winner");
        if (mode == Mode::Team)
            require(g.squad[0] >= goalTDM || g.squad[1] >= goalTDM || g.elapsed >= 300, "premature match end");
        if (mode == Mode::Control)
            require(g.squad[0] >= goalControl || g.squad[1] >= goalControl || g.elapsed >= 300,
                    "premature control end");
        if (mode == Mode::Survival)
            require(g.deaths == 1 && g.wave == 1, "hostiles can find a stationary player");
        duration += g.elapsed;
        wins += g.won;
        for (int i = 0; i < 2; i++)
            total[i] += g.squad[i];
    }
    printf("PASS  %-14s %-18s mean %5.1fs, mean score %.1f to %.1f, idle player wins %d/%d, zones %d\n",
           arenas[arena].name, modeName(mode), duration / repeats, float(total[0]) / repeats,
           float(total[1]) / repeats, wins, repeats, zonesSeen);
}
} // namespace
int main(int argc, char** argv) {
    int repeats = argc > 1 ? clamp(atoi(argv[1]), 1, 100) : 2;
    try {
        World world;
        world.build();
        saves(world);
        rules(world);
        for (auto mode : {Mode::Team, Mode::Control, Mode::Survival})
            for (int arena = 0; arena < 3; arena++)
                match(world, arena, mode, repeats);
    } catch (const std::exception& e) {
        fprintf(stderr, "FAIL  %s\n", e.what());
        return 1;
    }
}
