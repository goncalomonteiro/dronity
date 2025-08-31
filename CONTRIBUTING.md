# Contributing Guide

- One formatter/linter per language:
  - C++: clang-format; CMake + CTest for builds/tests
  - Python: black + ruff; pytest
  - TypeScript: eslint + prettier; vitest
- Pre-commit style: run formatters locally before PRs.
- Write ADRs for non-trivial decisions under `docs/adr/`.
- CI must be green: build + unit tests across all stacks.
- Use conventional commits; semantic version tags on releases.
