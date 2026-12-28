#include "gaplight_core.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

using gaplight::EnemyType;
using gaplight::Game;
using gaplight::Input;
using gaplight::Outcome;

namespace {

int gPassed = 0;
int gFailed = 0;

void expect(bool condition, const std::string& test, const std::string& detail) {
    if (condition) {
        std::cout << "PASS " << test << " :: " << detail << "\n";
        ++gPassed;
    } else {
        std::cout << "FAIL " << test << " :: " << detail << "\n";
        ++gFailed;
    }
}

bool near(float a, float b, float tolerance = 0.05f) {
    return std::fabs(a - b) <= tolerance;
}

Input holdRight() {
    Input in;
    in.right = true;
    return in;
}

Input holdLeft() {
    Input in;
    in.left = true;
    return in;
}

Input holdUp() {
    Input in;
    in.up = true;
    return in;
}

void movePlayerToLeft(Game& game) {
    game.setScheduleEnabled(false);
    const Input left = holdLeft();
    for (int i = 0; i < 120; ++i) {
        game.step(left);
    }
}

void testReset() {
    Game game;
    game.reset();
    const bool ok = game.elapsedTicks() == 0 && game.score == 0 && game.grazeCount == 0 &&
                    game.lives == 3 && game.bombs == 3 && game.shotsFired == 0 &&
                    game.outcome == Outcome::Playing && near(game.playerX, 480.0f) &&
                    near(game.playerY, 470.0f) && game.stage() == 1;
    expect(ok, "reset_defaults", "tick=0 score=0 lives=3 bombs=3 outcome=Playing start=(480,470)");
}

void testNormalMovement() {
    Game game;
    game.reset();
    game.setScheduleEnabled(false);
    const Input right = holdRight();
    for (int i = 0; i < 60; ++i) {
        game.step(right);
    }
    expect(near(game.playerX, 780.0f), "normal_movement", "300 px/s for 60 ticks -> x=780");
}

void testFocusMovement() {
    Game game;
    game.reset();
    game.setScheduleEnabled(false);
    Input right = holdRight();
    right.focus = true;
    for (int i = 0; i < 60; ++i) {
        game.step(right);
    }
    expect(near(game.playerX, 630.0f), "focus_movement", "150 px/s for 60 ticks -> x=630");
}

void testDiagonalNormalization() {
    Game game;
    game.reset();
    game.setScheduleEnabled(false);
    Input diagonal;
    diagonal.right = true;
    diagonal.up = true;
    for (int i = 0; i < 60; ++i) {
        game.step(diagonal);
    }
    const float dx = game.playerX - 480.0f;
    const float dy = game.playerY - 470.0f;
    const float distance = std::sqrt(dx * dx + dy * dy);
    expect(near(distance, 300.0f, 0.1f), "diagonal_normalization",
           "W+D for 60 ticks travels 300 px, not 424 px");
}

void testArenaClamp() {
    Game game;
    game.reset();
    game.setScheduleEnabled(false);
    const Input left = holdLeft();
    for (int i = 0; i < 300; ++i) {
        game.step(left);
    }
    const float clampedX = game.playerX;
    const Input up = holdUp();
    for (int i = 0; i < 300; ++i) {
        game.step(up);
    }
    const bool ok = near(clampedX, 12.0f) && near(game.playerY, 12.0f);
    expect(ok, "arena_clamp", "left/up stop at 12 px margin");
}

void testDash() {
    Game game;
    game.reset();
    game.setScheduleEnabled(false);
    Input start = holdRight();
    start.dash = true;
    game.step(start);
    const float afterFirst = game.playerX;
    for (int i = 0; i < 11; ++i) {
        game.step(holdRight());
    }
    const float afterDash = game.playerX;
    const int cooldownAfterDash = game.dashCooldownTicks;
    Input second = holdRight();
    second.dash = true;
    game.step(second);
    const float afterBlockedDash = game.playerX;
    const bool ok = near(afterFirst, 495.0f) && near(afterDash, 660.0f) &&
                    near(afterBlockedDash, 665.0f) && cooldownAfterDash > 0 &&
                    game.invulnTicks > 0 && game.dashTicks == 0;
    expect(ok, "dash", "12-tick 900 px/s dash = 180 px; second press blocked by 66-tick cooldown");
}

void testAutoFire() {
    Game game;
    game.reset();
    game.setScheduleEnabled(false);
    for (int i = 0; i < 10; ++i) {
        game.step(Input{});
    }
    const bool ok = game.shotsFired == 4 && game.playerBullets.size() == 4 &&
                    game.fireCooldownTicks == 3;
    expect(ok, "auto_fire_cadence", "two 2-shot volleys in 10 ticks; 6-tick interval");
}

void testHitAndInvulnerability() {
    Game game;
    game.reset();
    game.setScheduleEnabled(false);
    game.spawnEnemyBullet(game.playerX, game.playerY, 0.0f, 0.0f);
    game.step(Input{});
    const int livesAfterHit = game.lives;
    const bool invulnAfterHit = game.invulnTicks > 0;
    game.spawnEnemyBullet(game.playerX, game.playerY, 0.0f, 0.0f);
    game.step(Input{});
    const bool ok = livesAfterHit == 2 && invulnAfterHit && game.lives == 2;
    expect(ok, "hit_and_invulnerability", "one hit removes one life; 90-tick i-frames block the next hit");
}

void testGrazeOnce() {
    Game game;
    game.reset();
    game.setScheduleEnabled(false);
    game.spawnEnemyBullet(game.playerX, game.playerY - 20.0f, 0.0f, 0.0f);
    for (int i = 0; i < 5; ++i) {
        game.step(Input{});
    }
    const bool ok = game.grazeCount == 1 && game.score == 50 &&
                    game.enemyBullets.size() == 1 && game.lives == 3;
    expect(ok, "graze_once", "bullet 20 px away grazes for 50 points exactly once");
}

void testBomb() {
    Game game;
    game.reset();
    game.setScheduleEnabled(false);
    game.spawnEnemyBullet(game.playerX - 80.0f, game.playerY, 0.0f, 0.0f);
    game.spawnEnemyBullet(game.playerX + 80.0f, game.playerY, 0.0f, 0.0f);
    Input bomb;
    bomb.bomb = true;
    game.step(bomb);
    const bool ok = game.bombs == 2 && game.enemyBullets.empty() &&
                    game.invulnTicks > 0 && game.lives == 3;
    expect(ok, "bomb", "bomb consumes one charge, clears all enemy bullets, grants i-frames");
}

void testEnemyKillScore() {
    Game game;
    game.reset();
    game.setScheduleEnabled(false);
    game.setInvulnerableTicks(1000);
    game.spawnEnemy(EnemyType::Drone, 480.0f, 250.0f);
    for (int i = 0; i < 180; ++i) {
        game.step(Input{});
    }
    const bool ok = game.enemies.empty() && game.score >= 100 && game.score % 50 == 0;
    expect(ok, "enemy_kill_score", "40 HP drone dies to 2-damage shots and adds 100 points");
}

void testBossPhasesAndPatterns() {
    Game game;
    game.reset();
    movePlayerToLeft(game);
    game.setInvulnerableTicks(100000);
    game.setBoss(true, 1200.0f);
    for (int i = 0; i < 70; ++i) {
        game.step(Input{});
    }
    const bool phaseOne = game.bossPhase() == gaplight::BossPhase::One &&
                          game.enemyBullets.size() >= 5;
    game.applyBossDamage(500.0f);
    const bool phaseTwoAfterDamage = game.bossPhase() == gaplight::BossPhase::Two;
    const std::size_t beforePhaseTwoBullets = game.enemyBullets.size();
    for (int i = 0; i < 45; ++i) {
        game.step(Input{});
    }
    const bool phaseTwoPattern = game.enemyBullets.size() > beforePhaseTwoBullets;
    game.applyBossDamage(400.0f);
    const bool phaseThreeAfterDamage = game.bossPhase() == gaplight::BossPhase::Three;
    const std::size_t beforePhaseThreeBullets = game.enemyBullets.size();
    for (int i = 0; i < 30; ++i) {
        game.step(Input{});
    }
    const bool phaseThreePattern = game.enemyBullets.size() > beforePhaseThreeBullets;
    const bool ok = phaseOne && phaseTwoAfterDamage && phaseTwoPattern &&
                    phaseThreeAfterDamage && phaseThreePattern;
    expect(ok, "boss_phases_and_patterns", "60% and 30% thresholds switch to denser bullet patterns");
}

void testBossDeathWins() {
    Game game;
    game.reset();
    game.setScheduleEnabled(false);
    game.setBoss(true, 100.0f);
    game.applyBossDamage(100.0f);
    const bool ok = game.outcome == Outcome::Won && game.score == 5000 &&
                    !game.boss.active && game.bossPhase() == gaplight::BossPhase::Dead;
    expect(ok, "boss_death_wins", "zero boss HP ends the run as Won and awards 5000 points");
}

void testBossSpawnTick() {
    Game game;
    game.reset();
    game.setScheduleEnabled(false);
    game.setElapsedTicks(5399);
    game.step(Input{});
    const bool ok = game.elapsedTicks() == 5400 && game.boss.active &&
                    near(game.boss.hp, 1200.0f) && game.stage() == 4;
    expect(ok, "boss_spawn_tick", "boss activates at 90 seconds (tick 5400) and stage reports 4");
}

void testTimeoutLoses() {
    Game game;
    game.reset();
    game.setScheduleEnabled(false);
    game.setInvulnerableTicks(100000);
    game.setElapsedTicks(10799);
    game.setBoss(true, 1200.0f);
    game.step(Input{});
    expect(game.outcome == Outcome::Lost && game.elapsedTicks() == 10800,
           "timeout_loses", "180-second cap ends an unfinished run as Lost");
}

void testDeterminism() {
    Game first;
    Game second;
    first.reset(0xC0FFEEu);
    second.reset(0xC0FFEEu);
    first.setInvulnerableTicks(100000);
    second.setInvulnerableTicks(100000);
    for (int i = 0; i < 600; ++i) {
        Input input;
        if (i < 90 || (i >= 220 && i < 320)) {
            input.right = true;
        } else if (i < 180 || (i >= 420 && i < 520)) {
            input.left = true;
        } else if (i < 220 || (i >= 520 && i < 560)) {
            input.up = true;
        }
        input.focus = (i % 47) < 12;
        input.dash = (i == 100 || i == 300 || i == 480);
        input.bomb = (i == 200);
        first.step(input);
        second.step(input);
    }
    const bool ok = first.hash() == second.hash() && first.score == second.score &&
                    first.grazeCount == second.grazeCount &&
                    first.playerX == second.playerX && first.playerY == second.playerY;
    expect(ok, "determinism", "two instances, same seed and 600-tick input stream, identical hash");
}

}  // namespace

int main() {
    testReset();
    testNormalMovement();
    testFocusMovement();
    testDiagonalNormalization();
    testArenaClamp();
    testDash();
    testAutoFire();
    testHitAndInvulnerability();
    testGrazeOnce();
    testBomb();
    testEnemyKillScore();
    testBossPhasesAndPatterns();
    testBossDeathWins();
    testBossSpawnTick();
    testTimeoutLoses();
    testDeterminism();

    std::cout << "RESULT: " << gPassed << " passed, " << gFailed << " failed, "
              << (gPassed + gFailed) << " total\n";
    return gFailed == 0 ? 0 : 1;
}
