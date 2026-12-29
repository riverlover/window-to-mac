#include "gesture/agent/mouse_drag.hpp"

#include <algorithm>
#include <cmath>

namespace gesture::agent {
namespace {

constexpr double kMinimumGain = 0.2;
constexpr double kMaximumGain = 4.0;
constexpr double kAbsoluteMaximum = 65535.0;

} // namespace

MouseDragInjector::~MouseDragInjector() {
    end();
}

bool MouseDragInjector::sendMouse(DWORD flags, LONG dx, LONG dy) noexcept {
    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dx = dx;
    input.mi.dy = dy;
    input.mi.dwFlags = flags;
    if (SendInput(1, &input, sizeof(input)) != 1) {
        lastError_ = GetLastError();
        return false;
    }
    lastError_ = 0;
    return true;
}

bool MouseDragInjector::begin(double gain) {
    if (dragging_) {
        end();
    }

    POINT cursor{};
    if (!GetCursorPos(&cursor)) {
        lastError_ = GetLastError();
        return false;
    }

    const auto monitor = MonitorFromPoint(
        POINT{cursor.x, cursor.y},
        MONITOR_DEFAULTTONEAREST);
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    if (!monitor || !GetMonitorInfoW(monitor, &info)) {
        lastError_ = GetLastError();
        return false;
    }

    virtualLeft_ = GetSystemMetrics(SM_XVIRTUALSCREEN);
    virtualTop_ = GetSystemMetrics(SM_YVIRTUALSCREEN);
    virtualWidth_ = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    virtualHeight_ = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    monitorRect_ = info.rcMonitor;
    monitorWidthPx_ = static_cast<double>(monitorRect_.right - monitorRect_.left);
    monitorHeightPx_ = static_cast<double>(monitorRect_.bottom - monitorRect_.top);
    if (virtualWidth_ <= 1 || virtualHeight_ <= 1 ||
        monitorWidthPx_ <= 0.0 || monitorHeightPx_ <= 0.0) {
        lastError_ = ERROR_INVALID_DATA;
        return false;
    }

    anchor_ = cursor;
    gain_ = std::clamp(gain, kMinimumGain, kMaximumGain);
    if (!sendMouse(MOUSEEVENTF_LEFTDOWN, 0, 0)) {
        return false;
    }
    dragging_ = true;
    return true;
}

bool MouseDragInjector::move(double dxNorm, double dyNorm) {
    if (!dragging_) {
        return false;
    }

    const auto targetX =
        static_cast<double>(anchor_.x) + dxNorm * monitorWidthPx_ * gain_;
    const auto targetY =
        static_cast<double>(anchor_.y) + dyNorm * monitorHeightPx_ * gain_;

    const auto normalizedX = std::clamp(
        (targetX - static_cast<double>(virtualLeft_)) *
            kAbsoluteMaximum / static_cast<double>(virtualWidth_ - 1),
        0.0,
        kAbsoluteMaximum);
    const auto normalizedY = std::clamp(
        (targetY - static_cast<double>(virtualTop_)) *
            kAbsoluteMaximum / static_cast<double>(virtualHeight_ - 1),
        0.0,
        kAbsoluteMaximum);

    return sendMouse(
        MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_VIRTUALDESK,
        static_cast<LONG>(std::lround(normalizedX)),
        static_cast<LONG>(std::lround(normalizedY)));
}

void MouseDragInjector::end() noexcept {
    if (!dragging_) {
        return;
    }
    dragging_ = false;
    (void)sendMouse(MOUSEEVENTF_LEFTUP, 0, 0);
}

} // namespace gesture::agent
