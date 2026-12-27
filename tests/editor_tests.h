#pragma once

// Called only by ClipboardTests, on its isolated window station.
inline void EditorClipboardTests() {
    USEROBJECTFLAGS flags{};
    Require(GetUserObjectInformationW(GetProcessWindowStation(), UOI_FLAGS, &flags, sizeof(flags), nullptr) &&
            !(flags.dwFlags & WSF_VISIBLE), "editor tests require a private clipboard");
    HWND owner = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    Require(owner != nullptr, "editor test clipboard owner");
    auto publish = [&](const Image& image) {
        std::wstring error;
        DWORD sequence = 0;
        Require(CopySdrToClipboard(owner, image.width, image.height, image.stride, image.pixels.data(),
                                   error, EncodeClipboardPng, &sequence), "publish editor test image");
        Require(sequence && sequence == GetClipboardSequenceNumber(), "published sequence survives CloseClipboard");
        return sequence;
    };
    auto readPng = [&] {
        Require(OpenClipboard(owner) != FALSE, "open edited PNG");
        struct Close { ~Close() { CloseClipboard(); } } close;
        HGLOBAL data = GetClipboardData(RegisterClipboardFormatW(L"PNG"));
        Require(data != nullptr, "editor published PNG");
        ComPtr<IStream> stream;
        check_hresult(CreateStreamOnHGlobal(data, FALSE, &stream));
        return Decode(stream.Get());
    };
    const auto source = TestImage(256, 128);
    const DWORD original = publish(source);
    HWND editor = capture_editor::Editor::Open(source, {}, L"test.png", original);
    Require(editor != nullptr, "editor redaction window");
    auto px = [&](int value) { return MulDiv(value, GetDpiForWindow(editor), 96); };
    auto click = [&](int id) { SendDlgItemMessageW(editor, id, BM_CLICK, 0, 0); };
    auto drag = [&](int x, int y, int endX, int endY) {
        SendMessageW(editor, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y));
        SendMessageW(editor, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(endX, endY));
        SendMessageW(editor, WM_LBUTTONUP, 0, MAKELPARAM(endX, endY));
    };
    auto status = [&] {
        wchar_t text[200]{};
        GetDlgItemTextW(editor, 321, text, static_cast<int>(std::size(text)));
        return std::wstring(text);
    };
    auto hidden = [](const Image& image, UINT x, UINT y) {
        Require(x < image.width && y < image.height, "editor image bounds");
        const auto* p = image.pixels.data() + image.stride * y + x * 4;
        return !p[0] && !p[1] && !p[2] && p[3] == 255;
    };
    capture_editor::Stroke fractional;
    fractional.tool = capture_editor::Tool::Redact;
    fractional.points = {{5.01f, 4.20f}, {1.95f, 1.99f}};
    const auto covered = capture_editor::ApplyStroke(source, fractional);
    Require(hidden(covered, 1, 1) && hidden(covered, 5, 4) && !hidden(covered, 6, 4),
            "reverse mask covers partial pixels without changing neighbours");
    SendDlgItemMessageW(editor, 314, CB_SETCURSEL, static_cast<WPARAM>(capture_editor::Tool::Redact), 0);
    RECT client{};
    GetClientRect(editor, &client);
    const int x = client.right / 2, y = (client.bottom + px(94) + px(7) - px(59)) / 2;
    drag(x - 10, y - 10, x + 10, y + 10);
    Require(hidden(readPng(), 128, 64) && status().find(L"Lista para pegar") != std::wstring::npos,
            "first redaction replaces original clipboard image");
    drag(x + 40, y + 10, x + 20, y - 10);
    const DWORD masked = GetClipboardSequenceNumber();
    const auto second = readPng();
    Require(hidden(second, 128, 64) && hidden(second, 158, 64), "second redaction updates previous edit");
    click(312); // Undo.
    Require(masked == GetClipboardSequenceNumber() && hidden(readPng(), 158, 64), "undo never publishes unmasked pixels");
    click(313); // Redo.
    const auto otherImage = TestImage(13, 9);
    const DWORD external = publish(otherImage);
    drag(x - 40, y - 10, x - 20, y + 10);
    Require(external == GetClipboardSequenceNumber() && readPng().pixels == otherImage.pixels &&
            status().find(L"Ctrl+C") != std::wstring::npos, "redaction preserves external clipboard and warns");
    std::wstring error;
    Require(!CopySdrToClipboard(editor, source.width, source.height, source.stride, source.pixels.data(),
                                error, EncodeClipboardPng, nullptr, masked) &&
            external == GetClipboardSequenceNumber(), "publisher rejects stale sequence under clipboard lock");
    click(310); // Explicit copy is permitted to replace the external image.
    const auto edited = readPng();
    Require(hidden(edited, 98, 64) && hidden(edited, 128, 64) && hidden(edited, 158, 64), "copy all masks explicitly");
    DestroyWindow(editor);
    const DWORD unchanged = publish(otherImage);
    editor = capture_editor::Editor::Open(source, {}, L"reopened.png");
    Require(editor != nullptr, "reopen without clipboard ownership");
    SendDlgItemMessageW(editor, 314, CB_SETCURSEL, static_cast<WPARAM>(capture_editor::Tool::Redact), 0);
    drag(x - 10, y - 10, x + 10, y + 10);
    Require(unchanged == GetClipboardSequenceNumber() && status().find(L"Ctrl+C") != std::wstring::npos,
            "unknown sequence never permits an automatic copy");
    DestroyWindow(editor);

    // At 1:1, pan to an edge and crop. The result must match physical source pixels.
    const auto desktop = TestImage(3840, 2160);
    editor = capture_editor::Editor::Open(desktop, {}, L"4k.png");
    Require(editor != nullptr, "editor zoom window");
    click(320);
    Require(IsDlgButtonChecked(editor, 320) == BST_CHECKED, "actual size selected");
    const int left = px(16), top = px(94) + px(7);
    SendMessageW(editor, WM_MBUTTONDOWN, MK_MBUTTON, MAKELPARAM(left + 30, top + 30));
    SendMessageW(editor, WM_MOUSEMOVE, MK_MBUTTON, MAKELPARAM(12000, 12000));
    SendMessageW(editor, WM_MBUTTONUP, 0, MAKELPARAM(12000, 12000));
    SendDlgItemMessageW(editor, 314, CB_SETCURSEL, static_cast<WPARAM>(capture_editor::Tool::Crop), 0);
    drag(left + 4, top + 6, left + 36, top + 30);
    click(319);
    Require(IsDlgButtonChecked(editor, 319) == BST_CHECKED, "fit selected");
    click(310);
    const auto crop = readPng();
    Require(crop.width == 32 && crop.height == 24 &&
            crop.pixels == capture_editor::Crop(desktop, {4, 6, 36, 30}).pixels, "1:1 pan and crop coordinates");
    DestroyWindow(editor);
    DestroyWindow(owner);
    std::cout << "PASS: editor masks, external clipboard, undo, explicit copy and 4K pan/crop\n";
}
