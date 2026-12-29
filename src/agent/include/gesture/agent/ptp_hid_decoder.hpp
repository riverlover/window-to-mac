#pragma once

#include "gesture/types.hpp"

#include <Windows.h>
#include <hidsdi.h>
#include <hidpi.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace gesture::agent {

// Decodes a standard Precision Touchpad HID report with the Windows HID
// parser. Unlike the hard-coded Synaptics layout in the original project,
// this path works with other PTP devices (for example ELAN I2C touchpads).
class PrecisionTouchpadDecoder {
public:
    ~PrecisionTouchpadDecoder();
    PrecisionTouchpadDecoder(const PrecisionTouchpadDecoder&) = delete;
    PrecisionTouchpadDecoder& operator=(const PrecisionTouchpadDecoder&) = delete;

    [[nodiscard]] static std::unique_ptr<PrecisionTouchpadDecoder> open(
        const std::wstring& devicePath);

    [[nodiscard]] bool decode(
        const std::uint8_t* report,
        std::size_t reportBytes,
        std::int64_t timestampNs,
        std::uint32_t sequence,
        gesture::ContactFrame& frame) const;

    [[nodiscard]] const std::wstring& devicePath() const noexcept {
        return devicePath_;
    }
    [[nodiscard]] std::uint16_t inputReportByteLength() const noexcept {
        return inputReportByteLength_;
    }
    [[nodiscard]] std::size_t contactSlotCount() const noexcept {
        return contactCount_;
    }
    [[nodiscard]] double panelWidthMm() const noexcept {
        return panelWidthMm_;
    }
    [[nodiscard]] double panelHeightMm() const noexcept {
        return panelHeightMm_;
    }

private:
    struct ContactLayout {
        USHORT linkCollection{};
        LONG xLogicalMin{};
        LONG xLogicalMax{};
        LONG yLogicalMin{};
        LONG yLogicalMax{};
        bool hasContactId{};
        bool hasConfidence{};
    };

    PrecisionTouchpadDecoder(
        std::wstring devicePath,
        void* preparsedData,
        const HIDP_CAPS& capabilities);

    [[nodiscard]] bool initialize();

    std::wstring devicePath_;
    void* preparsedData_{};
    HIDP_CAPS capabilities_{};
    std::uint16_t inputReportByteLength_{};
    std::vector<ContactLayout> contacts_;
    std::size_t contactCount_{};
    double panelWidthMm_{100.0};
    double panelHeightMm_{70.0};
};

// Finds the Precision Touchpad HID interfaces once, then maps Raw Input
// devices to their decoder. Raw Input device names are usually the HID
// interface paths, but the matching falls back to the only known PTP when a
// name differs between the two APIs.
class PtpHidDecoderCache {
public:
    PtpHidDecoderCache() = default;
    ~PtpHidDecoderCache();

    void refresh();
    void clear();

    [[nodiscard]] PrecisionTouchpadDecoder* decoderFor(HANDLE rawInputDevice);
    [[nodiscard]] std::size_t decoderCount() const noexcept {
        return decoders_.size();
    }
    [[nodiscard]] const std::vector<std::wstring>& devicePaths() const noexcept {
        return paths_;
    }
    [[nodiscard]] const PrecisionTouchpadDecoder* firstDecoder() const noexcept {
        return decoders_.empty() ? nullptr : decoders_.front().get();
    }

private:
    struct HandleBinding {
        HANDLE rawInputDevice{};
        PrecisionTouchpadDecoder* decoder{};
    };

    std::vector<std::unique_ptr<PrecisionTouchpadDecoder>> decoders_;
    std::vector<std::wstring> paths_;
    std::vector<HandleBinding> bindings_;
};

} // namespace gesture::agent
