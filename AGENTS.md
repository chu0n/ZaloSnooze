# Repository rules

## Releases

- Semantic Versioning: patch for fixes, minor for features, major for breaking changes.
- The version lives in `CMakeLists.txt`. A tag must match it, and `CHANGELOG.md` must have a `## <version>` section — that section becomes the release notes.
- Never push, tag, or publish without the maintainer's request.

## Code

- Read `docs/DEVELOPMENT.md` first.
- Keep it small. Prefer deleting code over adding an option, and keep the app a one-shot helper.
- Keep the x86 build, the installed/portable marker, and startup ownership intact.
- Run `.dev/build.ps1` and `.dev/test.ps1` before committing.
- No build output, release binaries, personal settings, logs, or scratch files in Git.
