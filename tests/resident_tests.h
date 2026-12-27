#pragma once

namespace {
// The real resident handlers run in the private station. Substitute only the
// shell notification API and settings writer. No hotkey registration or WGC.
struct AppTests {
    static inline int saves = 0, adds = 0, versions = 0;
    static inline bool shellReady = false;

    static BOOL WINAPI Tray(DWORD operation, PNOTIFYICONDATAW data) {
        if (operation == NIM_ADD) ++adds;
        if (operation == NIM_SETVERSION && data->uVersion == NOTIFYICON_VERSION_4) ++versions;
        return shellReady;
    }

    static void Run() {
        App app(CaptureSettings{});
        app.instance_ = GetModuleHandleW(nullptr);
        app.trayApi_ = Tray;
        app.saveSettings_ = [](const CaptureSettings&) { ++saves; };
        app.taskbarCreated_ = RegisterWindowMessageW(L"TaskbarCreated");
        WNDCLASSW wc{};
        wc.hInstance = app.instance_;
        wc.lpfnWndProc = App::WindowProc;
        wc.lpszClassName = L"NativeHDRShot.TestResident";
        RequireCapture(RegisterClassW(&wc) != 0, "resident window class");
        HWND window = CreateWindowExW(WS_EX_TOOLWINDOW, wc.lpszClassName, L"", WS_POPUP,
                                      0, 0, 0, 0, nullptr, nullptr, wc.hInstance, &app);
        RequireCapture(window && app.hwnd_ == window, "hidden resident window");
        app.AddTrayIcon();
        RequireCapture(adds == 1 && app.trayRetryPending_, "shell not ready");
        shellReady = true;
        SendMessageW(window, WM_TIMER, kTrayRetryTimer, 0);
        RequireCapture(adds == 2 && versions == 1 && !app.trayRetryPending_, "tray retry");
        SendMessageW(window, WM_TIMER, kTrayRetryTimer, 0);
        RequireCapture(adds == 2, "stale tray timer");
        SendMessageW(window, app.taskbarCreated_, 0, 0);
        RequireCapture(adds == 3 && versions == 2, "taskbar recreated");
        std::cout << "PASS: tray startup retry and Explorer broadcast handler\n";

        app.settings_.delaySeconds = 10;
        auto menu = [window](UINT id) { SendMessageW(window, WM_COMMAND, id, 0); };
        menu(kMenuDesktop);
        const auto first = app.delayTimer_;
        RequireCapture(first && app.captureMode_ == CaptureMode::Desktop, "desktop menu command");
        menu(kMenuMonitor);
        RequireCapture(app.delayTimer_ == first && app.captureMode_ == CaptureMode::Desktop, "ignore overlapping command");
        // Put a real WM_TIMER in the queue, cancel it and dispatch it after a second request.
        RequireCapture(SetTimer(window, first, 15, nullptr) != 0, "short test delay");
        MSG pending{};
        for (int i = 0; i < 200 && !PeekMessageW(&pending, window, WM_TIMER, WM_TIMER, PM_NOREMOVE); ++i) Sleep(5);
        RequireCapture(pending.message == WM_TIMER && pending.wParam == first, "timer posted before cancel");
        menu(kMenuCancelDelay);
        RequireCapture(!app.delayTimer_ && !app.captureActive_ && !app.TakeDelay(first), "cancelled delay");
        SendMessageW(window, kHookCaptureRequested, 0, 0);
        const auto second = app.delayTimer_;
        RequireCapture(app.captureMode_ == CaptureMode::Region && second && second != first, "Print Screen resets mode");
        RequireCapture(PeekMessageW(&pending, window, WM_TIMER, WM_TIMER, PM_REMOVE) && pending.wParam == first,
                       "dequeue cancelled timer");
        DispatchMessageW(&pending);
        RequireCapture(app.delayTimer_ == second && !app.captureWorker_.joinable(), "stale delay cannot trigger WGC");
        menu(kMenuCancelDelay);
        menu(kMenuWindow);
        RequireCapture(app.captureMode_ == CaptureMode::Window, "window command");
        menu(kMenuCancelDelay);
        SendMessageW(window, WM_HOTKEY, kHotkeyFallback, 0);
        RequireCapture(app.captureMode_ == CaptureMode::Region, "alternate shortcut resets mode");
        menu(kMenuCancelDelay);
        menu(kMenuMonitor);
        menu(kMenuCancelDelay);
        SendMessageW(window, kTrayMessage, 0, WM_LBUTTONDBLCLK);
        RequireCapture(app.captureMode_ == CaptureMode::Region, "double-click resets mode");
        const auto last = app.delayTimer_;
        RequireCapture(app.TakeDelay(last) && !app.TakeDelay(last), "only consume current timer once");
        app.captureActive_ = false;
        std::cout << "PASS: one-shot capture modes, delayed cancellation, stale and duplicate timers\n";

        INITCOMMONCONTROLSEX init{sizeof(init), ICC_BAR_CLASSES};
        InitCommonControlsEx(&init);
        auto key = [&](UINT code) {
            HWND child = GetDlgItem(app.settingsWindow_, kSettingsPreset);
            RequireCapture(child != nullptr, "settings preset");
            SetFocus(child);
            MSG request{child, WM_KEYDOWN, code, 1};
            RequireCapture(IsDialogMessageW(app.settingsWindow_, &request) != FALSE, "dialog keyboard handling");
        };
        app.ShowSettings();
        RequireCapture(app.settingsWindow_ != nullptr, "configuration window");
        SendDlgItemMessageW(app.settingsWindow_, kSettingsTone, CB_SETCURSEL, 1, 0);
        key(VK_ESCAPE);
        RequireCapture(!app.settingsWindow_ && !saves && app.settings_.toneProfile == ToneProfile::Adaptive,
                       "Escape cancels preference changes");
        app.ShowSettings();
        SendDlgItemMessageW(app.settingsWindow_, kSettingsTone, CB_SETCURSEL, 2, 0);
        SendDlgItemMessageW(app.settingsWindow_, kSettingsDelay, CB_SETCURSEL, 1, 0);
        CheckDlgButton(app.settingsWindow_, kSettingsEditor, BST_UNCHECKED);
        SendDlgItemMessageW(app.settingsWindow_, kSettingsPreset, CB_SETCURSEL, 0, 0);
        SendMessageW(app.settingsWindow_, WM_COMMAND, MAKEWPARAM(kSettingsPreset, CBN_SELCHANGE), 0);
        key(VK_RETURN);
        RequireCapture(!app.settingsWindow_ && saves == 1 && app.settings_.toneProfile == ToneProfile::Game &&
                       app.settings_.delaySeconds == 3 && !app.settings_.openEditor && app.settings_.maxDimension == 1920,
                       "Enter saves without overriding color, editor or delay");
        std::cout << "PASS: settings Enter, Escape, tone profile, delay, editor and quality preset\n";
        SetWindowLongPtrW(window, GWLP_USERDATA, 0);
        DestroyWindow(window);
    }
};
} // namespace
