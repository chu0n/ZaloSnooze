# Repository rules

## Version and release policy

- Version 1.0.0 is published; the initial-upload freeze is over.
- Use Semantic Versioning: patch for compatible fixes, minor for compatible features, major for breaking changes.
- Update `CHANGELOG.md` and run the tests before a release. Tags must match the version in `CMakeLists.txt`.
- Never push, tag, or publish without the maintainer's request.

## Development

- Read `docs/DEVELOPMENT.md` first.
- Keep the native x86 build, the installed/portable storage marker, and startup ownership intact.
- Prefer deleting code over adding options. Keep the app a one-shot helper.
- Run `.dev/build.ps1` and `.dev/test.ps1` before committing.
- Do not commit build output, release binaries, personal configuration, logs, or temporary files.
