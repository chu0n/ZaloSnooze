# Changelog

## Unreleased

- Automatic updates: ZaloSnooze asks GitHub for the newest release at most once a day and offers it. It downloads the installer over HTTPS, compares it with the SHA-256 GitHub publishes for that asset, and only then runs it. Help > Check for updates does the same on demand.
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
