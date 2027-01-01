# Orange Engine

Motor + editor de jogos 2D nativo (luta e plataforma) para Windows e Linux, em C++20.

## Status

Fases 1-9 completas. Special Triggers: cada personagem (entity) tem SpecialMove proprio (clip do golpe, triggerTime, clip de fundo, freeze) com gatilho automatico no playtest quando a animacao especial alcanca o tempo de disparo; painel Personagem por entidade e persistencia no JSON.

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Requer CMake 3.20+ e um compilador C++20. O glfw é baixado automaticamente via FetchContent.

## CI

Build automático no GitHub Actions para Ubuntu e Windows (`.github/workflows/ci.yml`).
