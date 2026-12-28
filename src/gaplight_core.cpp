#include "gaplight_core.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace gaplight {
namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kBulletRadius = 5.0f;
constexpr float kEnemyBodyRadius = 22.0f;
constexpr float kBossBodyRadius = 38.0f;
constexpr float kHitClearRadius = 150.0f;

const SpawnEvent kSpawns[] = {
    // Stage 1: 0-30 s. Slow aimed fans establish the rhythm.
    {060, EnemyType::Drone, 240.0f, 115.0f},
    {060, EnemyType::Drone, 480.0f, 085.0f},
    {060, EnemyType::Drone, 720.0f, 115.0f},
    {330, EnemyType::Drone, 180.0f, 140.0f},
    {330, EnemyType::Drone, 780.0f, 140.0f},
    {600, EnemyType::Turret, 240.0f, 170.0f},
    {600, EnemyType::Turret, 720.0f, 170.0f},
    {900, EnemyType::Drone, 300.0f, 110.0f},
    {900, EnemyType::Drone, 480.0f, 090.0f},
    {900, EnemyType::Drone, 660.0f, 110.0f},
    {1200, EnemyType::Weaver, 300.0f, 145.0f},
    {1200, EnemyType::Weaver, 660.0f, 145.0f},
    {1500, EnemyType::Drone, 220.0f, 120.0f},
    {1500, EnemyType::Drone, 740.0f, 120.0f},
    // Stage 2: 30-60 s. Rings plus swaying fan emitters.
    {1860, EnemyType::Turret, 180.0f, 160.0f},
    {1860, EnemyType::Turret, 780.0f, 160.0f},
    {2100, EnemyType::Weaver, 320.0f, 130.0f},
    {2100, EnemyType::Weaver, 640.0f, 130.0f},
    {2340, EnemyType::Drone, 250.0f, 105.0f},
    {2340, EnemyType::Drone, 480.0f, 085.0f},
    {2340, EnemyType::Drone, 710.0f, 105.0f},
    {2640, EnemyType::Weaver, 180.0f, 145.0f},
    {2640, EnemyType::Weaver, 780.0f, 145.0f},
    {2940, EnemyType::Drone, 360.0f, 120.0f},
    {2940, EnemyType::Drone, 600.0f, 120.0f},
    {3240, EnemyType::Turret, 300.0f, 165.0f},
    {3240, EnemyType::Turret, 660.0f, 165.0f},
    // Stage 3: 60-90 s. Mixed waves before the boss.
    {3660, EnemyType::Drone, 240.0f, 115.0f},
    {3660, EnemyType::Drone, 480.0f, 090.0f},
    {3660, EnemyType::Drone, 720.0f, 115.0f},
    {3900, EnemyType::Weaver, 300.0f, 145.0f},
    {3900, EnemyType::Weaver, 660.0f, 145.0f},
    {4140, EnemyType::Turret, 200.0f, 160.0f},
    {4140, EnemyType::Turret, 760.0f, 160.0f},
    {4380, EnemyType::Drone, 320.0f, 105.0f},
    {4380, EnemyType::Drone, 640.0f, 105.0f},
    {4620, EnemyType::Weaver, 360.0f, 130.0f},
    {4620, EnemyType::Weaver, 600.0f, 130.0f},
    {4860, EnemyType::Drone, 240.0f, 115.0f},
    {4860, EnemyType::Drone, 720.0f, 115.0f},
    {5100, EnemyType::Turret, 300.0f, 165.0f},
    {5100, EnemyType::Turret, 660.0f, 165.0f},
};

constexpr std::size_t kSpawnCount = sizeof(kSpawns) / sizeof(kSpawns[0]);

int enemyScore(EnemyType type) {
    switch (type) {
        case EnemyType::Drone:
            return 100;
        case EnemyType::Turret:
            return 250;
        case EnemyType::Weaver:
            return 150;
    }
    return 0;
}

float enemyMaxHp(EnemyType type) {
    switch (type) {
        case EnemyType::Drone:
            return 40.0f;
        case EnemyType::Turret:
            return 90.0f;
        case EnemyType::Weaver:
            return 60.0f;
    }
    return 40.0f;
}

int initialFireDelay(EnemyType type) {
    switch (type) {
        case EnemyType::Drone:
            return 48;
        case EnemyType::Turret:
            return 70;
        case EnemyType::Weaver:
            return 36;
    }
    return 50;
}

std::uint64_t quantize(float value) {
    return static_cast<std::uint64_t>(static_cast<std::int64_t>(std::llround(static_cast<double>(value) * 1000.0)));
}

}  // namespace

Game::Game() {
    reset();
}

void Game::reset(std::uint32_t seed) {
    score = 0;
    grazeCount = 0;
    lives = 3;
    bombs = 3;
    shotsFired = 0;
    outcome = Outcome::Playing;

    playerX = kPlayerStartX;
    playerY = kPlayerStartY;
    invulnTicks = 0;
    dashTicks = 0;
    dashCooldownTicks = 0;
    fireCooldownTicks = 0;
    lastDirX = 0.0f;
    lastDirY = -1.0f;

    boss = Boss{};
    boss.hp = 0.0f;
    boss.maxHp = kBossHp;
    playerBullets.clear();
    enemyBullets.clear();
    enemies.clear();

    rngState = seed;
    dashDirX_ = 0.0f;
    dashDirY_ = -1.0f;
    previousDash_ = false;
    previousBomb_ = false;
    scheduleEnabled_ = true;
    bossSpawned_ = false;
    elapsedTicks_ = 0;
    spawnCursor_ = 0;
}

std::uint64_t Game::hash() const {
    std::uint64_t h = 1469598103934665603ull;
    const auto mix = [&h](std::uint64_t value) {
        h ^= value;
        h *= 1099511628211ull;
    };

    mix(static_cast<std::uint64_t>(elapsedTicks_));
    mix(static_cast<std::uint64_t>(static_cast<int>(outcome)));
    mix(static_cast<std::uint64_t>(score));
    mix(static_cast<std::uint64_t>(grazeCount));
    mix(static_cast<std::uint64_t>(lives));
    mix(static_cast<std::uint64_t>(bombs));
    mix(static_cast<std::uint64_t>(shotsFired));
    mix(quantize(playerX));
    mix(quantize(playerY));
    mix(static_cast<std::uint64_t>(invulnTicks));
    mix(static_cast<std::uint64_t>(dashTicks));
    mix(static_cast<std::uint64_t>(dashCooldownTicks));
    mix(static_cast<std::uint64_t>(fireCooldownTicks));
    mix(quantize(lastDirX));
    mix(quantize(lastDirY));
    mix(quantize(dashDirX_));
    mix(quantize(dashDirY_));
    mix(static_cast<std::uint64_t>(previousDash_ ? 1 : 0));
    mix(static_cast<std::uint64_t>(previousBomb_ ? 1 : 0));
    mix(static_cast<std::uint64_t>(rngState));
    mix(static_cast<std::uint64_t>(scheduleEnabled_ ? 1 : 0));
    mix(static_cast<std::uint64_t>(bossSpawned_ ? 1 : 0));
    mix(static_cast<std::uint64_t>(boss.active ? 1 : 0));
    mix(static_cast<std::uint64_t>(boss.age));
    mix(quantize(boss.x));
    mix(quantize(boss.y));
    mix(quantize(boss.hp));
    mix(quantize(boss.maxHp));

    mix(static_cast<std::uint64_t>(playerBullets.size()));
    for (const PlayerBullet& bullet : playerBullets) {
        mix(quantize(bullet.x));
        mix(quantize(bullet.y));
        mix(quantize(bullet.vy));
        mix(static_cast<std::uint64_t>(bullet.ttl));
        mix(static_cast<std::uint64_t>(bullet.alive ? 1 : 0));
    }

    mix(static_cast<std::uint64_t>(enemyBullets.size()));
    for (const EnemyBullet& bullet : enemyBullets) {
        mix(quantize(bullet.x));
        mix(quantize(bullet.y));
        mix(quantize(bullet.vx));
        mix(quantize(bullet.vy));
        mix(static_cast<std::uint64_t>(bullet.grazed ? 1 : 0));
        mix(static_cast<std::uint64_t>(bullet.alive ? 1 : 0));
    }

    mix(static_cast<std::uint64_t>(enemies.size()));
    for (const Enemy& enemy : enemies) {
        mix(static_cast<std::uint64_t>(static_cast<int>(enemy.type)));
        mix(quantize(enemy.x));
        mix(quantize(enemy.y));
        mix(quantize(enemy.hp));
        mix(static_cast<std::uint64_t>(enemy.age));
        mix(static_cast<std::uint64_t>(enemy.fireCd));
        mix(static_cast<std::uint64_t>(enemy.alive ? 1 : 0));
    }

    return h;
}

int Game::stage() const {
    if (bossSpawned_ || elapsedTicks_ >= kBossSpawnTick) {
        return 4;
    }
    return 1 + elapsedTicks_ / 1800;
}

BossPhase Game::bossPhase() const {
    if (!boss.active) {
        return boss.hp <= 0.0f && bossSpawned_ ? BossPhase::Dead : BossPhase::Inactive;
    }
    if (boss.hp > boss.maxHp * 0.60f) {
        return BossPhase::One;
    }
    if (boss.hp > boss.maxHp * 0.30f) {
        return BossPhase::Two;
    }
    return BossPhase::Three;
}

void Game::setScheduleEnabled(bool enabled) {
    scheduleEnabled_ = enabled;
}

void Game::setElapsedTicks(int ticks) {
    elapsedTicks_ = std::max(0, std::min(ticks, kMaxTick));
    spawnCursor_ = 0;
    while (spawnCursor_ < kSpawnCount && kSpawns[spawnCursor_].tick <= elapsedTicks_) {
        ++spawnCursor_;
    }
}

void Game::spawnEnemy(EnemyType type, float x, float y) {
    Enemy enemy;
    enemy.type = type;
    enemy.x = x;
    enemy.y = y;
    enemy.baseX = x;
    enemy.baseY = y;
    enemy.maxHp = enemyMaxHp(type);
    enemy.hp = enemy.maxHp;
    enemy.fireCd = initialFireDelay(type);
    enemy.alive = true;
    enemies.push_back(enemy);
}

void Game::spawnEnemyBullet(float x, float y, float vx, float vy, float radius) {
    EnemyBullet bullet;
    bullet.x = x;
    bullet.y = y;
    bullet.vx = vx;
    bullet.vy = vy;
    bullet.radius = radius;
    bullet.grazed = false;
    bullet.alive = true;
    enemyBullets.push_back(bullet);
}

void Game::clearEnemies() {
    enemies.clear();
}

void Game::clearEnemyBullets() {
    enemyBullets.clear();
}

void Game::setInvulnerableTicks(int ticks) {
    invulnTicks = std::max(0, ticks);
}

void Game::setBoss(bool active, float hp) {
    boss = Boss{};
    boss.maxHp = std::max(kBossHp, hp > 0.0f ? hp : kBossHp);
    boss.hp = active ? hp : 0.0f;
    boss.x = 480.0f;
    boss.y = 115.0f;
    boss.active = active && hp > 0.0f;
    boss.age = 0;
    if (boss.active) {
        bossSpawned_ = true;
    }
}

void Game::applyBossDamage(float damage) {
    if (outcome != Outcome::Playing || !boss.active || damage <= 0.0f) {
        return;
    }
    boss.hp -= damage;
    if (boss.hp <= 0.0f) {
        boss.hp = 0.0f;
        boss.active = false;
        addScore(5000);
        outcome = Outcome::Won;
    }
}

void Game::applyPlayerDamageForTest() {
    if (outcome == Outcome::Playing) {
        applyPlayerHit();
    }
}

void Game::fireAimed(float x, float y, int count, float spread, float speed, float offset) {
    const float base = std::atan2(playerY - y, playerX - x) + offset;
    const float step = count > 1 ? spread / static_cast<float>(count - 1) : 0.0f;
    for (int i = 0; i < count; ++i) {
        const float angle = base - spread * 0.5f + step * static_cast<float>(i);
        spawnEnemyBullet(x, y, std::cos(angle) * speed, std::sin(angle) * speed, kBulletRadius);
    }
}

void Game::fireRing(float x, float y, int count, float speed, float offset) {
    const float step = 2.0f * kPi / static_cast<float>(count);
    for (int i = 0; i < count; ++i) {
        const float angle = offset + step * static_cast<float>(i);
        spawnEnemyBullet(x, y, std::cos(angle) * speed, std::sin(angle) * speed, kBulletRadius);
    }
}

void Game::fireEnemyPattern(Enemy& enemy) {
    switch (enemy.type) {
        case EnemyType::Drone:
            fireAimed(enemy.x, enemy.y, 3, 0.44f, 170.0f);
            break;
        case EnemyType::Turret: {
            const float offset = static_cast<float>(enemy.age % 120) * 0.004f;
            fireRing(enemy.x, enemy.y, 14, 140.0f, offset);
            break;
        }
        case EnemyType::Weaver:
            fireAimed(enemy.x, enemy.y, 5, 0.72f, 160.0f);
            break;
    }
}

void Game::step(const Input& input) {
    if (outcome != Outcome::Playing) {
        return;
    }

    ++elapsedTicks_;
    advanceSpawns();

    if (!bossSpawned_ && elapsedTicks_ >= kBossSpawnTick) {
        boss = Boss{};
        boss.maxHp = kBossHp;
        boss.hp = kBossHp;
        boss.x = 480.0f;
        boss.y = 115.0f;
        boss.active = true;
        boss.age = 0;
        bossSpawned_ = true;
    }

    stepPlayer(input);
    if (outcome == Outcome::Playing) {
        firePlayerShots();
        stepEnemies();
        stepBoss();
    }

    if (outcome == Outcome::Playing) {
        stepPlayerBullets();
    }

    if (outcome == Outcome::Playing) {
        bool playerHit = false;
        stepEnemyBullets(playerHit);
        if (playerHit) {
            applyPlayerHit();
        }
    }

    cleanup();

    if (outcome == Outcome::Playing && elapsedTicks_ >= kMaxTick) {
        outcome = Outcome::Lost;
    }

    previousDash_ = input.dash;
    previousBomb_ = input.bomb;
}

void Game::advanceSpawns() {
    while (spawnCursor_ < kSpawnCount && kSpawns[spawnCursor_].tick <= elapsedTicks_) {
        const SpawnEvent& event = kSpawns[spawnCursor_];
        if (scheduleEnabled_) {
            spawnEnemy(event.type, event.x, event.y);
        }
        ++spawnCursor_;
    }
}

void Game::stepPlayer(const Input& input) {
    const bool dashPressed = input.dash && !previousDash_;
    const bool bombPressed = input.bomb && !previousBomb_;

    if (invulnTicks > 0) {
        --invulnTicks;
    }
    if (dashCooldownTicks > 0) {
        --dashCooldownTicks;
    }
    if (fireCooldownTicks > 0) {
        --fireCooldownTicks;
    }

    float dx = (input.right ? 1.0f : 0.0f) - (input.left ? 1.0f : 0.0f);
    float dy = (input.down ? 1.0f : 0.0f) - (input.up ? 1.0f : 0.0f);
    if (dx != 0.0f || dy != 0.0f) {
        const float length = std::sqrt(dx * dx + dy * dy);
        dx /= length;
        dy /= length;
        lastDirX = dx;
        lastDirY = dy;
    }

    if (dashPressed && dashCooldownTicks == 0 && dashTicks == 0) {
        float dirX = dx;
        float dirY = dy;
        if (dirX == 0.0f && dirY == 0.0f) {
            dirX = lastDirX;
            dirY = lastDirY;
        }
        const float length = std::sqrt(dirX * dirX + dirY * dirY);
        if (length > 0.0f) {
            dirX /= length;
            dirY /= length;
        }
        dashDirX_ = dirX;
        dashDirY_ = dirY;
        dashTicks = kDashTicks;
        dashCooldownTicks = kDashCooldownTicks;
        invulnTicks = std::max(invulnTicks, 18);
    }

    if (dashTicks > 0) {
        playerX += dashDirX_ * kDashSpeed / static_cast<float>(kTickRate);
        playerY += dashDirY_ * kDashSpeed / static_cast<float>(kTickRate);
        --dashTicks;
    } else if (dx != 0.0f || dy != 0.0f) {
        const float speed = input.focus ? kFocusSpeed : kPlayerSpeed;
        playerX += dx * speed / static_cast<float>(kTickRate);
        playerY += dy * speed / static_cast<float>(kTickRate);
    }

    playerX = std::max(kPlayerMargin, std::min(kArenaW - kPlayerMargin, playerX));
    playerY = std::max(kPlayerMargin, std::min(kArenaH - kPlayerMargin, playerY));

    if (bombPressed && bombs > 0) {
        --bombs;
        clearEnemyBullets();
        invulnTicks = std::max(invulnTicks, kBombInvulnTicks);
        for (Enemy& enemy : enemies) {
            if (!enemy.alive) {
                continue;
            }
            enemy.hp -= kBombEnemyDamage;
            if (enemy.hp <= 0.0f) {
                enemy.alive = false;
                addScore(enemyScore(enemy.type));
            }
        }
        applyBossDamage(kBombBossDamage);
    }
}

void Game::firePlayerShots() {
    if (fireCooldownTicks > 0) {
        return;
    }
    PlayerBullet left;
    left.x = playerX - 6.0f;
    left.y = playerY - 16.0f;
    left.vy = -kShotSpeed;
    left.damage = kShotDamage;
    left.ttl = kShotTtlTicks;
    left.alive = true;
    playerBullets.push_back(left);

    PlayerBullet right = left;
    right.x = playerX + 6.0f;
    playerBullets.push_back(right);

    shotsFired += 2;
    fireCooldownTicks = kFireIntervalTicks;
}

void Game::stepEnemies() {
    for (Enemy& enemy : enemies) {
        if (!enemy.alive) {
            continue;
        }
        ++enemy.age;
        switch (enemy.type) {
            case EnemyType::Drone:
                enemy.y = std::min(enemy.baseY + 58.0f, enemy.baseY + enemy.age * 0.45f);
                enemy.x = enemy.baseX + std::sin(static_cast<float>(enemy.age) * 0.030f) * 20.0f;
                break;
            case EnemyType::Turret:
                enemy.x = enemy.baseX;
                enemy.y = enemy.baseY;
                break;
            case EnemyType::Weaver:
                enemy.x = enemy.baseX + std::sin(static_cast<float>(enemy.age) * 0.025f) * 110.0f;
                enemy.y = enemy.baseY + std::cos(static_cast<float>(enemy.age) * 0.040f) * 18.0f;
                break;
        }

        if (enemy.fireCd > 0) {
            --enemy.fireCd;
        }
        if (enemy.fireCd == 0) {
            fireEnemyPattern(enemy);
            switch (enemy.type) {
                case EnemyType::Drone:
                    enemy.fireCd = 90;
                    break;
                case EnemyType::Turret:
                    enemy.fireCd = 120;
                    break;
                case EnemyType::Weaver:
                    enemy.fireCd = 80;
                    break;
            }
        }
    }
}

void Game::stepBoss() {
    if (!boss.active) {
        return;
    }
    ++boss.age;
    boss.x = 480.0f + std::sin(static_cast<float>(boss.age) * 0.020f) * 80.0f;
    boss.y = 115.0f + std::cos(static_cast<float>(boss.age) * 0.030f) * 12.0f;
    fireBossPattern();
}

void Game::fireBossPattern() {
    const BossPhase phase = bossPhase();
    if (phase == BossPhase::One) {
        if (boss.age % 70 == 0) {
            fireAimed(boss.x, boss.y, 5, 0.64f, 190.0f);
        }
    } else if (phase == BossPhase::Two) {
        if (boss.age % 90 == 0) {
            fireRing(boss.x, boss.y, 16, 150.0f, static_cast<float>(boss.age) * 0.004f);
        }
        if (boss.age % 90 == 45) {
            fireAimed(boss.x, boss.y, 5, 0.72f, 195.0f);
        }
    } else if (phase == BossPhase::Three) {
        if (boss.age % 70 == 0) {
            fireRing(boss.x, boss.y, 24, 155.0f, static_cast<float>(boss.age) * 0.006f);
        }
        if (boss.age % 35 == 17) {
            fireAimed(boss.x, boss.y, 7, 0.84f, 200.0f);
        }
    }
}

void Game::stepPlayerBullets() {
    for (PlayerBullet& bullet : playerBullets) {
        if (!bullet.alive) {
            continue;
        }
        bullet.y += bullet.vy / static_cast<float>(kTickRate);
        --bullet.ttl;
        if (bullet.ttl <= 0 || bullet.y < -20.0f) {
            bullet.alive = false;
            continue;
        }

        if (boss.active) {
            const float dx = bullet.x - boss.x;
            const float dy = bullet.y - boss.y;
            const float radius = kBossBodyRadius + 2.0f;
            if (dx * dx + dy * dy <= radius * radius) {
                bullet.alive = false;
                applyBossDamage(bullet.damage);
                if (outcome != Outcome::Playing) {
                    return;
                }
                continue;
            }
        }

        for (Enemy& enemy : enemies) {
            if (!enemy.alive) {
                continue;
            }
            const float dx = bullet.x - enemy.x;
            const float dy = bullet.y - enemy.y;
            const float radius = kEnemyBodyRadius + 2.0f;
            if (dx * dx + dy * dy <= radius * radius) {
                bullet.alive = false;
                enemy.hp -= bullet.damage;
                if (enemy.hp <= 0.0f) {
                    enemy.alive = false;
                    addScore(enemyScore(enemy.type));
                }
                break;
            }
        }
    }
}

void Game::stepEnemyBullets(bool& playerHit) {
    for (EnemyBullet& bullet : enemyBullets) {
        if (!bullet.alive) {
            continue;
        }
        bullet.x += bullet.vx / static_cast<float>(kTickRate);
        bullet.y += bullet.vy / static_cast<float>(kTickRate);
        if (bullet.x < -30.0f || bullet.x > kArenaW + 30.0f || bullet.y < -30.0f ||
            bullet.y > kArenaH + 30.0f) {
            bullet.alive = false;
            continue;
        }

        const float dx = bullet.x - playerX;
        const float dy = bullet.y - playerY;
        const float distanceSquared = dx * dx + dy * dy;
        const float hitRadius = kPlayerHitRadius + bullet.radius;
        const float grazeRadius = kGrazeRadius + bullet.radius;

        if (invulnTicks == 0 && distanceSquared <= hitRadius * hitRadius) {
            bullet.alive = false;
            playerHit = true;
            break;
        }
        if (!bullet.grazed && distanceSquared <= grazeRadius * grazeRadius) {
            bullet.grazed = true;
            ++grazeCount;
            addScore(50);
        }
    }
}

void Game::applyPlayerHit() {
    if (lives > 0) {
        --lives;
    }
    invulnTicks = 90;

    for (EnemyBullet& bullet : enemyBullets) {
        if (!bullet.alive) {
            continue;
        }
        const float dx = bullet.x - playerX;
        const float dy = bullet.y - playerY;
        if (dx * dx + dy * dy <= kHitClearRadius * kHitClearRadius) {
            bullet.alive = false;
        }
    }

    if (lives == 0) {
        outcome = Outcome::Lost;
    }
}

void Game::cleanup() {
    playerBullets.erase(
        std::remove_if(playerBullets.begin(), playerBullets.end(),
                       [](const PlayerBullet& bullet) { return !bullet.alive; }),
        playerBullets.end());
    enemyBullets.erase(
        std::remove_if(enemyBullets.begin(), enemyBullets.end(),
                       [](const EnemyBullet& bullet) { return !bullet.alive; }),
        enemyBullets.end());
    enemies.erase(
        std::remove_if(enemies.begin(), enemies.end(),
                       [](const Enemy& enemy) { return !enemy.alive; }),
        enemies.end());
}

void Game::addScore(int amount) {
    const int maximum = std::numeric_limits<int>::max();
    if (amount > 0 && score <= maximum - amount) {
        score += amount;
    } else if (amount > 0) {
        score = maximum;
    }
}

}  // namespace gaplight
