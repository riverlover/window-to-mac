#pragma once

#include <Windows.h>

#include <cstdint>

namespace gesture::agent {

// Translates normalized three-finger displacement into an absolute mouse drag.
//
// Absolute (MOUSEEVENTF_ABSOLUTE) movement is intentional: Windows applies
// pointer acceleration and ballistics to relative moves, which makes the
// drag gain depend on speed and ruins precise text selection.
class MouseDragInjector {
public:
    MouseDragInjector() = default;
    ~MouseDragInjector();

    MouseDragInjector(const MouseDragInjector&) = delete;
    MouseDragInjector& operator=(const MouseDragInjector&) = delete;

    // Captures the cursor anchor and presses the primary mouse button.
    bool begin(double gain);
    // Applies a normalized pointer displacement relative to the anchor. The
    // monitor under the anchor defines the full-panel-to-full-screen scale.
    bool move(double dxNorm, double dyNorm);
    // Releases the primary button if it is held.
    void end() noexcept;
    // Alias used by reset paths.
    void release() noexcept {
        end();
    }

    [[nodiscard]] bool isDragging() const noexcept {
        return dragging_;
    }
    [[nodiscard]] DWORD lastError() const noexcept {
        return lastError_;
    }

private:
    bool sendMouse(DWORD flags, LONG dx, LONG dy) noexcept;

    bool dragging_{};
    double gain_{1.0};
    POINT anchor_{};
    RECT monitorRect_{};
    double monitorWidthPx_{};
    double monitorHeightPx_{};
    int virtualLeft_{};
    int virtualTop_{};
    int virtualWidth_{};
    int virtualHeight_{};
    DWORD lastError_{};
};

} // namespace gesture::agent
