# Orange Engine

Motor + editor de jogos 2D nativo (luta e plataforma) para Windows e Linux, em C++20.

## Status

Fase 1 — RHI (`IRenderBackend`) + backend OpenGL 3.3 com loader proprio e smoke test (`--smoke-test`, executa no CI Linux via xvfb+Mesa).

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Requer CMake 3.20+ e um compilador C++20. O glfw é baixado automaticamente via FetchContent.

## CI

Build automático no GitHub Actions para Ubuntu e Windows (`.github/workflows/ci.yml`).
