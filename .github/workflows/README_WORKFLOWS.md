# Workflows

Build Windows applications
          ↓
Create NSIS installer
          ↓
Sign and verify installer
          ↓
Copy installer with architecture-specific filename
          ↓
Upload EXE with archive: false (prevents GH's automatic wrap of .exe's in .zip files)
          ↓
Download EXE → Run installer

- [CI](ci.yml): Linux tests and Linux/macOS/Windows builds run in parallel on PRs.
- Pushes to `develop`, `feat-*` and `feat/**` build artifacts. Pushes to `feat/**` also run the full Linux test suite. macOS and Windows x64 run the native MCP tests against the deployed binaries. Both Windows builds check for the companion before packaging. Monday 01:30 UTC and manual runs on `develop` publish releases.
- Pushes to `feat/**` use the macOS 26 Intel runner to avoid ARM64 queue shortages. Pull requests and releases use macOS 26 ARM64. Both builds verify that the application and MCP companion contain x86_64 and arm64 binaries.
- macOS and Windows builds are signed when signing secrets are available. Fork PR builds are unsigned.
- [Weblate](auto-merge-weblate.yml): automatic approval/merge; Linux tests only, no artifacts.
- Manual [Doxygen](builddocs.yml) runs build Doxygen 1.9.6 docs and deploy them to `gh-pages` under `docs/`. The [CI](ci.yml) `document` job runs the same steps on pushes to `develop` and `feat-*`, scheduled runs and release runs. Branches matching `feat/**` only build and test on push.
- [Actions Storage Cleanup](actions-cleanup.yml): Sunday 00:00 UTC and manual runs delete completed workflow runs, with their logs and artifacts, older than 90 days. One run deletes at most 900 runs.

For integration testing, see the [PR template](../PULL_REQUEST_TEMPLATE.md).
