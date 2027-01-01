# Orange Engine

Motor + editor de jogos 2D nativo (luta e plataforma) para Windows e Linux, em C++20.

## Status

Fase 4 — Orange Editor: cenario com grid, importacao por drag-and-drop, asset browser com arrastar-para-o-cenario, selecao/mover/rotacionar/escalar sprites e projeto salvo em JSON. Smoke test valida o roundtrip salvar/carregar.

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Requer CMake 3.20+ e um compilador C++20. O glfw é baixado automaticamente via FetchContent.

## CI

Build automático no GitHub Actions para Ubuntu e Windows (`.github/workflows/ci.yml`).
