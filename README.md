# GD Infinity

GD Infinity is an Android64 Geode mod project intended to grow into an AI-assisted Geometry Dash level creator.

## Current status

This repository is an early build scaffold. It currently contains a minimal Geode entry point and a GitHub Actions workflow for an Android64 build. It does **not** yet generate levels, call an AI provider, create native gameplay objects, or provide a finished in-game editor UI.

## Build

Push to `main` or use **Actions → Build GD Infinity (Android64) → Run workflow**. A successful run uploads a `GD-Infinity-Android64` artifact containing the `.geode` file.

## Planned engineering milestones

1. Verify SDK and Android64 compilation against the target Geometry Dash version.
2. Add a safe level-data model and native Geometry Dash object serialization.
3. Add configurable AI-provider settings and secure key handling.
4. Implement generation, validation, preview, and editable level export.
5. Add structure library, music/sync tools, and performance profiling.

No feature will be marked complete until it is implemented and tested.
