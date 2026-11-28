#include "startup.h"
#include <algorithm>
#include <array>
#include <cstring>

namespace snooze {
namespace {
constexpr auto run_key = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr auto approval_key =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\";

StartupState approval(const wchar_t* bucket) {
    auto path = std::wstring(approval_key) + bucket;
    HKEY key = nullptr;
    auto status =
        RegOpenKeyExW(HKEY_CURRENT_USER, path.c_str(), 0, KEY_QUERY_VALUE | KEY_WOW64_64KEY, &key);
    if (status == ERROR_FILE_NOT_FOUND || status == ERROR_PATH_NOT_FOUND)
        return StartupState::On;
    if (status != ERROR_SUCCESS)
        return StartupState::Unknown;
    DWORD type = 0, size = 12;
    std::array<BYTE, 12> data{};
    status = RegQueryValueExW(key, L"ZaloSnooze", nullptr, &type, data.data(), &size);
    RegCloseKey(key);
    if (status == ERROR_FILE_NOT_FOUND)
        return StartupState::On;
    if (status != ERROR_SUCCESS || type != REG_BINARY || size != data.size())
        return StartupState::Unknown;
    DWORD state = 0;
    memcpy(&state, data.data(), sizeof(state));
    if (state == 3 || state == 7)
        return StartupState::DisabledByWindows;
    if (state == 2 || state == 6)
        return StartupState::On;
    return StartupState::Unknown;
}

void set_approval(bool enabled) {
    DWORD state = enabled ? 2 : 3;
    std::array<BYTE, 12> data{};
    memcpy(data.data(), &state, sizeof(state));
    FILETIME now{};
    GetSystemTimeAsFileTime(&now);
    memcpy(data.data() + sizeof(state), &now, sizeof(now));
    for (const wchar_t* bucket : {L"Run", L"Run32"}) {
        auto path = std::wstring(approval_key) + bucket;
        HKEY key = nullptr;
        auto status = RegCreateKeyExW(HKEY_CURRENT_USER, path.c_str(), 0, nullptr, 0,
                                      KEY_SET_VALUE | KEY_WOW64_64KEY, nullptr, &key, nullptr);
        if (status != ERROR_SUCCESS)
            fail(error_text(L"Open Windows startup approval", status));
        status = RegSetValueExW(key, L"ZaloSnooze", 0, REG_BINARY, data.data(),
                                static_cast<DWORD>(data.size()));
        RegCloseKey(key);
        if (status != ERROR_SUCCESS)
            fail(error_text(L"Change Windows startup approval", status));
    }
}

void verify_startup_owner(const Paths& paths) {
    auto current = startup_command();
    if (!current.empty() && !equal(current, quote_arg(paths.exe.wstring()) + L" --startup"))
        fail(L"Another ZaloSnooze copy owns startup. Disable it there before enabling this copy.");
}

bool zalo_entry(const Config& targets, const std::wstring& executable) {
    if (executable.empty())
        return false;
    for (const auto& target : targets.executables)
        if (same_installation(target, executable))
            return true;
    return targets.executables.empty() && zalo_executable(executable);
}
} // namespace

void require_standard_user() {
    Handle token;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token.value))
        fail(error_text(L"Read startup privileges"));
    TOKEN_ELEVATION elevation{};
    DWORD size = sizeof(elevation);
    if (!GetTokenInformation(token.value, TokenElevation, &elevation, size, &size))
        fail(error_text(L"Read startup privileges"));
    if (elevation.TokenIsElevated)
        fail(L"Startup changes must run without administrator rights. Reopen ZaloSnooze normally.");
}

StartupLock::StartupLock() {
    mutex.value = CreateMutexW(nullptr, FALSE, L"Global\\ZaloSnooze.Startup");
    if (!mutex.value)
        fail(error_text(L"Create startup lock"));
    DWORD wait = WaitForSingleObject(mutex.value, 0);
    if (wait != WAIT_OBJECT_0 && wait != WAIT_ABANDONED)
        fail(L"Another startup change is in progress. Try again shortly.");
}

StartupLock::~StartupLock() {
    ReleaseMutex(mutex.value);
}

std::wstring startup_command() {
    HKEY key = nullptr;
    auto status = RegOpenKeyExW(HKEY_CURRENT_USER, run_key, 0, KEY_QUERY_VALUE, &key);
    if (status == ERROR_FILE_NOT_FOUND || status == ERROR_PATH_NOT_FOUND)
        return {};
    if (status != ERROR_SUCCESS)
        fail(error_text(L"Read startup registration", status));
    DWORD type = 0, size = 0;
    status = RegQueryValueExW(key, L"ZaloSnooze", nullptr, &type, nullptr, &size);
    if (status == ERROR_FILE_NOT_FOUND) {
        RegCloseKey(key);
        return {};
    }
    if (status != ERROR_SUCCESS) {
        RegCloseKey(key);
        fail(error_text(L"Read startup value", status));
    }
    if ((type != REG_SZ && type != REG_EXPAND_SZ) || size < sizeof(wchar_t) || size > 65536 ||
        size % sizeof(wchar_t)) {
        RegCloseKey(key);
        fail(L"Startup registration has an unsupported format; leaving it untouched.");
    }
    std::wstring value(size / sizeof(wchar_t), L'\0');
    DWORD read_type = 0, read_size = size;
    status = RegQueryValueExW(key, L"ZaloSnooze", nullptr, &read_type,
                              reinterpret_cast<BYTE*>(value.data()), &read_size);
    RegCloseKey(key);
    if (status != ERROR_SUCCESS)
        fail(error_text(L"Read startup command", status));
    if (read_type != type || read_size != size || value.back() != L'\0' ||
        value.find(L'\0') != value.size() - 1 || value.size() == 1)
        fail(L"Startup registration is invalid or changed; leaving it untouched.");
    value.pop_back();
    return type == REG_EXPAND_SZ ? expand(value) : value;
}

bool startup_registered(const Paths& paths) {
    return equal(startup_command(), quote_arg(paths.exe.wstring()) + L" --startup");
}

StartupState startup_state(const Paths& paths) {
    try {
        if (!startup_registered(paths))
            return StartupState::Off;
        auto run = approval(L"Run"), run32 = approval(L"Run32");
        if (run == StartupState::DisabledByWindows || run32 == StartupState::DisabledByWindows)
            return StartupState::DisabledByWindows;
        return run == StartupState::Unknown || run32 == StartupState::Unknown
                   ? StartupState::Unknown
                   : StartupState::On;
    } catch (const std::exception&) {
        return StartupState::Unknown;
    }
}

bool startup_enabled(const Paths& paths) {
    return startup_state(paths) == StartupState::On;
}

void set_startup(const Paths& paths, bool enabled) {    StartupLock lock;
    verify_startup_owner(paths);
    auto expected = quote_arg(paths.exe.wstring()) + L" --startup";
    HKEY key = nullptr;
    auto status = RegCreateKeyExW(HKEY_CURRENT_USER, run_key, 0, nullptr, 0, KEY_SET_VALUE, nullptr,
                                  &key, nullptr);
    if (status != ERROR_SUCCESS)
        fail(error_text(L"Open startup settings", status));
    if (enabled)
        status = RegSetValueExW(key, L"ZaloSnooze", 0, REG_SZ,
                                reinterpret_cast<const BYTE*>(expected.c_str()),
                                static_cast<DWORD>((expected.size() + 1) * sizeof(wchar_t)));
    else {
        status = RegDeleteValueW(key, L"ZaloSnooze");
        if (status == ERROR_FILE_NOT_FOUND)
            status = ERROR_SUCCESS;
    }
    RegCloseKey(key);
    if (status != ERROR_SUCCESS)
        fail(error_text(L"Change startup", status));
}

std::vector<ZaloStartupEntry> find_zalo_startup(const Config& targets) {
    std::vector<ZaloStartupEntry> entries;
    for (REGSAM view : {KEY_WOW64_64KEY, KEY_WOW64_32KEY}) {
        HKEY key = nullptr;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, run_key, 0, KEY_READ | view, &key) != ERROR_SUCCESS)
            continue;
        for (DWORD index = 0;; ++index) {
            wchar_t name[1024];
            BYTE data[32768];
            DWORD name_size = 1024, size = sizeof(data), type = 0;
            auto status = RegEnumValueW(key, index, name, &name_size, nullptr, &type, data, &size);
            if (status == ERROR_NO_MORE_ITEMS)
                break;
            if (status != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ) || size < 2)
                continue;
            std::wstring command(reinterpret_cast<wchar_t*>(data), size / sizeof(wchar_t));
            if (auto zero = command.find(L'\0'); zero != std::wstring::npos)
                command.resize(zero);
            if (equal(name, L"ZaloSnooze") || !zalo_entry(targets, extract_exe(command)))
                continue;
            bool known = std::any_of(entries.begin(), entries.end(), [&](const auto& entry) {
                return equal(entry.name, name) && equal(entry.command, command);
            });
            if (!known)
                entries.push_back({name, command, view});
        }
        RegCloseKey(key);
    }
    return entries;
}

void disable_zalo_startup(const std::vector<ZaloStartupEntry>& entries) {
    for (const auto& entry : entries) {
        HKEY key = nullptr;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, run_key, 0, KEY_SET_VALUE | entry.view, &key) !=
            ERROR_SUCCESS)
            fail(error_text(L"Open Zalo startup entry"));
        auto status = RegDeleteValueW(key, entry.name.c_str());
        RegCloseKey(key);
        if (status != ERROR_SUCCESS && status != ERROR_FILE_NOT_FOUND)
            fail(error_text(L"Disable Zalo startup", status));
    }
}

void apply_startup(const Paths& paths, Config& config, bool enabled) {
    ConfigLock settings(paths.config);
    StartupLock lock;
    verify_startup_owner(paths);
    Config updated;
    updated.load(paths.config);
    if (enabled) {
        auto resolved = updated.resolved(paths);
        if (resolved.executables.empty() && resolved.processes.empty())
            fail(L"Zalo was not found. Choose its location first.");
    }
    updated.launch_at_startup = enabled;
    updated.save(paths.config);
    try {
        set_startup(paths, enabled);
        set_approval(enabled);
        if (enabled && !startup_enabled(paths))
            fail(L"Windows has not enabled ZaloSnooze startup. Check Windows Settings > Apps > "
                 L"Startup.");
    } catch (...) {
        updated.launch_at_startup = startup_registered(paths);
        updated.save(paths.config);
        config = updated;
        throw;
    }
    config = updated;
}
} // namespace snooze
