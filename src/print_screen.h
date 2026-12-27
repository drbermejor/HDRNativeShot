#pragma once

#include <windows.h>
#include <atomic>
#include <semaphore>
#include <thread>
#include <utility>

namespace print_screen {

// Keep the initial decision through repeats and key-up, even if a modifier
// is released or the selector closes while the key is still held.
class KeyState {
public:
    explicit KeyState(bool snapshotHeld = false) noexcept
        : snapshot_(snapshotHeld ? State::Forwarded : State::Up) {}

    template<typename Post>
    bool Handle(DWORD key, bool down, bool modified, bool selecting, Post post) noexcept {
        State* state = nullptr;
        switch (key) {
        case VK_SNAPSHOT: state = &snapshot_; break;
        case VK_RETURN: state = &enter_; break;
        case VK_ESCAPE: state = &escape_; break;
        default: return false;
        }
        if (!down) return std::exchange(*state, State::Up) == State::Consumed;
        if (*state == State::Up) {
            const bool intercept = key == VK_SNAPSHOT ? !modified : selecting;
            *state = intercept && post() ? State::Consumed : State::Forwarded;
        }
        return *state == State::Consumed;
    }

private:
    enum class State { Up, Forwarded, Consumed };
    State snapshot_;
    State enter_ = State::Up;
    State escape_ = State::Up;
};

class KeyboardHook {
public:
    KeyboardHook(const std::atomic<HWND>& selector, UINT captureMessage, UINT selectorMessage) noexcept
        : selector_(selector), captureMessage_(captureMessage), selectorMessage_(selectorMessage) {}

    ~KeyboardHook() { Stop(); }

    bool Installed() const noexcept { return installed_.load(); }

    // Called only on the UI thread. The hook thread never waits for the UI.
    DWORD Install(HINSTANCE instance, HWND owner) noexcept {
        Stop();
        owner_ = owner;
        stop_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (!stop_) return GetLastError();
        try {
            worker_ = std::thread([this, instance] { Run(instance); });
        } catch (...) {
            Stop();
            return ERROR_NOT_ENOUGH_MEMORY;
        }
        ready_.acquire();
        if (installError_ != ERROR_SUCCESS) Stop();
        return installError_;
    }

    void Stop() noexcept {
        if (!stop_) return;
        SetEvent(stop_);
        if (worker_.joinable()) worker_.join();
        CloseHandle(stop_);
        stop_ = nullptr;
    }

private:
    void Run(HINSTANCE instance) noexcept {
        MSG message{};
        PeekMessageW(&message, nullptr, 0, 0, PM_NOREMOVE); // Create the thread's message queue.
        // A reservation may have just handled the first key-down. Pass its
        // repeats and key-up on to Windows instead of starting another capture.
        keys_ = KeyState((GetAsyncKeyState(VK_SNAPSHOT) & 0x8000) != 0);
        current_ = this;
        const HHOOK hook = SetWindowsHookExW(WH_KEYBOARD_LL, Callback, instance, 0);
        installError_ = hook ? ERROR_SUCCESS : GetLastError();
        if (!hook && installError_ == ERROR_SUCCESS) installError_ = ERROR_GEN_FAILURE;
        installed_ = hook != nullptr;
        ready_.release();
        if (hook) {
            // PeekMessage delivers the synchronous low-level hook callbacks.
            // The stop event also wakes an idle thread without posting WM_QUIT.
            while (MsgWaitForMultipleObjectsEx(1, &stop_, INFINITE, QS_ALLINPUT,
                                               MWMO_INPUTAVAILABLE) == WAIT_OBJECT_0 + 1) {
                if (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE) && message.message == WM_QUIT)
                    break;
            }
            UnhookWindowsHookEx(hook);
            installed_ = false;
        }
        current_ = nullptr;
    }

    static bool Modified(const KBDLLHOOKSTRUCT& event) noexcept {
        return (event.flags & LLKHF_ALTDOWN) != 0 ||
               (GetAsyncKeyState(VK_MENU) & 0x8000) != 0 ||
               (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0 ||
               (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0 ||
               (GetAsyncKeyState(VK_LWIN) & 0x8000) != 0 ||
               (GetAsyncKeyState(VK_RWIN) & 0x8000) != 0;
    }

    static LRESULT CALLBACK Callback(int code, WPARAM wParam, LPARAM lParam) noexcept {
        auto* self = current_;
        if (code == HC_ACTION && self) {
            const auto& event = *reinterpret_cast<const KBDLLHOOKSTRUCT*>(lParam);
            const DWORD key = event.vkCode;
            // Let Windows handle Alt+Tab. Tell the UI before it can reclaim
            // foreground from the newly selected application.
            if (key == VK_TAB && (event.flags & LLKHF_ALTDOWN) &&
                (wParam == WM_SYSKEYDOWN || wParam == WM_KEYDOWN)) {
                if (const HWND selector = self->selector_.load())
                    PostMessageW(self->owner_, self->selectorMessage_, VK_TAB, reinterpret_cast<LPARAM>(selector));
            }
            if (key == VK_SNAPSHOT || key == VK_RETURN || key == VK_ESCAPE) {
                const bool down = wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN;
                const bool modified = down && key == VK_SNAPSHOT && Modified(event);
                const HWND selector = self->selector_.load();
                if (self->keys_.Handle(key, down, modified, selector != nullptr, [&] {
                    if (key == VK_SNAPSHOT) return PostMessageW(self->owner_, self->captureMessage_, 0, 0);
                    return PostMessageW(self->owner_, self->selectorMessage_, key, reinterpret_cast<LPARAM>(selector));
                })) return 1;
            }
        }
        return CallNextHookEx(nullptr, code, wParam, lParam);
    }

    const std::atomic<HWND>& selector_;
    const UINT captureMessage_;
    const UINT selectorMessage_;
    HWND owner_ = nullptr;
    HANDLE stop_ = nullptr;
    std::thread worker_;
    std::binary_semaphore ready_{0};
    DWORD installError_ = ERROR_SUCCESS;
    std::atomic<bool> installed_{false};
    KeyState keys_;
    inline static thread_local KeyboardHook* current_ = nullptr;
};

} // namespace print_screen
