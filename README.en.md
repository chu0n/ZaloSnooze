# ZaloSnooze

![ZaloSnooze](docs/assets/banner.en.png)

[Tiếng Việt](README.md) · [Downloads](https://github.com/chu0n/ZaloSnooze/releases) · [Report an issue](https://github.com/chu0n/ZaloSnooze/issues)

ZaloSnooze starts Zalo when you sign in to Windows, sends its window to the tray (or keeps it minimized on the taskbar), then exits. Windows 10 and 11, no extra runtime.

## Install

- **Setup:** run `ZaloSnooze-<version>-Setup.exe` from the downloads page. It installs for the current account only and needs no administrator rights.
- **Portable:** unzip the whole `Portable-x86.zip` folder somewhere writable, then open `ZaloSnooze.exe`. Don't run it from inside the ZIP.

Running Setup again updates the installed copy in place, or repairs it, and keeps your settings. Moving a portable copy? Keep the folder together and enable startup again afterwards. The packages are unsigned, so SmartScreen may ask once.

## Use

1. Open ZaloSnooze and press **Enable automatic startup**. That writes both this app's startup entry and the Windows approval record, so Task Manager and Settings > Startup apps show the same state.
2. If Zalo already starts with Windows, the app lists those entries and asks whether to turn them off so only ZaloSnooze starts Zalo. The entries are kept as they were: **Tools → Restore Zalo startup** puts them back, and uninstalling does the same.
3. Want Zalo on the taskbar instead of in the tray? Tick the box under the main button.
4. Close the window. Nothing keeps running.

When Windows has no Internet connection at sign-in, ZaloSnooze waits for the first one and starts Zalo then, so Zalo can't appear on its own an hour later.

## Updates

ZaloSnooze asks GitHub for the newest release on the schedule you pick — every launch, daily, or weekly — and **Help → Check for updates** does it on demand. The box under the main button turns the check off entirely.

When a newer version exists, the app downloads the installer from GitHub over TLS 1.2 or newer, compares it with the SHA-256 that GitHub publishes for that asset, checks that it is really an Inno Setup installer, and only then runs it. A download that fails any of those checks is discarded, never executed.

The installer can set the schedule for you: it offers "Check for updates automatically" (on by default) and "Start Zalo minimized on the taskbar instead of in the tray" (off by default, which means the tray).

## Limits

Zalo's window can still flash briefly before the helper reaches it. ZaloSnooze does not touch Zalo's files, inject code, or stay running after the first sign-in, so later reconnects and wake-ups are not watched.

[Build and release](docs/DEVELOPMENT.md) · [MIT License](LICENSE)
