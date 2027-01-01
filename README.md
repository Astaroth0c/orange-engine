# Orange Engine

Motor + editor de jogos 2D nativo (luta e plataforma) para Windows e Linux, em C++20.

## Status

Fase 7 — Orange Audio: IAudioEngine + miniaudio (samples, volume master), hooks de som no editor (click, import, jump) com arquivos em sounds/. Smoke test valida decodificacao de WAV gerado e playback quando ha device.

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Requer CMake 3.20+ e um compilador C++20. O glfw é baixado automaticamente via FetchContent.

## CI

Build automático no GitHub Actions para Ubuntu e Windows (`.github/workflows/ci.yml`).
