#include "gesture/agent/mouse_drag.hpp"
#include "gesture/three_finger_drag.hpp"
#include "gesture/types.hpp"

#include <Windows.h>

#include <chrono>
#include <cstdio>

namespace {

constexpr wchar_t kWindowClass[] = L"ThreeFingerDragPreviewWindow";
constexpr wchar_t kWindowTitle[] = L"Three Finger Drag Preview";

constexpr wchar_t kSampleText[] =
    L"The quick brown fox jumps over the lazy dog. "
    L"Pack my box with five dozen liquor jugs. "
    L"How vexingly quick daft zebras jump!\r\n"
    L"Three finger drag should select this text. "
    L"Another line of text for the selection test.\r\n"
    L"0123456789 abcdefghijklmnopqrstuvwxyz ABCDEFGHIJKLMNOPQRSTUVWXYZ\r\n"
    L"Repeated text repeated text repeated text repeated text.\r\n"
    L"The last line is only here so that clicks near the top have text below.";

HWND g_window{};
HWND g_edit{};
HFONT g_font{};

void pumpMessages(int milliseconds) {
    const auto deadline = std::chrono::steady_clock::now() +
        std::chrono::milliseconds(milliseconds);
    MSG message{};
    do {
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        Sleep(4);
    } while (std::chrono::steady_clock::now() < deadline);
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

gesture::ContactFrame makeFrame(
    const std::chrono::steady_clock::time_point& start,
    double dxNorm,
    std::uint8_t contactCount) {

    gesture::ContactFrame frame{};
    frame.timestampNs = std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now() - start).count();
    frame.sequence = static_cast<std::uint32_t>(frame.timestampNs / 1'000'000);
    frame.panelWidthMm = 100.0;
    frame.panelHeightMm = 70.0;
    frame.reportedContactCount = contactCount;
    frame.contactCount = contactCount;
    constexpr double baseX[] = {0.25, 0.50, 0.75};
    for (std::uint8_t i = 0; i < contactCount; ++i) {
        frame.contacts[i] = gesture::Contact{
            static_cast<std::uint16_t>(i + 1),
            baseX[i] + dxNorm,
            0.50,
            true,
            true};
    }
    return frame;
}

LRESULT CALLBACK windowProcedure(
    HWND window,
    UINT message,
    WPARAM wParam,
    LPARAM lParam) {
    if (message == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

} // namespace

int main() {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.lpfnWndProc = windowProcedure;
    windowClass.lpszClassName = kWindowClass;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassExW(&windowClass)) {
        std::printf("RegisterClassEx failed: %lu\n", GetLastError());
        return 1;
    }

    g_window = CreateWindowExW(
        WS_EX_TOPMOST,
        kWindowClass,
        kWindowTitle,
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        100,
        100,
        1120,
        460,
        nullptr,
        nullptr,
        windowClass.hInstance,
        nullptr);
    if (!g_window) {
        std::printf("CreateWindowEx failed: %lu\n", GetLastError());
        return 1;
    }

    g_font = CreateFontW(
        -18,
        0,
        0,
        0,
        FW_NORMAL,
        FALSE,
        FALSE,
        FALSE,
        DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE,
        L"Consolas");
    g_edit = CreateWindowExW(
        0,
        L"EDIT",
        kSampleText,
        WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL |
            ES_MULTILINE | ES_LEFT | ES_AUTOVSCROLL | ES_NOHIDESEL,
        20,
        20,
        1070,
        380,
        g_window,
        nullptr,
        windowClass.hInstance,
        nullptr);
    if (!g_edit) {
        std::printf("CreateWindowEx(EDIT) failed: %lu\n", GetLastError());
        return 1;
    }
    SendMessageW(g_edit, WM_SETFONT, reinterpret_cast<WPARAM>(g_font), TRUE);

    ShowWindow(g_window, SW_SHOW);
    UpdateWindow(g_window);
    SetForegroundWindow(g_window);
    SetFocus(g_edit);
    pumpMessages(150);

    RECT editRect{};
    GetWindowRect(g_edit, &editRect);
    const POINT startPoint{
        editRect.left + 40,
        editRect.top + 18};
    SetCursorPos(startPoint.x, startPoint.y);
    pumpMessages(100);

    gesture::ThreeFingerDragConfig config{};
    gesture::ThreeFingerDragDetector detector(config);
    gesture::agent::MouseDragInjector injector;
    constexpr double gain = 1.0;
    constexpr double targetDxNorm = 0.10;

    const auto frameStart = std::chrono::steady_clock::now();
    auto dispatch = [&](const gesture::ThreeFingerDragUpdate& update) {
        if (update.began) {
            if (!injector.begin(gain)) {
                std::printf("begin failed: %lu\n", injector.lastError());
            }
        }
        if ((update.began || update.dragging) && injector.isDragging()) {
            if (!injector.move(
                    update.displacementXNorm,
                    update.displacementYNorm)) {
                std::printf("move failed: %lu\n", injector.lastError());
            }
        }
        if (update.ended) {
            injector.end();
        }
    };

    POINT before{};
    GetCursorPos(&before);

    (void)detector.process(makeFrame(frameStart, 0.0, 3));
    pumpMessages(12);
    (void)detector.process(makeFrame(frameStart, 0.0, 3));
    pumpMessages(12);

    constexpr int kSteps = 14;
    for (int step = 1; step <= kSteps; ++step) {
        const auto dx = targetDxNorm * static_cast<double>(step) / kSteps;
        const auto update = detector.process(makeFrame(frameStart, dx, 3));
        dispatch(update);
        pumpMessages(12);
    }
    const auto finalUpdate = detector.process(makeFrame(frameStart, targetDxNorm, 0));
    dispatch(finalUpdate);
    pumpMessages(200);

    DWORD selectedStart = 0;
    DWORD selectedEnd = 0;
    SendMessageW(
        g_edit,
        EM_GETSEL,
        reinterpret_cast<WPARAM>(&selectedStart),
        reinterpret_cast<LPARAM>(&selectedEnd));

    POINT after{};
    GetCursorPos(&after);
    const auto monitor = MonitorFromPoint(after, MONITOR_DEFAULTTONEAREST);
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    GetMonitorInfoW(monitor, &info);
    const auto expectedDx =
        targetDxNorm * static_cast<double>(info.rcMonitor.right - info.rcMonitor.left) * gain;

    std::printf(
        "cursor before=%ld,%ld after=%ld,%ld expectedDx=%.1f actualDx=%ld\n",
        before.x,
        before.y,
        after.x,
        after.y,
        expectedDx,
        static_cast<long>(after.x - before.x));
    std::printf(
        "edit selection start=%lu end=%lu selectedChars=%lu\n",
        selectedStart,
        selectedEnd,
        selectedEnd > selectedStart ? selectedEnd - selectedStart : 0);

    bool passed = selectedEnd > selectedStart &&
        std::abs(static_cast<double>(after.x - before.x) - expectedDx) <= 4.0;
    if (!passed) {
        // Still release the button if the detector never ended the drag.
        injector.end();
    }

    pumpMessages(100);
    DestroyWindow(g_window);
    pumpMessages(50);
    DeleteObject(g_font);
    std::printf("%s\n", passed ? "PASS: text was selected by the synthetic three-finger drag" : "FAIL");
    return passed ? 0 : 2;
}
