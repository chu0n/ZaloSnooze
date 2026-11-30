#include "startup.h"
#include <algorithm>
#include <array>
#include <cstring>
#include <sstream>

namespace snooze {
namespace {
constexpr auto run_key = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr auto approval_key =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\";

// Windows keeps a second, undocumented switch per startup entry in StartupApproved. A binary value
// whose first DWORD is 2 means allowed, 3 (or 7) means blocked; Task Manager and Settings > Startup
// apps show exactly this.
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
            fail(error_text(say(L"Mở bản ghi phê duyệt khởi động của Windows",
                                 L"Open Windows startup approval"),
                             status));
        status = RegSetValueExW(key, L"ZaloSnooze", 0, REG_BINARY, data.data(),
                                static_cast<DWORD>(data.size()));
        RegCloseKey(key);
        if (status != ERROR_SUCCESS)
            fail(error_text(say(L"Thay đổi bản ghi phê duyệt khởi động của Windows",
                                 L"Change Windows startup approval"),
                             status));
    }
}

void verify_startup_owner(const Paths& paths) {
    auto current = startup_command();
    if (!current.empty() && !equal(current, quote_arg(paths.exe.wstring()) + L" --startup"))
        fail(L"Một bản ZaloSnooze khác đang nắm tự khởi động. Tắt ở bản đó trước khi bật bản này.",
             L"Another ZaloSnooze copy owns startup. Disable it there before enabling this copy.");
}

// True when the entry belongs to the Zalo builds this copy manages: either one of the resolved
// targets, or any Zalo.exe when no target is known yet.
bool zalo_entry(const Config& targets, const std::wstring& executable) {
    if (executable.empty())
        return false;
    for (const auto& target : targets.executables)
        if (same_installation(target, executable))
            return true;
    return targets.executables.empty() && zalo_executable(executable);
}

// Zalo's own Run values that this app disabled, kept so they can be put back later.
struct ZaloBackup {
    std::wstring name;
    DWORD type = 0;
    std::vector<BYTE> data;
};

fs::path zalo_backup_path() {
    return local_data() / L"zalo-startup-backup.ini";
}

constexpr auto backup_header =
    L"# Hold the Zalo startup entries that ZaloSnooze disabled.\r\n"
    L"# One entry per line: name|registry type|data in hex.\r\n";

std::wstring hex(const std::vector<BYTE>& data) {
    const wchar_t* digits = L"0123456789abcdef";
    std::wstring text;
    for (BYTE byte : data) {
        text += digits[byte >> 4];
        text += digits[byte & 15];
    }
    return text;
}

std::vector<BYTE> unhex(const std::wstring& text) {
    std::vector<BYTE> data;
    if (text.size() % 2)
        return data;
    auto digit = [](wchar_t c) -> int {
        if (c >= L'0' && c <= L'9')
            return c - L'0';
        if (c >= L'a' && c <= L'f')
            return c - L'a' + 10;
        return -1;
    };
    for (size_t i = 0; i < text.size(); i += 2) {
        int high = digit(text[i]), low = digit(text[i + 1]);
        if (high < 0 || low < 0)
            return {};
        data.push_back(static_cast<BYTE>((high << 4) | low));
    }
    return data;
}

std::vector<ZaloBackup> read_zalo_backup() {
    std::vector<ZaloBackup> entries;
    std::wistringstream input(read_text(zalo_backup_path()));
    std::wstring line;
    while (std::getline(input, line)) {
        auto clean = trim(line);
        if (!clean.empty() && clean.front() == L'\ufeff')
            clean.erase(0, 1);
        auto first = clean.find(L'|');
        auto second = first == std::wstring::npos ? first : clean.find(L'|', first + 1);
        if (clean.empty() || clean[0] == L'#' || first == std::wstring::npos ||
            second == std::wstring::npos)
            continue;
        ZaloBackup entry;
        entry.name = clean.substr(0, first);
        entry.data = unhex(clean.substr(second + 1));
        try {
            entry.type = static_cast<DWORD>(std::stoul(clean.substr(first + 1, second - first - 1)));
        } catch (const std::exception&) {
            continue;
        }
        if (entry.name.empty() || entry.data.empty())
            continue;
        entries.push_back(entry);
    }
    return entries;
}

void write_zalo_backup(const std::vector<ZaloBackup>& entries) {
    if (entries.empty()) {
        DeleteFileW(zalo_backup_path().c_str());
        return;
    }
    std::wstring text = backup_header;
    for (const auto& entry : entries)
        text += entry.name + L"|" + std::to_wstring(entry.type) + L"|" + hex(entry.data) + L"\r\n";
    write_atomic(zalo_backup_path(), text);
}
} // namespace

void require_standard_user() {
    Handle token;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token.value))
        fail(error_text(say(L"Đọc quyền khởi động", L"Read startup privileges")));
    TOKEN_ELEVATION elevation{};
    DWORD size = sizeof(elevation);
    if (!GetTokenInformation(token.value, TokenElevation, &elevation, size, &size))
        fail(error_text(say(L"Đọc quyền khởi động", L"Read startup privileges")));
    if (elevation.TokenIsElevated)
        fail(L"Thay đổi tự khởi động phải chạy khi không có quyền quản trị. Hãy mở lại ZaloSnooze "
             L"như thông thường.",
             L"Startup changes must run without administrator rights. Reopen ZaloSnooze normally.");
}

StartupLock::StartupLock() {
    mutex.value = CreateMutexW(nullptr, FALSE, L"Global\\ZaloSnooze.Startup");
    if (!mutex.value)
        fail(error_text(say(L"Tạo khóa khởi động", L"Create startup lock")));
    DWORD wait = WaitForSingleObject(mutex.value, 0);
    if (wait != WAIT_OBJECT_0 && wait != WAIT_ABANDONED)
        fail(L"Một thay đổi tự khởi động khác đang diễn ra. Thử lại sau một lát.",
             L"Another startup change is in progress. Try again shortly.");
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
        fail(error_text(say(L"Đọc đăng ký khởi động", L"Read startup registration"), status));
    DWORD type = 0, size = 0;
    status = RegQueryValueExW(key, L"ZaloSnooze", nullptr, &type, nullptr, &size);
    if (status == ERROR_FILE_NOT_FOUND) {
        RegCloseKey(key);
        return {};
    }
    if (status != ERROR_SUCCESS) {
        RegCloseKey(key);
        fail(error_text(say(L"Đọc giá trị khởi động", L"Read startup value"), status));
    }
    if ((type != REG_SZ && type != REG_EXPAND_SZ) || size < sizeof(wchar_t) || size > 65536 ||
        size % sizeof(wchar_t)) {
        RegCloseKey(key);
        fail(L"Đăng ký khởi động có định dạng không được hỗ trợ; để nguyên.",
             L"Startup registration has an unsupported format; leaving it untouched.");
    }
    std::wstring value(size / sizeof(wchar_t), L'\0');
    DWORD read_type = 0, read_size = size;
    status = RegQueryValueExW(key, L"ZaloSnooze", nullptr, &read_type,
                              reinterpret_cast<BYTE*>(value.data()), &read_size);
    RegCloseKey(key);
    if (status != ERROR_SUCCESS)
        fail(error_text(say(L"Đọc lệnh khởi động", L"Read startup command"), status));
    if (read_type != type || read_size != size || value.back() != L'\0' ||
        value.find(L'\0') != value.size() - 1 || value.size() == 1)
        fail(L"Đăng ký khởi động không hợp lệ hoặc đã thay đổi; để nguyên.",
             L"Startup registration is invalid or changed; leaving it untouched.");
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

void set_startup(const Paths& paths, bool enabled) {
    StartupLock lock;
    verify_startup_owner(paths);
    auto expected = quote_arg(paths.exe.wstring()) + L" --startup";
    HKEY key = nullptr;
    auto status = RegCreateKeyExW(HKEY_CURRENT_USER, run_key, 0, nullptr, 0, KEY_SET_VALUE, nullptr,
                                  &key, nullptr);
    if (status != ERROR_SUCCESS)
        fail(error_text(say(L"Mở khóa cài đặt khởi động", L"Open startup settings"), status));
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
        fail(error_text(say(L"Thay đổi cài đặt khởi động", L"Change startup"), status));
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
                entries.push_back(
                    {name, command, view, type, std::vector<BYTE>(data, data + size)});
        }
        RegCloseKey(key);
    }
    return entries;
}

void disable_zalo_startup(const std::vector<ZaloStartupEntry>& entries) {
    auto backup = read_zalo_backup();
    for (const auto& entry : entries) {
        HKEY key = nullptr;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, run_key, 0,
                          KEY_QUERY_VALUE | KEY_SET_VALUE | entry.view, &key) != ERROR_SUCCESS)
            fail(error_text(say(L"Mở mục khởi động của Zalo", L"Open Zalo startup entry")));
        DWORD type = 0, size = 0;
        auto status = RegQueryValueExW(key, entry.name.c_str(), nullptr, &type, nullptr, &size);
        std::vector<BYTE> data(size);
        if (status == ERROR_SUCCESS && size)
            status =
                RegQueryValueExW(key, entry.name.c_str(), nullptr, &type, data.data(), &size);
        if (status == ERROR_SUCCESS) {
            data.resize(size);
            // The oldest copy of a name is the original value; later runs must not overwrite it.
            bool saved = std::any_of(backup.begin(), backup.end(), [&](const ZaloBackup& record) {
                return equal(record.name, entry.name);
            });
            if (!saved)
                backup.push_back({entry.name, type, data});
        }
        status = RegDeleteValueW(key, entry.name.c_str());
        RegCloseKey(key);
        if (status != ERROR_SUCCESS && status != ERROR_FILE_NOT_FOUND)
            fail(error_text(say(L"Tắt mục khởi động của Zalo", L"Disable Zalo startup"), status));
    }
    write_zalo_backup(backup);
}

int zalo_backup_size() {
    return static_cast<int>(read_zalo_backup().size());
}

int restore_zalo_startup() {
    auto backup = read_zalo_backup();
    std::vector<ZaloBackup> pending;
    int restored = 0;
    for (const auto& record : backup) {
        HKEY key = nullptr;
        if (RegCreateKeyExW(HKEY_CURRENT_USER, run_key, 0, nullptr, 0,
                            KEY_QUERY_VALUE | KEY_SET_VALUE, nullptr, &key, nullptr) !=
            ERROR_SUCCESS)
            fail(error_text(say(L"Mở khóa cài đặt khởi động", L"Open startup settings")));
        DWORD type = 0, size = 0;
        auto status = RegQueryValueExW(key, record.name.c_str(), nullptr, &type, nullptr, &size);
        // A value that exists again belongs to the user or to a fresh Zalo install, so it wins.
        if (status == ERROR_FILE_NOT_FOUND) {
            auto written = RegSetValueExW(key, record.name.c_str(), 0, record.type,
                                          record.data.data(),
                                          static_cast<DWORD>(record.data.size()));
            if (written == ERROR_SUCCESS)
                ++restored;
            else
                pending.push_back(record);
        } else if (status != ERROR_SUCCESS) {
            pending.push_back(record);
        }
        RegCloseKey(key);
    }
    write_zalo_backup(pending);
    return restored;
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
            fail(L"Không tìm thấy Zalo. Hãy chọn vị trí của nó trước.",
                 L"Zalo was not found. Choose its location first.");
    }
    updated.launch_at_startup = enabled;
    updated.save(paths.config);
    try {
        set_startup(paths, enabled);
        set_approval(enabled);
        if (enabled && !startup_enabled(paths))
            fail(L"Windows chưa bật tự khởi động cho ZaloSnooze. Kiểm tra Cài đặt Windows > Ứng "
                 L"dụng > Khởi động.",
                 L"Windows has not enabled ZaloSnooze startup. Check Windows Settings > Apps > "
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
