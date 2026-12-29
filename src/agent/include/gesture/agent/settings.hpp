#pragma once

#include <string>

namespace gesture::agent {

struct AgentSettings {
    bool enabled{true};
    bool pageSlide{true};
    bool windowOverview{true};
    bool threeFingerDrag{true};
    // Pointer pixels per normalized touchpad panel unit, in percent. A value
    // of 100 maps a full-panel horizontal sweep to the monitor width.
    int dragGainPercent{100};
    bool autoStart{};
};

[[nodiscard]] AgentSettings loadSettings();
void saveSettings(const AgentSettings& settings);

[[nodiscard]] bool isAutoStartEnabled();
[[nodiscard]] bool setAutoStartEnabled(bool enabled);

[[nodiscard]] std::wstring currentExecutablePath();
void openWindowsTouchpadSettings();

} // namespace gesture::agent
