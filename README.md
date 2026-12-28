# GAPLIGHT PROTOCOL — bid-stage rule-kernel prototype

This repository is the **verification prototype** for a complete Unreal
5.4.4 top-down bullet-hell task package. It is not the final Unreal project.
It contains a deterministic, engine-independent C++17 rule kernel and a
native executable test suite, so the core numbers can be checked before the
Unreal layer is built.

## Scope in this repository

- `src/gaplight_core.h` / `src/gaplight_core.cpp` — 60 Hz rules: player
  movement/focus/dash, auto-fire, 3 lives, 3 bombs, graze scoring, 3 enemy
  types, 19 fixed spawn batches, a 1200 HP three-phase boss, win/loss/timeout.
- `tests/tests.cpp` — 16 executable checks (movement, focus, diagonal
  normalisation, clamp, dash timing/cooldown, fire cadence, hit/i-frames,
  graze-once, bomb clear, enemy kill score, boss phase bullets, boss death,
  boss spawn tick, timeout, 600-tick deterministic hash).
- `RULES.md` — locked numbers and test coverage.
- `evidence/` — compiler log and the actual 16/16 run.
- `bin/gaplight_tests.exe` — built Windows x64 executable for the above.

## Reproduce

Requires Windows x64 and MinGW-w64 g++ 8.1.0 or newer. No network, package
manager, or Unreal installation is needed for this prototype.

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -I src tests/tests.cpp src/gaplight_core.cpp -o bin/gaplight_tests.exe
.\bin\gaplight_tests.exe
# expect: RESULT: 16 passed, 0 failed, 16 total; exit code 0
```

The run on 2026-12-29 produced zero warnings and 16/16 passing checks; see
`evidence/compile.txt` and `evidence/native_tests.txt`.

## What is deliberately not here yet

- No Unreal project, gameplay actor, HUD, input layer, stage data assets, or
  packaged build. The final package will add `starter/`, `reference/`,
  `task/`, `runtime/`, `docs/`, and the acceptance matrix under a UE 5.4.4
  C++ project.
- No claim of Unreal compilation or PIE verification. The authoring machine
  had no Unreal Engine installation. That verification is a post-award gate
  and must be reported honestly.
- No third-party art, fonts, audio, libraries, real data, or credentials.
  All current content is original. Code is MIT; documentation is CC BY 4.0.
