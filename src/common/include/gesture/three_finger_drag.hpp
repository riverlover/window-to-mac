#pragma once

#include "gesture/types.hpp"

#include <cstddef>
#include <cstdint>

namespace gesture {

// Detects a macOS-style three-finger drag on a Precision Touchpad.
//
// The detector is deliberately independent from GestureDetector (which owns
// the four-finger desktop gestures) so that a three-finger contact sequence
// can never leak into the four-finger state machine and vice versa.
struct ThreeFingerDragConfig {
    std::uint8_t requiredContacts{3};

    // Frames of the same contact set required before movement is allowed to
    // start a drag. A single stray frame should not press the mouse button.
    std::uint32_t stableFrameCount{2};

    // Every contact of the gesture must have landed within this window. This
    // keeps a third finger added to an ongoing two-finger scroll from turning
    // the scroll into a drag.
    double landingWindowMs{100.0};

    // Movement from the initial centroid required before the button is
    // pressed. This prevents a three-finger tap from becoming a click.
    double deadZoneMm{1.2};

    // A report gap longer than this ends an active drag. Precision touchpads
    // normally report continuously while contacts are present.
    double maximumFrameGapMs{500.0};

    // Exponential smoothing factor for the centroid. 1.0 disables smoothing.
    double positionFilterWeight{1.0};

    // Reject a single report whose centroid jumps by more than this distance,
    // which usually means a contact identifier was reused by a new finger.
    double maximumStepMm{25.0};
};

struct ThreeFingerDragUpdate {
    // A drag session is active after this frame (candidate or dragging).
    bool sessionActive{};
    // The left mouse button is held during this frame.
    bool dragging{};
    // This frame pressed the mouse button; displacement is the initial move.
    bool began{};
    // This frame released the mouse button. When dragging is also true the
    // consumer should apply the final displacement before releasing.
    bool ended{};
    // A candidate session was abandoned before any button press.
    bool cancelled{};
    // Displacement of the (filtered) centroid from the candidate origin.
    double displacementXNorm{};
    double displacementYNorm{};
    double displacementXMm{};
    double displacementYMm{};
    std::uint64_t sessionId{};
};

class ThreeFingerDragDetector {
public:
    ThreeFingerDragDetector() = default;
    explicit ThreeFingerDragDetector(ThreeFingerDragConfig config);

    // allowStart=false keeps tracking contact lifetimes and active sessions
    // but suppresses starting a new candidate (used while a four-finger
    // desktop gesture owns the touchpad).
    [[nodiscard]] ThreeFingerDragUpdate process(
        const ContactFrame& frame,
        bool allowStart = true);
    void reset() noexcept;

    [[nodiscard]] bool isDragging() const noexcept {
        return phase_ == Phase::Dragging;
    }
    [[nodiscard]] bool hasSession() const noexcept {
        return phase_ != Phase::Idle;
    }
    [[nodiscard]] const ThreeFingerDragConfig& config() const noexcept {
        return config_;
    }

private:
    enum class Phase {
        Idle,
        Candidate,
        Dragging
    };

    struct ActiveContact {
        std::uint16_t id{};
        double x{};
        double y{};
    };

    struct SeenContact {
        std::uint16_t id{};
        std::int64_t firstSeenNs{};
    };

    void beginCandidate(
        const ActiveContact* contacts,
        std::size_t count,
        std::int64_t timestampNs) noexcept;
    void clearSession() noexcept;
    bool updatePosition(
        const ActiveContact* contacts,
        std::size_t count,
        double panelWidthMm,
        double panelHeightMm,
        double frameGapMs) noexcept;
    void setDisplacement(ThreeFingerDragUpdate& update, double panelWidthMm, double panelHeightMm) const noexcept;
    [[nodiscard]] bool sameContactSet(
        const ActiveContact* contacts,
        std::size_t count) const noexcept;

    ThreeFingerDragConfig config_{};
    Phase phase_{Phase::Idle};
    std::uint64_t nextSessionId_{1};
    std::uint64_t sessionId_{};
    std::int64_t candidateStartNs_{};
    std::int64_t lastFrameNs_{};
    bool hasLastFrame_{};
    // After a session ends with fingers still down, wait until the touchpad
    // reports no contacts before starting another session. Otherwise a reused
    // contact id could immediately begin a second drag.
    bool blockedUntilRelease_{};
    std::uint32_t stableFrames_{};
    Point origin_{};
    Point filtered_{};
    Point previousRaw_{};
    std::array<std::uint16_t, kMaxContacts> sessionContactIds_{};
    std::size_t sessionContactCount_{};
    std::array<SeenContact, kMaxContacts> seen_{};
    std::size_t seenCount_{};
};

} // namespace gesture
