#include "core.h"
#include "startup.h"
#include "version.h"
#include <shellapi.h>
#include <commctrl.h>
#include <iostream>

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    using namespace snooze;
    HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(com))
        return 1;
    struct EndCom {
        ~EndCom() {
            CoUninitialize();
        }
    } end_com;
    INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_STANDARD_CLASSES | ICC_LINK_CLASS};
    InitCommonControlsEx(&controls);
    int count = 0;
    LPWSTR* arguments = CommandLineToArgvW(GetCommandLineW(), &count);
    struct FreeArgs {
        LPWSTR* value;
        ~FreeArgs() {
            LocalFree(value);
        }
    } free_args{arguments};
    bool quiet = false;
    try {
        if (!arguments)
            fail(L"Không đọc được dòng lệnh.", L"Cannot read command line.");
        Paths paths = Paths::for_executable(executable_path());
        if (count == 1 || (count == 2 && std::wstring(arguments[1]) == L"--settings"))
            return show_gui(paths);
        std::wstring command = arguments[1];
        quiet = command == L"--startup" || command == L"--uninstall-user" ||
                command == L"--restore-zalo-startup";
        bool no_prompt = false, taskbar = false, updates = false;
        bool taskbar_given = false, updates_given = false;
        for (int index = 2; index < count; ++index) {
            std::wstring option = arguments[index];
            if (option == L"--no-prompt")
                no_prompt = true;
            else if (option.rfind(L"--taskbar=", 0) == 0) {
                taskbar = option.substr(10) == L"1";
                taskbar_given = true;
            } else if (option.rfind(L"--updates=", 0) == 0) {
                updates = option.substr(10) == L"1";
                updates_given = true;
            } else
                fail(say(L"Tùy chọn không rõ: ", L"Unknown option: ") + option);
        }
        if (command == L"--uninstall-user") {
            require_standard_user();
            if (startup_registered(paths))
                set_startup(paths, false);
            restore_zalo_startup();
            return 0;
        }
        if (command == L"--restore-zalo-startup") {
            require_standard_user();
            restore_zalo_startup();
            return 0;
        }
        if (command == L"--install-options") {
            if (!taskbar_given && !updates_given)
                fail(L"Không có tùy chọn cài đặt nào.", L"No install options were given.");
            Config updated;
            updated.load(paths.config);
            set_language(updated.language);
            if (taskbar_given)
                updated.minimize_to_taskbar = taskbar;
            if (updates_given)
                updated.update_check = updates;
            updated.save(paths.config);
            return 0;
        }
        Config config;
        if (command == L"--enable-startup") {
            configure_startup(nullptr, paths, config, true, !no_prompt);
            return 0;
        }
        if (count != 2)
            fail(L"Lệnh không rõ. Dùng --settings, --run, --startup, --enable-startup, "
                 L"--restore-zalo-startup, hoặc --uninstall-user.",
                 L"Unknown command. Use --settings, --run, --startup, --enable-startup, "
                 L"--restore-zalo-startup, or --uninstall-user.");
        config.load(paths.config);
        set_language(config.language);
        if (command == L"--run")
            return run_watcher(config, paths);
        if (command == L"--startup") {
            if (!startup_enabled(paths))
                return 0;
            return run_watcher(config, paths, true);
        }
        fail(L"Lệnh không rõ. Mở ZaloSnooze không kèm tham số để vào phần cài đặt.",
             L"Unknown command. Open ZaloSnooze without arguments for settings.");
    } catch (const std::exception& error) {
        if (!quiet)
            MessageBoxW(nullptr, wide(error.what()).c_str(), L"ZaloSnooze", MB_OK | MB_ICONERROR);
        else
            OutputDebugStringW((L"ZaloSnooze: " + wide(error.what()) + L"\n").c_str());
        return 2;
    }
}
