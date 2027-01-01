# Orange Engine

Motor + editor de jogos 2D nativo (luta e plataforma) para Windows e Linux, em C++20.

## Status

Fase 8 — Orange Updater: modulo de update (semver, manifest JSON, SHA-256 proprio, validacao e aplicacao com backup) + download via curl; CI de release gera instaladores (Inno Setup no Windows, deb no Linux) e manifest release.json a cada tag v*.

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Requer CMake 3.20+ e um compilador C++20. O glfw é baixado automaticamente via FetchContent.

## CI

Build automático no GitHub Actions para Ubuntu e Windows (`.github/workflows/ci.yml`).
