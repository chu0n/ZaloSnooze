# Changelog

## Unreleased

- Sign-in startup waits for the first Internet connection again before starting Zalo, so Zalo cannot appear later on its own when the network returns.
- Startup again lists Zalo's own `Run` entries and offers to disable them, matched against your configured or detected Zalo paths. Run values only, no backup engine.
- Startup handling is now just this app's own entry plus its Windows approval record. Zalo's own startup entries are no longer discovered, changed, or restored.
- Removed the Experimental dialog, opacity suppression, the offline wait at sign-in, and the Restore action. Settings keys stay readable in `ZaloSnooze.ini`.
- Smaller test suite, a single build workflow job, and generated release notes.

## 1.0.1

- Turning startup on or off now writes the Windows startup approval record, so Task Manager and Settings > Startup apps follow the app instead of silently blocking sign-in startup.
- Enabling startup checks Windows approval first. When Windows has blocked the entry, the app says so and keeps the registration ready for when it is allowed.
- Startup status is re-read when the window is activated, so changes made in Windows appear without restarting the app.

## 1.0.0

- First public release for Windows. Start Zalo at sign-in in the tray or minimized to the taskbar.
- Includes a Setup installer and a portable x86 ZIP, with Vietnamese and English settings.
