# Orange Engine

Motor + editor de jogos 2D nativo (luta e plataforma) para Windows e Linux, em C++20.

## Status

Fases 1-11 completas. IA basica: entidades com aiControlled aproximam do player e atacam no alcance com cooldown; toggle no painel Personagem e persistencia no JSON. Smoke test valida aproximacao, ataque e roundtrip.

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Requer CMake 3.20+ e um compilador C++20. O glfw é baixado automaticamente via FetchContent.

## CI

Build automático no GitHub Actions para Ubuntu e Windows (`.github/workflows/ci.yml`).
