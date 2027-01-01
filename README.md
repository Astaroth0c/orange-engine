# Orange Engine

Motor + editor de jogos 2D nativo (luta e plataforma) para Windows e Linux, em C++20.

## Status

Fase 5 — Animação: clips com frames (região do spritesheet + duração), sampling com loop, painel de animação no editor (criar clip de asset 32px, aplicar à entidade, preview) e persistência no projeto JSON. Smoke test valida sampling e roundtrip.

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Requer CMake 3.20+ e um compilador C++20. O glfw é baixado automaticamente via FetchContent.

## CI

Build automático no GitHub Actions para Ubuntu e Windows (`.github/workflows/ci.yml`).
