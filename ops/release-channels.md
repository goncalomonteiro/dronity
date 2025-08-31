# Release Channels

- Channels: alpha, beta, stable
- Semantic versioning: MAJOR.MINOR.PATCH
- Tagging: create `vX.Y.Z` annotated tags
- Branch strategy:
  - `main`: stable-ready; protected
  - `release/*`: staging for beta; bugfixes only
  - `feat/*`: feature work; PRs to main

## Process
1. Merge features to `main` behind flags when needed.
2. Cut `release/X.Y` branch.
3. Tag `vX.Y.0-betaN` on release branch for beta rollout.
4. After validation, tag `vX.Y.0` and merge back to `main`.
