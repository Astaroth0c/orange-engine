# Orange Engine

Motor + editor de jogos 2D nativo (luta e plataforma) para Windows e Linux, em C++20.

## Status

Fase 3 — Orange Assets: importacao de imagens (stb_image + OpenCV opcional para formatos extras), fatiamento de spritesheets, trim de transparencias e pack de atlas. Smoke test valida o pipeline completo.

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Requer CMake 3.20+ e um compilador C++20. O glfw é baixado automaticamente via FetchContent.

## CI

Build automático no GitHub Actions para Ubuntu e Windows (`.github/workflows/ci.yml`).
