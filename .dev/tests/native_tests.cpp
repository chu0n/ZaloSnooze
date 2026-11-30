#include "core.h"
#include "startup.h"
#include "update.h"
#include <cstdio>

using namespace snooze;

static int failures = 0, checks = 0;

static void check(bool ok, const char* name) {
    ++checks;
    if (!ok) {
        ++failures;
        std::printf("FAIL %s\n", name);
    }
}

static fs::path temporary_root() {
    auto root = fs::temp_directory_path() /
                (L"ZaloSnooze-tests-" + std::to_wstring(GetCurrentProcessId()) + L"-" +
                 std::to_wstring(GetTickCount64()));
    fs::create_directories(root);
    return root;
}

int wmain() {
    struct Com {
        Com() {
            CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        }
        ~Com() {
            CoUninitialize();
        }
    } com;
    try {
        auto root = temporary_root();

        check(trim(L"  value \r\n") == L"value", "trim whitespace");
        check(lower(L"ZaLO") == L"zalo", "lowercase");
        check(equal(L"Zalo.exe", L"zalo.EXE"), "case-insensitive compare");
        check(!expand(L"%LOCALAPPDATA%").empty(), "expand environment");
        check(quote_arg(L"C:\\dir with space\\Zalo.exe") == L"\"C:\\dir with space\\Zalo.exe\"",
              "quote argument");
        check(extract_exe(L"\"C:\\Zalo\\Zalo.exe\" --flag") == L"C:\\Zalo\\Zalo.exe",
              "extract quoted executable");
        check(main_window(L"Zalo", false) && main_window(L"Zalo - Chat", false) &&
                  !main_window(L"Zalo", true),
              "main window titles");
        set_language(L"en");
        check(say(L"tiếng Việt", L"English") == L"English", "say picks the configured language");
        set_language(L"vi");
        check(say(L"tiếng Việt", L"English") == L"tiếng Việt", "say defaults to Vietnamese");

        auto list = split_list(L"a, \"b,c\" ,a");
        check(list.size() == 2 && list[0] == L"a" && list[1] == L"b,c", "split list");
        check(split_list(join_list(list)) == list, "join list round trip");

        auto config_path = root / L"ZaloSnooze.ini";
        write_atomic(config_path, L"; keep this comment\r\nUnknown=1\r\nLanguage=en\r\nMinWidth=400");
        Config config;
        config.load(config_path);
        check(config.language == L"en" && config.min_width == 400, "load known values");
        config.minimize_to_taskbar = true;
        config.save(config_path);
        auto saved = read_text(config_path);
        check(saved.find(L"; keep this comment") != std::wstring::npos &&
                  saved.find(L"Unknown=1") != std::wstring::npos,
              "preserve comments and unknown keys");
        check(saved.find(L"MinimizeToTaskbar=true") != std::wstring::npos, "save change");

        write_atomic(root / L"broken.ini", L"MinWidth=abc\r\nGraceSeconds=0");
        Config broken;
        broken.load(root / L"broken.ini");
        check(broken.min_width == 350 && broken.grace == 45, "malformed values keep defaults");

        bool rejected = false;
        Config invalid;
        invalid.executables = {L"Zalo.txt"};
        try {
            invalid.validate();
        } catch (const std::exception&) {
            rejected = true;
        }
        check(rejected, "reject non-executable path");

        auto installed = root / L"installed";
        fs::create_directories(installed);
        write_atomic(installed / L"installed.ini", L"ZaloSnooze.InstallMode=Installed");
        auto installed_paths = Paths::for_executable(installed / L"ZaloSnooze.exe");
        check(installed_paths.installed && installed_paths.config.filename() == L"ZaloSnooze.ini" &&
                  installed_paths.config.parent_path() != installed,
              "installed storage");
        auto portable_paths = Paths::for_executable(root / L"portable" / L"ZaloSnooze.exe");
        check(!portable_paths.installed &&
                  portable_paths.config == root / L"portable" / L"ZaloSnooze.ini",
              "portable storage");
        check(same_installation(root / L"portable" / L"ZaloSnooze.exe",
                                root / L"portable" / L"zaloSnooze.EXE"),
              "same installation");
        check(!same_installation(root / L"portable" / L"ZaloSnooze.exe",
                                 root / L"other" / L"ZaloSnooze.exe"),
              "different installation");

        WindowState state(4242, false);
        check(state.observe(true, 0), "request close for a visible window");
        state.request_result(true, 0);
        check(!state.observe(false, 200) && !state.stable, "hidden window is not settled yet");
        state.observe(false, 1500);
        check(state.stable && state.hides == 1, "hidden window settles after one second");
        WindowState existing(4243, true);
        existing.observe(false, 0);
        existing.observe(false, 1200);
        check(existing.stable, "already hidden window settles");
        check(existing.observe(true, 1300),
              "window that started hidden is still snoozed when shown");

        Config targets;
        targets.executables = standard_zalo_paths();
        for (const auto& entry : find_zalo_startup(targets))
            check(zalo_executable(extract_exe(entry.command)),
                  "detected startup entry points at Zalo.exe");
        check(internet_state() != InternetState::Unknown, "Windows Internet state is readable");
        check(sha256_hex("abc") ==
                  "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
              "sha256 digest");
        check(newer_version(L"1.10.0", L"1.9.9") && newer_version(L"2.0.0", L"1.99.99"),
              "version comparison");
        check(!newer_version(L"1.0.1", L"1.0.1") && !newer_version(L"1.0.0", L"1.0.1"),
              "same and older versions");

        if (failures)
            std::printf("FAILED: %d of %d checks\n", failures, checks);
        else
            std::printf("PASS: %d checks\n", checks);
        fs::remove_all(root);
        return failures ? 1 : 0;
    } catch (const std::exception& error) {
        std::printf("FAIL %.400s\n", error.what());
        return 1;
    }
}
