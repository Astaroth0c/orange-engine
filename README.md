# Orange Engine

Motor + editor de jogos 2D nativo (luta e plataforma) para Windows e Linux, em C++20.

## Status

Fase 2 — Orange UI: immediate-mode custom desenhado via RHI (panels arrastaveis com docking nas bordas, botoes, texto via stb_truetype, drag-and-drop de arquivos). Smoke test atualizado.

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Requer CMake 3.20+ e um compilador C++20. O glfw é baixado automaticamente via FetchContent.

## CI

Build automático no GitHub Actions para Ubuntu e Windows (`.github/workflows/ci.yml`).
