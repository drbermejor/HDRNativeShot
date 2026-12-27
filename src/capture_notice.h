#pragma once

#include <windows.h>
#include <dwmapi.h>
#include <string>

// One non-activating notification at a time. The owner closes it before WGC
// starts so neither the countdown nor a previous result covers the next frame.
class CaptureNotice {
public:
    CaptureNotice() = default;
    CaptureNotice(const CaptureNotice&) = delete;
    CaptureNotice& operator=(const CaptureNotice&) = delete;
    ~CaptureNotice() { Close(); }

    void Close() {
        if (window_) DestroyWindow(window_);
    }

    bool Show(HWND owner, HMONITOR monitor, const std::wstring& title, const std::wstring& detail,
              COLORREF accent, UINT command = 0, UINT delaySeconds = 0) {
        Close();
        MONITORINFO info{sizeof(info)};
        if (!GetMonitorInfoW(monitor, &info) &&
            !GetMonitorInfoW(MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY), &info)) return false;
        static const auto instance = GetModuleHandleW(nullptr);
        constexpr auto name = L"NativeHDRShot.CaptureNotification";
        WNDCLASSW wc{};
        wc.lpfnWndProc = Proc;
        wc.hInstance = instance;
        wc.lpszClassName = name;
        if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;

        owner_ = owner;
        command_ = command;
        title_ = title;
        detail_ = detail;
        accent_ = accent;
        seconds_ = delaySeconds;
        deadline_ = GetTickCount64() + delaySeconds * 1000;
        HWND hwnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
            name, title.c_str(), WS_POPUP, info.rcWork.left, info.rcWork.top, 1, 1,
            nullptr, nullptr, instance, this);
        if (!hwnd) return false;

        const UINT dpi = GetDpiForWindow(hwnd);
        const int width = MulDiv(374, dpi, 96), height = MulDiv(90, dpi, 96);
        const int margin = MulDiv(18, dpi, 96);
        const DWM_WINDOW_CORNER_PREFERENCE corner = DWMWCP_ROUND;
        DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, &corner, sizeof(corner));
        SetWindowDisplayAffinity(hwnd, WDA_EXCLUDEFROMCAPTURE);
        if (!SetTimer(hwnd, 1, delaySeconds ? 150 : 3800, nullptr) ||
            !SetWindowPos(hwnd, HWND_TOPMOST, info.rcWork.right - width - margin, info.rcWork.top + margin,
                          width, height, SWP_SHOWWINDOW | SWP_NOACTIVATE | SWP_NOOWNERZORDER)) {
            Close();
            return false;
        }
        return true;
    }

private:
    HWND window_ = nullptr, owner_ = nullptr;
    UINT command_ = 0, seconds_ = 0;
    ULONGLONG deadline_ = 0;
    COLORREF accent_ = 0;
    std::wstring title_, detail_;

    static LRESULT CALLBACK Proc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
        auto* self = reinterpret_cast<CaptureNotice*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (message == WM_NCCREATE) {
            self = static_cast<CaptureNotice*>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            self->window_ = hwnd;
        }
        if (!self) return DefWindowProcW(hwnd, message, wParam, lParam);
        switch (message) {
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_SETCURSOR:
            SetCursor(LoadCursorW(nullptr, self->command_ ? IDC_HAND : IDC_ARROW));
            return TRUE;
        case WM_LBUTTONUP: {
            const UINT command = self->command_;
            self->Close();
            if (command) SendMessageW(self->owner_, WM_COMMAND, command, 0);
            return 0;
        }
        case WM_TIMER: {
            if (!self->seconds_) {
                self->Close();
                return 0;
            }
            const auto now = GetTickCount64();
            if (now >= self->deadline_) {
                self->Close();
                return 0;
            }
            const auto left = static_cast<UINT>((self->deadline_ - now + 999) / 1000);
            if (self->seconds_ != left) {
                self->seconds_ = left;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_PAINT: self->Paint(hwnd); return 0;
        case WM_NCDESTROY:
            self->window_ = nullptr;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            break;
        }
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }

    void Paint(HWND hwnd) const {
        PAINTSTRUCT paint{};
        HDC dc = BeginPaint(hwnd, &paint);
        RECT client{};
        GetClientRect(hwnd, &client);
        const UINT dpi = GetDpiForWindow(hwnd);
        const auto px = [dpi](int value) { return MulDiv(value, dpi, 96); };
        const auto brush = static_cast<HBRUSH>(GetStockObject(DC_BRUSH));
        SetDCBrushColor(dc, RGB(28, 31, 36));
        FillRect(dc, &client, brush);
        RECT bar{0, 0, px(5), client.bottom};
        SetDCBrushColor(dc, accent_);
        FillRect(dc, &bar, brush);
        SetBkMode(dc, TRANSPARENT);
        const auto text = [&](PCWSTR label, bool title, RECT rect) {
            HFONT font = CreateFontW(-px(title ? 17 : 14), 0, 0, 0, title ? FW_SEMIBOLD : FW_NORMAL,
                FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
            auto old = SelectObject(dc, font);
            SetTextColor(dc, title ? RGB(255, 255, 255) : RGB(208, 215, 224));
            DrawTextW(dc, label, -1, &rect, DT_NOPREFIX | DT_END_ELLIPSIS | (title ? DT_SINGLELINE : DT_WORDBREAK));
            SelectObject(dc, old);
            DeleteObject(font);
        };
        wchar_t countdown[64]{};
        if (seconds_) swprintf_s(countdown, L"Captura en %u s", seconds_);
        text(seconds_ ? countdown : title_.c_str(), true, {px(22), px(14), client.right - px(16), px(40)});
        text(detail_.c_str(), false, {px(22), px(42), client.right - px(16), client.bottom - px(6)});
        EndPaint(hwnd, &paint);
    }
};
