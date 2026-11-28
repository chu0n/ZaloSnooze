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
struct ZaloStartupEntry {
    std::wstring name;
    std::wstring command;
    DWORD view = 0, type = 0;
    std::vector<BYTE> data;
};
std::vector<ZaloStartupEntry> find_zalo_startup(const Config& targets);
void disable_zalo_startup(const std::vector<ZaloStartupEntry>& entries);
int zalo_backup_size();
int restore_zalo_startup();
void configure_startup(HWND owner, const Paths& paths, Config& config, bool enabled,
                       bool prompt = true);
void apply_startup(const Paths& paths, Config& config, bool enabled);
} // namespace snooze
