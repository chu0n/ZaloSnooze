#pragma once
#include "core.h"

namespace snooze {
std::wstring startup_command();
bool startup_registered(const Paths& paths);
enum class StartupState { Off, On, DisabledByWindows, Unknown };
StartupState startup_state(const Paths& paths);
bool startup_enabled(const Paths& paths);
void require_standard_user();
struct StartupLock {
    Handle mutex;
    StartupLock();
    ~StartupLock();
};
void set_startup(const Paths& paths, bool enabled);
void configure_startup(HWND owner, const Paths& paths, Config& config, bool enabled);
void apply_startup(const Paths& paths, Config& config, bool enabled);
} // namespace snooze
