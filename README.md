# Orange Engine

Motor + editor de jogos 2D nativo (luta e plataforma) para Windows e Linux, em C++20.

## Status

Fases 1-8 completas (fundacao, RHI, UI, assets, editor, animacao, fisica, audio, updater). Super Background (orange_fx): camada fullscreen animada com super freeze e triggers no playtest, painel no editor e persistencia JSON.

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Requer CMake 3.20+ e um compilador C++20. O glfw é baixado automaticamente via FetchContent.

## CI

Build automático no GitHub Actions para Ubuntu e Windows (`.github/workflows/ci.yml`).
