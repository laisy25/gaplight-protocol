# GAPLIGHT PROTOCOL — rule kernel specification (prototype)

This file locks the numeric rules exercised by `tests/tests.cpp`. The final
Unreal 5.4.4 project will use the same constants and the same 60 Hz step.

## Arena and clock

- 960 x 540 logical units, origin at top-left, +x right, +y down.
- 60 Hz fixed step; 10800 ticks (180 s) hard cap.
- Player spawns at (480, 470), clamped to a 12-unit margin on all sides.
- The run starts in `Playing`; it ends only as `Won` (boss destroyed) or
  `Lost` (lives reach 0 or the 180 s cap expires).

## Player

| Rule | Value | Test |
| --- | --- | --- |
| Normal speed | 300 units/s, diagonal normalised | `normal_movement`, `diagonal_normalization` |
| Focus speed (`Shift`) | 150 units/s | `focus_movement` |
| Dash (`Space`) | 12 ticks at 900 units/s = 180 units; 18 i-frames; 66-tick cooldown | `dash` |
| Auto-fire | 2 upward shots every 6 ticks; 720 units/s; 2 damage; 100-tick life | `auto_fire_cadence` |
| Hit radius | 3 units; one hit removes one of 3 lives; 90 i-frames; clears bullets within 150 units | `hit_and_invulnerability` |
| Graze radius | 18 units plus bullet radius; 50 points; each bullet once | `graze_once` |
| Bomb (`Q`) | 3 charges; clears all enemy bullets; 60 i-frames; 30 enemy damage; 80 boss damage | `bomb` |

## Enemies, waves and boss

- Three sectors of 30 s each; 19 spawn batches at fixed ticks. Spawns are
  deterministic and use no wall-clock, frame-rate, or unseeded random state.
- Drone: 40 HP, 100 points, aimed 3-fan every 90 ticks at 170 units/s.
- Turret: 90 HP, 250 points, 14-way ring every 120 ticks at 140 units/s.
- Weaver: 60 HP, 150 points, swaying aimed 5-fan every 80 ticks at 160 units/s.
- Boss spawns at tick 5400 (90 s) with 1200 HP and 5000 points. Its phases
  switch at 60% and 30% HP:
  - Phase 1: 5-way aimed fan every 70 ticks.
  - Phase 2: 16-way ring every 90 ticks plus 5-way aimed fan.
  - Phase 3: 24-way ring every 70 ticks plus 7-way aimed fan every 35 ticks.
- Player bullets can damage enemies and the boss; a boss at 0 HP sets the
  outcome to `Won`. A surviving boss at tick 10800 sets `Lost`.

## Determinism and evidence

`Game::hash()` covers clock, outcome, score, lives, bombs, player timers and
position, RNG state, boss, every live shot, every live enemy bullet, and every
live enemy. `testDeterminism` runs two instances with the same seed and a
600-tick input stream and compares the hash plus score, graze count, and
position.

Executed on 2026-12-29 with MinGW-w64 g++ 8.1.0, Windows 11 x64:

```
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -I src tests/tests.cpp src/gaplight_core.cpp -o gaplight_tests.exe
./gaplight_tests.exe
RESULT: 16 passed, 0 failed, 16 total
```

The output is retained under `evidence/`. This prototype verifies the rule
kernel and executable test design only. It does not contain Unreal code, and
no Unreal Editor compile, PIE run, screenshot, or package has been performed.
