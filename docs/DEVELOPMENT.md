# Build and release ZaloSnooze

[English README](../README.en.md) · [Tiếng Việt](../README.md)

## What you need

Windows with an interactive desktop, [MSYS2](https://www.msys2.org/) with the **MINGW32** toolchain, and [Inno Setup 6](https://jrsoftware.org/isinfo.php) for the installer:

```bash
pacman -S --needed mingw-w64-i686-gcc mingw-w64-i686-cmake mingw-w64-i686-ninja
```

UCRT64 builds x64 and cannot produce this x86 executable. None of these tools ship with the app.

## Build and test

```powershell
.\.dev\build.ps1 -Msys2Root 'C:\msys64'
.\.dev\test.ps1  -Msys2Root 'C:\msys64'
```

The tests are the native state suite plus one GUI smoke check, about two seconds together. Output stays in `.dev/build/`, which Git ignores.

## Package

```powershell
.\.dev\package.ps1 -Msys2Root 'C:\msys64'
```

| File | Contents |
| --- | --- |
| `ZaloSnooze-<version>-Setup.exe` | Installer with the x86 app and the MIT license |
| `ZaloSnooze-<version>-Portable-x86.zip` | App, default INI, portable guide, MIT license |

Both go to `.dev/release/`. Pass `-InnoCompiler` if `ISCC.exe` is not on the PATH.

## Release

1. Bump the version in `CMakeLists.txt` and give it a `## <version>` section in `CHANGELOG.md`. That section becomes the release notes.
2. Run the build and the tests.
3. Tag and push. The workflow builds, tests, packages, and publishes:

```powershell
git tag -a v1.1.0 -m "ZaloSnooze 1.1.0"
git push origin v1.1.0
```

Pushes to `main` and pull requests only build and test. The tag workflow refuses to run when `CHANGELOG.md` has no section for the tag, and it never replaces an existing release.

`CMakeLists.txt` is the only place the version lives: the executable, the installer, and the packages read it from there. See [repository rules](../AGENTS.md).

## How the pieces fit

| File | Job |
| --- | --- |
| `src/core.*` | Settings, Zalo discovery, storage identity, window state |
| `src/watcher.cpp` | One observation of Zalo: hide to tray or minimize to taskbar |
| `src/startup.*` | `Run` value, Windows approval record, the backup of Zalo's own startup entries |
| `src/update.*` | GitHub release check, download, SHA-256 check, installer launch |
| `src/gui.cpp` | Settings window, menus, About, prompts |
| `src/main.cpp` | Command routing and the top-level error box |

Settings live beside the executable, or in Local AppData when the `installed.ini` marker is present. Keys: `ZaloExe`, `ProcessName`, `Language`, `WindowClass`, `LogFile`, `GraceSeconds`, `MaxSeconds`, `MinWidth`, `MinHeight`, `LaunchAtStartup`, `MinimizeToTaskbar`, `UpdateCheck`, `UpdateFrequency` (`launch`, `daily`, `weekly`), `LastUpdateCheck`.

Commands: `--settings` opens the window, `--run` watches once, `--startup` is the sign-in entry, `--enable-startup` runs setup, `--install-options --taskbar=0|1 --updates=0|1` applies the installer choices, `--uninstall-user` removes startup and puts Zalo entries back, `--restore-zalo-startup` only puts Zalo entries back.

## Update security

Updaters are a favourite target. Notepad++'s WinGUp was abused over a plain-HTTP update channel, CCleaner shipped a trojan from a compromised build server, and ASUS Live Update was used to push malware through hijacked infrastructure. Two lessons matter here: never trust a downgradeable channel, and never run bytes the publisher did not publish.

| Control | Why it is there |
| --- | --- |
| HTTPS only, TLS 1.2 floor | neither the metadata nor the installer can be downgraded to plain text |
| Host allowlist (`github.com`, `api.github.com`, `objects.githubusercontent.com`, `release-assets.githubusercontent.com`), re-checked after redirects | a hijacked redirect cannot aim the download at another server; a redirect whose final address cannot be read is refused |
| SHA-256 digest published by GitHub must match | the bytes must be the exact asset attached to the release |
| Missing digest means refusal | there is no "unknown integrity" path |
| Inno Setup data marker required | a random payload with a matching hash is still rejected |
| The installer is written to a fresh file with an unpredictable name, opened for reading only, and launched while that handle stays open | nothing in the shared temporary folder can be pre-planted, swapped, or followed in place of the verified bytes |
| No self-replacement of the running binary | the installer swaps files only after the app exits |
| No silent download | the user sees the version and confirms before anything is fetched |

The build is unsigned, so Windows cannot vouch for the publisher; these checks cover the transport and the artifact instead. Keep them when changing the update path.

## Artwork

[assets](assets/README.md) lists the sources and the two render scripts.
