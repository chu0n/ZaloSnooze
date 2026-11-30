# Changelog

## 1.2.1

This patch release fixes the tray-startup case, completes both interface languages, and hardens the updater.

### Fixed

- **Tray-startup window fight.** When Zalo itself is configured to open minimized in the tray, the helper now recognizes a main window that starts resting and settles within its grace period, instead of re-hiding and closing it for the full two-minute watch — every time you opened Zalo ([0fedf85](https://github.com/chu0n/ZaloSnooze/commit/0fedf856ccb81b275cde0159bdb6a302138ab883), [26e772e](https://github.com/chu0n/ZaloSnooze/commit/26e772ef956baf8d40c0724541e01b9d2a5594a1)).

### Changed

- **One language in every window.** Status lines, error boxes, the file picker, and update messages now follow the configured language, so Vietnamese windows no longer switch to English halfway ([0fedf85](https://github.com/chu0n/ZaloSnooze/commit/0fedf856ccb81b275cde0159bdb6a302138ab883)).
- **Quieter update checks.** The automatic check announces a new version in the status line instead of opening a confirmation dialog; nothing is downloaded until you confirm it in **Help → Check for updates** ([0fedf85](https://github.com/chu0n/ZaloSnooze/commit/0fedf856ccb81b275cde0159bdb6a302138ab883)).

### Security

- **Hardened updater.** The verified installer is stored under an unpredictable name and launched while its file is locked, so nothing in the shared temporary folder can take its place; a redirect whose final address cannot be read is refused, and the TLS 1.2 floor and the safe redirect policy are enforced and verified rather than assumed ([0fedf85](https://github.com/chu0n/ZaloSnooze/commit/0fedf856ccb81b275cde0159bdb6a302138ab883)).

**Full changelog:** https://github.com/chu0n/ZaloSnooze/compare/v1.2.0...v1.2.1

## 1.2.0

Setup can now update an installed copy in place, and Zalo's own startup entries got a safe way back.

### Added

- **Repair an existing install.** Running Setup over an installed copy updates or repairs it in place: the app, shortcuts, and uninstaller are refreshed, and your current choices (tray or taskbar, update checks) are kept. The tasks page only appears for a fresh install ([1027ded](https://github.com/chu0n/ZaloSnooze/commit/1027ded7acd614681e7315738a189eca291bfe5b)).
- **Tools → Restore Zalo startup** puts Zalo's own startup entries back without uninstalling, and `--restore-zalo-startup` does the same for scripts ([46ac0e1](https://github.com/chu0n/ZaloSnooze/commit/46ac0e18370cc9f2baf690a9b1f9c191b9ce582b)).

### Changed

- **A readable startup backup.** The backup of Zalo's entries is a small file with a header, written atomically, without duplicates, and deleted once Zalo owns the entries again. Values that exist again are left alone instead of overwritten ([46ac0e1](https://github.com/chu0n/ZaloSnooze/commit/46ac0e18370cc9f2baf690a9b1f9c191b9ce582b)).
- **Tighter dialogs.** The Zalo locations and About windows measure their own text and use normal button heights, so no clipped labels or blank margins in either language ([46ac0e1](https://github.com/chu0n/ZaloSnooze/commit/46ac0e18370cc9f2baf690a9b1f9c191b9ce582b)).

**Full changelog:** https://github.com/chu0n/ZaloSnooze/compare/v1.1.0...v1.2.0

## 1.1.0

This release adds GitHub-based automatic updates, installer and window options for them, restores what earlier builds lost, and waits for the first connection at sign-in.

### Added

- **Automatic updates.** ZaloSnooze asks GitHub for the newest release on the schedule you choose (every launch, daily, or weekly) and offers it; **Help → Check for updates** does the same on demand, and the box in the main window turns the check off ([7e347cd](https://github.com/chu0n/ZaloSnooze/commit/7e347cd0c47c1f8765f5c6b23ef138d1f062681a), [3ce9765](https://github.com/chu0n/ZaloSnooze/commit/3ce9765a70a29a6d18c79ec87260654b1fa81106)).
- **Installer and window options.** The installer asks how Zalo should start (tray, or minimized on the taskbar) and whether to check for updates — both defaults match the app — and the main window gained a "Check for updates automatically" checkbox and a frequency list ([3ce9765](https://github.com/chu0n/ZaloSnooze/commit/3ce9765a70a29a6d18c79ec87260654b1fa81106)).
- **Offline sign-in wait.** Sign-in startup waits for the first Internet connection before starting Zalo, so Zalo cannot appear later on its own ([afe9dd3](https://github.com/chu0n/ZaloSnooze/commit/afe9dd37905e4e9a5c03a2f51edf0e49c3e43208)).

### Security

- **Locked-down update downloads.** HTTPS with a TLS 1.2 floor, GitHub-only hosts including after redirects, the SHA-256 digest GitHub publishes for the asset must match, the file must be an Inno Setup installer, and a missing digest means nothing is installed ([7e347cd](https://github.com/chu0n/ZaloSnooze/commit/7e347cd0c47c1f8765f5c6b23ef138d1f062681a), [3ce9765](https://github.com/chu0n/ZaloSnooze/commit/3ce9765a70a29a6d18c79ec87260654b1fa81106)).

### Changed

- **Uninstall restores Zalo's entries.** Uninstalling puts back the Zalo startup entries this app turned off, only filling in values that are still missing and never overwriting newer ones ([7e347cd](https://github.com/chu0n/ZaloSnooze/commit/7e347cd0c47c1f8765f5c6b23ef138d1f062681a)).
- **Versioned folders count again.** A Zalo.exe launcher next to Zalo-<version>\Zalo.exe counts as one installation ([7e347cd](https://github.com/chu0n/ZaloSnooze/commit/7e347cd0c47c1f8765f5c6b23ef138d1f062681a)).
- **Settings writes keep permissions.** Saving settings keeps the existing file's permissions and attributes ([7e347cd](https://github.com/chu0n/ZaloSnooze/commit/7e347cd0c47c1f8765f5c6b23ef138d1f062681a)).
- **Startup lists Zalo's entries.** Enabling startup lists Zalo's own Run entries and offers to disable them. Run values only: no scheduled tasks, shortcuts, or backup engine ([afe9dd3](https://github.com/chu0n/ZaloSnooze/commit/afe9dd37905e4e9a5c03a2f51edf0e49c3e43208)).
- **A shorter main window.** The vertical rhythm, side margins, and visible Zalo rows were reduced, making the window 84 px shorter at 100% scaling while the banner, text fitting, and DPI handling stayed as they were ([903fceb](https://github.com/chu0n/ZaloSnooze/commit/903fcebdc654e80df65946362e094dacc9f3fcfc)).

### Documentation

- **Release notes come from this file.** The 1.0.0 and 1.0.1 releases were updated to match, and the READMEs, guides, installer text, and window strings were rewritten ([7e347cd](https://github.com/chu0n/ZaloSnooze/commit/7e347cd0c47c1f8765f5c6b23ef138d1f062681a)).

### Internal

- **A focused test suite and a single-job workflow.** The tests became a state suite plus one GUI smoke check, and the workflow is one job that builds, tests, and publishes a tag with generated notes ([e392140](https://github.com/chu0n/ZaloSnooze/commit/e392140f5bc7e1b11850e1bde5a0599ca68e0b6e)).

**Full changelog:** https://github.com/chu0n/ZaloSnooze/compare/v1.0.1...v1.1.0

## 1.0.1

A small release that keeps Windows startup approval in sync with the app.

### Changed

- **Approval follows the toggle.** Turning startup on or off writes the Windows startup approval record, so Task Manager and Settings > Startup apps follow the app instead of silently blocking sign-in startup ([486b4cc](https://github.com/chu0n/ZaloSnooze/commit/486b4cc3b72ce379824b3207f140109d5f68e501)).
- **Blocked startup is reported.** Enabling startup checks Windows approval first; when Windows has blocked the entry, the app says so and keeps the registration ready for when it is allowed ([486b4cc](https://github.com/chu0n/ZaloSnooze/commit/486b4cc3b72ce379824b3207f140109d5f68e501)).
- **Status refreshes on activation.** Startup status is re-read when the window is activated, so changes made in Windows appear without restarting the app ([486b4cc](https://github.com/chu0n/ZaloSnooze/commit/486b4cc3b72ce379824b3207f140109d5f68e501)).

**Full changelog:** https://github.com/chu0n/ZaloSnooze/compare/v1.0.0...v1.0.1

## 1.0.0

First public release for Windows.

### Added

- **Quiet Zalo at sign-in.** Start Zalo at sign-in in the tray or minimized to the taskbar ([ac72d59](https://github.com/chu0n/ZaloSnooze/commit/ac72d591b07f31df312dfd3d9ddd8c4faae36d77)).
- **Two package shapes.** A Setup installer and a portable x86 ZIP, with Vietnamese and English settings ([ac72d59](https://github.com/chu0n/ZaloSnooze/commit/ac72d591b07f31df312dfd3d9ddd8c4faae36d77)).
