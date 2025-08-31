# Step 0 — Project Bootstrap & Guardrails

This step sets the foundation so every stack can build/test consistently and contributors can move fast without chaos.

## Delivered
- Monorepo layout: `desktop/`, `web/`, `engine/`, `backend/`, `scripts/`, `ops/`
- Coding standards & formatters:
  - C++: `.clang-format`, `.clang-tidy`
  - Python: black + ruff (backend), pytest
  - TypeScript: eslint + prettier, vitest
- CI pipeline (build + test + checks for all stacks):
  - Backend: pytest, ruff, black, pip-audit
  - Engine/Desktop: CMake builds, CTest, clang-format check, clang-tidy (best-effort)
  - Web: lint, prettier check, vitest, pnpm audit (best-effort)
- Governance & docs: `CONTRIBUTING.md`, ADR template (`docs/adr/0000-template.md`), issue templates
- Release process: `ops/release-channels.md` (alpha/beta/stable; semantic versioning)

## What this enables
- Consistent style and checks across C++/Python/TypeScript
- Deterministic, green CI builds for any change across stacks
- Quick onboarding with clear contribution and ADR processes
- Early detection of quality/security issues (linters, formatters, audits)

## Definition of Done (Validated)
- A trivial change triggers CI to build and test backend, engine, desktop, and web jobs
- Style checks run and pass (or fail fast) per language
