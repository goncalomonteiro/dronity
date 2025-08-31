# Dronity Monorepo

Cross-platform choreography system for drone shows: desktop + web + backend + engine.

Directories:
- `/desktop` – Desktop app (placeholder for now)
- `/engine` – C++ core engine (minimal lib + tests)
- `/backend` – FastAPI service (health endpoint + tests)
- `/web` – React/TypeScript app (Vite + tests)
- `/scripts` – Utility scripts
- `/ops` – Ops tooling and infra configs

Getting started:
- See `backend/README.md`, `engine/README.md`, `desktop/README.md`, `web/README.md` for stack-specific setup.
- CI builds and tests all stacks on push.

Contributing:
- See `CONTRIBUTING.md` and `docs/adr/` for decision records.
