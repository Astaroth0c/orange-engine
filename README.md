# Orange Engine

Motor + editor de jogos 2D nativo (luta e plataforma) para Windows e Linux, em C++20.

## Status

Fase 6 — Orange Physics: fisica 2D propria atras de IPhysicsWorld (corpos dynamic/kinematic/static, colliders AABB/circulo, gravidade, impulse solver com restitution/friction) + character controller (mover/pular) e playtest no editor. Smoke test valida queda/colisao com chaõ e pulo.

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Requer CMake 3.20+ e um compilador C++20. O glfw é baixado automaticamente via FetchContent.

## CI

Build automático no GitHub Actions para Ubuntu e Windows (`.github/workflows/ci.yml`).
