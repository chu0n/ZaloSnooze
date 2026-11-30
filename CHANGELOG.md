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

- Running Setup over an existing install now updates or repairs it in place: the app, shortcuts, and uninstaller are refreshed, and your current choices (tray or taskbar, update checks) are kept. The tasks page only appears for a fresh install.
- **Tools → Restore Zalo startup** puts Zalo's own startup entries back without uninstalling, and `--restore-zalo-startup` does it for scripts.
- The backup of those entries is a small readable file with a header, written atomically, without duplicates, and deleted once Zalo owns the entries again. Values that exist again are left alone instead of overwritten.
- The Zalo locations and About windows are tighter: both measure their own text and use normal button heights, so no clipped labels or blank margins in either language.

## 1.1.0

- Automatic updates: ZaloSnooze asks GitHub for the newest release on the schedule you choose (every launch, daily, or weekly) and offers it. **Help → Check for updates** does the same on demand, and the box in the main window turns the check off.
- Update downloads are locked down: HTTPS with a TLS 1.2 floor, GitHub-only hosts including after redirects, the SHA-256 digest GitHub publishes for the asset must match, the file must be an Inno Setup installer, and a missing digest means nothing is installed.
- The installer now asks how Zalo should start (tray, or minimized on the taskbar) and whether to check for updates. Both defaults match the app: tray, checking on.
- The main window gained a "Check for updates automatically" checkbox and a frequency list next to the taskbar option.
- Uninstalling puts back the Zalo startup entries this app turned off. It only fills in values that are still missing, never overwriting newer ones.
- Zalo's versioned folders are matched again: a Zalo.exe launcher next to Zalo-<version>\Zalo.exe counts as one installation.
- Saving settings keeps the existing file's permissions and attributes.
- Sign-in startup waits for the first Internet connection again before starting Zalo, so Zalo cannot appear later on its own.
- Enabling startup lists Zalo's own Run entries and offers to disable them. Run values only: no scheduled tasks, shortcuts, or backup engine.
- Release notes now come from this file. The 1.0.0 and 1.0.1 releases were updated to match.
- Rewrote the READMEs, the guides, the installer text, and the window strings.

## 1.0.1

- Turning startup on or off now writes the Windows startup approval record, so Task Manager and Settings > Startup apps follow the app instead of silently blocking sign-in startup.
- Enabling startup checks Windows approval first. When Windows has blocked the entry, the app says so and keeps the registration ready for when it is allowed.
- Startup status is re-read when the window is activated, so changes made in Windows appear without restarting the app.

## 1.0.0

- First public release for Windows. Start Zalo at sign-in in the tray or minimized to the taskbar.
- Includes a Setup installer and a portable x86 ZIP, with Vietnamese and English settings.
