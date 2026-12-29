#include "gesture/three_finger_drag.hpp"

#include <algorithm>
#include <cmath>

namespace gesture {
namespace {

constexpr double kNanosecondsPerMillisecond = 1'000'000.0;
constexpr double kMinimumPanelMm = 20.0;
constexpr double kMaximumPanelMm = 400.0;
constexpr double kStepGuardWindowMs = 50.0;

double effectivePanelMm(double value, double fallback) noexcept {
    return value >= kMinimumPanelMm && value <= kMaximumPanelMm ? value : fallback;
}

template <typename ContactT>
Point centroidOf(const ContactT* contacts, std::size_t count) noexcept {
    Point centroid{};
    if (count == 0) {
        return centroid;
    }
    for (std::size_t i = 0; i < count; ++i) {
        centroid.x += contacts[i].x;
        centroid.y += contacts[i].y;
    }
    centroid.x /= static_cast<double>(count);
    centroid.y /= static_cast<double>(count);
    return centroid;
}

} // namespace

ThreeFingerDragDetector::ThreeFingerDragDetector(ThreeFingerDragConfig config)
    : config_(config) {}

void ThreeFingerDragDetector::beginCandidate(
    const ActiveContact* contacts,
    std::size_t count,
    std::int64_t timestampNs) noexcept {

    sessionId_ = nextSessionId_++;
    phase_ = Phase::Candidate;
    candidateStartNs_ = timestampNs;
    stableFrames_ = 1;
    sessionContactCount_ = std::min<std::size_t>(count, sessionContactIds_.size());
    for (std::size_t i = 0; i < sessionContactCount_; ++i) {
        sessionContactIds_[i] = contacts[i].id;
    }
    origin_ = centroidOf(contacts, count);
    filtered_ = origin_;
    previousRaw_ = origin_;
}

void ThreeFingerDragDetector::clearSession() noexcept {
    phase_ = Phase::Idle;
    sessionContactCount_ = 0;
    sessionContactIds_.fill(0);
    stableFrames_ = 0;
    candidateStartNs_ = 0;
    origin_ = {};
    filtered_ = {};
    previousRaw_ = {};
}

bool ThreeFingerDragDetector::sameContactSet(
    const ActiveContact* contacts,
    std::size_t count) const noexcept {

    if (count != sessionContactCount_) {
        return false;
    }
    for (std::size_t sessionIndex = 0; sessionIndex < sessionContactCount_; ++sessionIndex) {
        bool found = false;
        for (std::size_t contactIndex = 0; contactIndex < count; ++contactIndex) {
            if (contacts[contactIndex].id == sessionContactIds_[sessionIndex]) {
                found = true;
                break;
            }
        }
        if (!found) {
            return false;
        }
    }
    return true;
}

bool ThreeFingerDragDetector::updatePosition(
    const ActiveContact* contacts,
    std::size_t count,
    double panelWidthMm,
    double panelHeightMm,
    double frameGapMs) noexcept {

    const auto raw = centroidOf(contacts, count);
    const Point delta{raw.x - previousRaw_.x, raw.y - previousRaw_.y};
    previousRaw_ = raw;
    const auto stepMm = std::hypot(
        delta.x * panelWidthMm,
        delta.y * panelHeightMm);
    if (stepMm > config_.maximumStepMm && frameGapMs < kStepGuardWindowMs) {
        // A contact id was reused or a position glitch was reported. Keep the
        // current pointer displacement (both ends of the displacement move to
        // the new coordinate space) and resynchronise to the new raw position
        // so following moves are still tracked.
        filtered_.x += delta.x;
        filtered_.y += delta.y;
        origin_.x += delta.x;
        origin_.y += delta.y;
        return false;
    }

    const auto weight = std::clamp(config_.positionFilterWeight, 0.05, 1.0);
    if (weight >= 1.0) {
        filtered_ = raw;
        return true;
    }
    filtered_.x += (raw.x - filtered_.x) * weight;
    filtered_.y += (raw.y - filtered_.y) * weight;
    return true;
}

void ThreeFingerDragDetector::setDisplacement(
    ThreeFingerDragUpdate& update,
    double panelWidthMm,
    double panelHeightMm) const noexcept {

    update.displacementXNorm = filtered_.x - origin_.x;
    update.displacementYNorm = filtered_.y - origin_.y;
    update.displacementXMm = update.displacementXNorm * panelWidthMm;
    update.displacementYMm = update.displacementYNorm * panelHeightMm;
}

ThreeFingerDragUpdate ThreeFingerDragDetector::process(
    const ContactFrame& frame,
    bool allowStart) {
    ThreeFingerDragUpdate update{};

    std::array<ActiveContact, kMaxContacts> contacts{};
    std::size_t contactCount = 0;
    const auto boundedCount = std::min<std::size_t>(frame.contactCount, frame.contacts.size());
    for (std::size_t i = 0; i < boundedCount; ++i) {
        const auto& contact = frame.contacts[i];
        if (!contact.tip || !contact.confidence) {
            continue;
        }
        contacts[contactCount++] = ActiveContact{contact.id, contact.x, contact.y};
    }
    if (contactCount == 0) {
        blockedUntilRelease_ = false;
    }

    // Associate each current contact with the time it first landed. The table
    // is replaced every frame, so a lifted finger that lands again later is
    // treated as a fresh contact even when the device recycles its id.
    std::array<SeenContact, kMaxContacts> nextSeen{};
    std::size_t nextSeenCount = 0;
    for (std::size_t i = 0; i < contactCount; ++i) {
        auto firstSeenNs = frame.timestampNs;
        for (std::size_t seenIndex = 0; seenIndex < seenCount_; ++seenIndex) {
            if (seen_[seenIndex].id == contacts[i].id) {
                firstSeenNs = seen_[seenIndex].firstSeenNs;
                break;
            }
        }
        nextSeen[nextSeenCount++] = SeenContact{contacts[i].id, firstSeenNs};
    }

    const auto panelWidthMm = effectivePanelMm(frame.panelWidthMm, 100.0);
    const auto panelHeightMm = effectivePanelMm(frame.panelHeightMm, 70.0);

    const auto elapsedSinceLastFrameMs = hasLastFrame_
        ? static_cast<double>(frame.timestampNs - lastFrameNs_) / kNanosecondsPerMillisecond
        : 0.0;
    const auto timedOut = hasLastFrame_ &&
        elapsedSinceLastFrameMs > config_.maximumFrameGapMs;

    if (timedOut) {
        if (phase_ == Phase::Dragging) {
            update.dragging = true;
            update.ended = true;
            update.sessionId = sessionId_;
            setDisplacement(update, panelWidthMm, panelHeightMm);
        } else if (phase_ == Phase::Candidate) {
            update.cancelled = true;
            update.sessionId = sessionId_;
        }
        clearSession();
        blockedUntilRelease_ = contactCount > 0;
    } else if (phase_ == Phase::Idle) {
        if (allowStart && !blockedUntilRelease_ &&
            contactCount == config_.requiredContacts) {
            bool allFresh = true;
            const auto landingWindowNs = static_cast<std::int64_t>(
                config_.landingWindowMs * kNanosecondsPerMillisecond);
            for (std::size_t i = 0; i < nextSeenCount; ++i) {
                if (frame.timestampNs - nextSeen[i].firstSeenNs > landingWindowNs) {
                    allFresh = false;
                    break;
                }
            }
            if (allFresh) {
                beginCandidate(contacts.data(), contactCount, frame.timestampNs);
                update.sessionActive = true;
                update.sessionId = sessionId_;
            }
        }
    } else if (phase_ == Phase::Candidate) {
        if (contactCount != config_.requiredContacts ||
            !sameContactSet(contacts.data(), contactCount)) {
            update.cancelled = true;
            update.sessionId = sessionId_;
            clearSession();
            blockedUntilRelease_ = contactCount > 0;
        } else {
            ++stableFrames_;
            (void)updatePosition(
                contacts.data(),
                contactCount,
                panelWidthMm,
                panelHeightMm,
                elapsedSinceLastFrameMs);
            const auto panelStepMm = std::hypot(
                (filtered_.x - origin_.x) * panelWidthMm,
                (filtered_.y - origin_.y) * panelHeightMm);
            if (stableFrames_ >= config_.stableFrameCount &&
                panelStepMm >= config_.deadZoneMm) {
                phase_ = Phase::Dragging;
                update.sessionActive = true;
                update.dragging = true;
                update.began = true;
                update.sessionId = sessionId_;
                setDisplacement(update, panelWidthMm, panelHeightMm);
            } else {
                update.sessionActive = true;
                update.sessionId = sessionId_;
            }
        }
    } else { // Phase::Dragging
        if (contactCount != config_.requiredContacts ||
            !sameContactSet(contacts.data(), contactCount)) {
            update.dragging = true;
            update.ended = true;
            update.sessionId = sessionId_;
            setDisplacement(update, panelWidthMm, panelHeightMm);
            clearSession();
            blockedUntilRelease_ = contactCount > 0;
        } else {
            (void)updatePosition(
                contacts.data(),
                contactCount,
                panelWidthMm,
                panelHeightMm,
                elapsedSinceLastFrameMs);
            update.sessionActive = true;
            update.dragging = true;
            update.sessionId = sessionId_;
            setDisplacement(update, panelWidthMm, panelHeightMm);
        }
    }

    seen_ = nextSeen;
    seenCount_ = nextSeenCount;
    lastFrameNs_ = frame.timestampNs;
    hasLastFrame_ = true;
    return update;
}

void ThreeFingerDragDetector::reset() noexcept {
    phase_ = Phase::Idle;
    sessionId_ = 0;
    candidateStartNs_ = 0;
    lastFrameNs_ = 0;
    hasLastFrame_ = false;
    blockedUntilRelease_ = false;
    stableFrames_ = 0;
    origin_ = {};
    filtered_ = {};
    previousRaw_ = {};
    sessionContactCount_ = 0;
    sessionContactIds_.fill(0);
    seenCount_ = 0;
    seen_.fill(SeenContact{});
}

} // namespace gesture
