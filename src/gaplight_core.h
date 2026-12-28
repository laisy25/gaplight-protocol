#pragma once

#include <cstdint>
#include <vector>

namespace gaplight {

constexpr int kTickRate = 60;
constexpr float kArenaW = 960.0f;
constexpr float kArenaH = 540.0f;
constexpr float kPlayerMargin = 12.0f;
constexpr float kPlayerStartX = 480.0f;
constexpr float kPlayerStartY = 470.0f;
constexpr float kPlayerSpeed = 300.0f;
constexpr float kFocusSpeed = 150.0f;
constexpr float kDashSpeed = 900.0f;
constexpr int kDashTicks = 12;
constexpr int kDashCooldownTicks = 66;
constexpr int kFireIntervalTicks = 6;
constexpr float kShotSpeed = 720.0f;
constexpr int kShotTtlTicks = 100;
constexpr float kShotDamage = 2.0f;
constexpr float kPlayerHitRadius = 3.0f;
constexpr float kGrazeRadius = 18.0f;
constexpr float kBossHp = 1200.0f;
constexpr int kBossSpawnTick = 5400;   // 90 seconds
constexpr int kMaxTick = 10800;        // 180 seconds
constexpr int kBombInvulnTicks = 60;
constexpr float kBombBossDamage = 80.0f;
constexpr float kBombEnemyDamage = 30.0f;

enum class Outcome {
    Playing,
    Won,
    Lost,
};

enum class EnemyType {
    Drone,
    Turret,
    Weaver,
};

enum class BossPhase {
    Inactive,
    One,
    Two,
    Three,
    Dead,
};

struct Input {
    bool up = false;
    bool down = false;
    bool left = false;
    bool right = false;
    bool focus = false;
    bool dash = false;
    bool bomb = false;
};

struct PlayerBullet {
    float x = 0.0f;
    float y = 0.0f;
    float vy = 0.0f;
    float damage = kShotDamage;
    int ttl = kShotTtlTicks;
    bool alive = true;
};

struct EnemyBullet {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float radius = 5.0f;
    bool grazed = false;
    bool alive = true;
};

struct Enemy {
    EnemyType type = EnemyType::Drone;
    float x = 0.0f;
    float y = 0.0f;
    float baseX = 0.0f;
    float baseY = 0.0f;
    float hp = 0.0f;
    float maxHp = 0.0f;
    int age = 0;
    int fireCd = 0;
    bool alive = true;
};

struct Boss {
    bool active = false;
    float x = 480.0f;
    float y = 115.0f;
    float hp = 0.0f;
    float maxHp = kBossHp;
    int age = 0;
};

struct SpawnEvent {
    int tick = 0;
    EnemyType type = EnemyType::Drone;
    float x = 0.0f;
    float y = 0.0f;
};

// Engine-independent rules kernel for the bid prototype. The final Unreal
// project will compile this same C++17 source (or an equivalent port) and
// drive it from a single UE actor at 60 Hz with no engine dependencies in
// the rule layer.
class Game {
public:
    Game();

    void reset(uint32_t seed = 0x51A7u);
    void step(const Input& input);

    // Simulation helpers used by the executable acceptance tests and by the
    // final UE actor's debug/test harness. They are deterministic.
    void setScheduleEnabled(bool enabled);
    void setElapsedTicks(int ticks);
    void spawnEnemy(EnemyType type, float x, float y);
    void spawnEnemyBullet(float x, float y, float vx, float vy, float radius = 5.0f);
    void clearEnemies();
    void clearEnemyBullets();
    void setInvulnerableTicks(int ticks);
    void setBoss(bool active, float hp = kBossHp);
    void applyBossDamage(float damage);
    void applyPlayerDamageForTest();

    std::uint64_t hash() const;

    int elapsedTicks() const { return elapsedTicks_; }
    int stage() const;
    BossPhase bossPhase() const;
    bool bossSpawned() const { return bossSpawned_; }

    int score = 0;
    int grazeCount = 0;
    int lives = 3;
    int bombs = 3;
    int shotsFired = 0;
    Outcome outcome = Outcome::Playing;

    float playerX = kPlayerStartX;
    float playerY = kPlayerStartY;
    int invulnTicks = 0;
    int dashTicks = 0;
    int dashCooldownTicks = 0;
    int fireCooldownTicks = 0;
    float lastDirX = 0.0f;
    float lastDirY = -1.0f;

    Boss boss;
    std::vector<PlayerBullet> playerBullets;
    std::vector<EnemyBullet> enemyBullets;
    std::vector<Enemy> enemies;

    // Deterministic RNG state (kept in the hash so future palette/shot jitter
    // cannot silently break replay determinism).
    uint32_t rngState = 0x51A7u;

private:
    void advanceSpawns();
    void stepPlayer(const Input& input);
    void firePlayerShots();
    void stepEnemies();
    void fireEnemyPattern(Enemy& enemy);
    void fireAimed(float x, float y, int count, float spread, float speed, float offset = 0.0f);
    void fireRing(float x, float y, int count, float speed, float offset = 0.0f);
    void stepBoss();
    void fireBossPattern();
    void stepPlayerBullets();
    void stepEnemyBullets(bool& playerHit);
    void applyPlayerHit();
    void cleanup();
    void addScore(int amount);

    float dashDirX_ = 0.0f;
    float dashDirY_ = -1.0f;
    bool previousDash_ = false;
    bool previousBomb_ = false;
    bool scheduleEnabled_ = true;
    bool bossSpawned_ = false;
    int elapsedTicks_ = 0;
    std::size_t spawnCursor_ = 0;
};

}  // namespace gaplight
