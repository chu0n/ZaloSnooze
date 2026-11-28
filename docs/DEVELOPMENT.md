# Build and package ZaloSnooze

[English README](../README.en.md) · [Tiếng Việt](../README.md)

## Tools

Use Windows with an interactive desktop. Install [MSYS2](https://www.msys2.org/) and add the **MINGW32** packages:

```bash
pacman -S --needed mingw-w64-i686-gcc mingw-w64-i686-cmake mingw-w64-i686-ninja
```

UCRT64 builds x64 and cannot produce this project's x86 executable. Install [Inno Setup 6](https://jrsoftware.org/isinfo.php) for the installer. None of these tools ship with the app.

## Build and test

```powershell
.\.dev\build.ps1 -Msys2Root 'C:\msys64'
.\.dev\test.ps1 -Msys2Root 'C:\msys64'
```

The test run is the native state suite plus one GUI smoke check. Build output stays in `.dev/build/` and is ignored by Git.

## Package

```powershell
.\.dev\package.ps1 -Msys2Root 'C:\msys64'
```

| File | Contents |
| --- | --- |
| `ZaloSnooze-<version>-Setup.exe` | Installer with the x86 app and its MIT license |
| `ZaloSnooze-<version>-Portable-x86.zip` | x86 app, default INI, portable guide, and MIT license |

Both land in `.dev/release/`. Pass `-InnoCompiler` if `ISCC.exe` is not found.

## Publish

Push a tag that matches `CMakeLists.txt`:

```powershell
git tag -a v1.0.1 -m "ZaloSnooze 1.0.1"
git push origin v1.0.1
```

GitHub Actions builds, tests, packages, and publishes the release with generated notes. Pushes to `main` and pull requests only build and test. `CMakeLists.txt` is the single source of truth for the version; see [repository rules](../AGENTS.md).

## How the app is put together

- `src/core.*` reads and writes settings, resolves Zalo paths, and tracks window state.
- `src/watcher.cpp` observes matching processes and windows once, then hides Zalo or minimizes it to the taskbar.
- `src/startup.*` owns the `Run` value and its Windows approval record for this copy only. It also finds Zalo's own `Run` entries (press the button to be offered disabling them) and waits for the first Internet connection before a sign-in launch.
- `src/gui.cpp` is the native settings window, menus, and About box.
- Settings live beside the executable, or in Local AppData when an `installed.ini` marker is present.

Commands: `--settings` opens the window, `--run` watches once, `--startup` is the sign-in entry, `--enable-startup` runs setup, `--uninstall-user` removes this copy's startup registration.

## Artwork

See [assets](assets/README.md) for the sources and the two render scripts.
