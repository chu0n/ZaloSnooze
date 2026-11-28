# ZaloSnooze

![ZaloSnooze](docs/assets/banner.en.png)

[Tiếng Việt](README.md) · [Downloads](https://github.com/chu0n/ZaloSnooze/releases) · [Report an issue](https://github.com/chu0n/ZaloSnooze/issues)

ZaloSnooze starts Zalo when you sign in to Windows, sends its window to the tray (or keeps it minimized on the taskbar), then exits. Windows 10 and 11, no extra runtime.

## Install

- **Setup:** run `ZaloSnooze-<version>-Setup.exe` from the downloads page. It installs for the current account only and needs no administrator rights.
- **Portable:** unzip the whole `Portable-x86.zip` folder somewhere writable, then open `ZaloSnooze.exe`. Don't run it from inside the ZIP.

Moving a portable copy? Keep the folder together and enable startup again afterwards. The packages are unsigned, so SmartScreen may ask once.

## Use

1. Open ZaloSnooze and press **Enable automatic startup**. That writes both this app's startup entry and the Windows approval record, so Task Manager and Settings > Startup apps show the same state.
2. If Zalo already starts with Windows, the app lists those entries and asks whether to turn them off so only ZaloSnooze starts Zalo. Uninstalling puts them back.
3. Want Zalo on the taskbar instead of in the tray? Tick the box under the main button.
4. Close the window. Nothing keeps running.

When Windows has no Internet connection at sign-in, ZaloSnooze waits for the first one and starts Zalo then, so Zalo can't appear on its own an hour later.

## Updates

ZaloSnooze asks GitHub for the newest release at most once a day. When there is a newer version it downloads the installer over HTTPS, compares it with the SHA-256 published by GitHub for that asset, and only then runs it. **Help → Check for updates** does the same on demand. Nothing downloads in the background.

## Limits

Zalo's window can still flash briefly before the helper reaches it. ZaloSnooze does not touch Zalo's files, inject code, or stay running after the first sign-in, so later reconnects and wake-ups are not watched.

[Build and release](docs/DEVELOPMENT.md) · [MIT License](LICENSE)
