# Orange Engine

Motor + editor de jogos 2D nativo (luta e plataforma) para Windows e Linux, em C++20.

## Status

Fases 1-10 completas. Combat: golpes cuerpo a cuerpo com hitbox na frente da entidade, dano, hitstun, knockback e vida por personagem (tecla J no playtest); vida persistida no JSON. Smoke test valida acertos, miss e roundtrip.

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Requer CMake 3.20+ e um compilador C++20. O glfw é baixado automaticamente via FetchContent.

## CI

Build automático no GitHub Actions para Ubuntu e Windows (`.github/workflows/ci.yml`).
