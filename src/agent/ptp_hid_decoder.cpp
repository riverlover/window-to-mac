#include "gesture/agent/ptp_hid_decoder.hpp"

#include <Windows.h>
#include <hidsdi.h>
#include <hidpi.h>
#include <setupapi.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cwctype>

namespace gesture::agent {
namespace {

constexpr GUID kHidClassGuid = {
    0x4D1E55B2,
    0xF16F,
    0x11CF,
    {0x88, 0xCB, 0x00, 0x11, 0x11, 0x00, 0x00, 0x30}};

constexpr USAGE kDigitizerPage = 0x0D;
constexpr USAGE kGenericDesktopPage = 0x01;
constexpr USAGE kTouchPadUsage = 0x05;
constexpr USAGE kTipSwitch = 0x42;
constexpr USAGE kConfidence = 0x47;
constexpr USAGE kContactIdentifier = 0x51;
constexpr USAGE kContactCount = 0x54;
constexpr USAGE kScanTime = 0x56;
constexpr USAGE kX = 0x30;
constexpr USAGE kY = 0x31;

struct HandleCloser {
    void operator()(HANDLE handle) const noexcept {
        if (handle != INVALID_HANDLE_VALUE && handle) {
            CloseHandle(handle);
        }
    }
};
using UniqueHandle = std::unique_ptr<void, HandleCloser>;

struct PreparseCloser {
    void operator()(PHIDP_PREPARSED_DATA data) const noexcept {
        if (data) {
            HidD_FreePreparsedData(data);
        }
    }
};
using UniquePreparsed = std::unique_ptr<_HIDP_PREPARSED_DATA, PreparseCloser>;

template <typename Caps>
bool usageInRange(const Caps& caps, USAGE usage) noexcept {
    if (caps.IsRange) {
        return caps.Range.UsageMin <= usage && usage <= caps.Range.UsageMax;
    }
    return caps.NotRange.Usage == usage;
}

double unitToMillimetres(int unit, int exponent) noexcept {
    double baseMillimetres = 1.0;
    switch (unit) {
    case 0x01: baseMillimetres = 1000.0; break; // SI linear: metre.
    case 0x11: baseMillimetres = 10.0; break;   // SI linear: centimetre.
    case 0x13: baseMillimetres = 25.4; break;   // English linear: inch.
    default: baseMillimetres = 1.0; break;
    }
    return baseMillimetres * std::pow(10.0, static_cast<double>(exponent));
}

int signedUnitExponent(USHORT unitsExp) noexcept {
    // Windows reports the HID 4-bit two's-complement exponent as a nibble
    // (0xD for -3), but some builds already sign-extend it. Handle both.
    int exponent = static_cast<int>(unitsExp & 0x0FU);
    if (exponent >= 8) {
        exponent -= 16;
    }
    return exponent;
}

bool validPanelMm(double value) noexcept {
    return value >= 20.0 && value <= 400.0;
}

std::wstring normalizedDeviceName(const std::wstring& name) {
    std::wstring result = name;
    const auto suffix = result.find(L"#{");
    if (suffix != std::wstring::npos) {
        result.resize(suffix);
    }
    std::transform(
        result.begin(),
        result.end(),
        result.begin(),
        [](wchar_t ch) {
            return static_cast<wchar_t>(std::towlower(ch));
        });
    return result;
}

std::wstring rawInputDeviceName(HANDLE device) {
    UINT chars = 0;
    if (GetRawInputDeviceInfoW(device, RIDI_DEVICENAME, nullptr, &chars) == UINT_MAX ||
        chars == 0) {
        return {};
    }
    std::wstring name(chars, L'\0');
    if (GetRawInputDeviceInfoW(device, RIDI_DEVICENAME, name.data(), &chars) == UINT_MAX) {
        return {};
    }
    name.resize(chars);
    while (!name.empty() && name.back() == L'\0') {
        name.pop_back();
    }
    return name;
}

} // namespace

PrecisionTouchpadDecoder::PrecisionTouchpadDecoder(
    std::wstring devicePath,
    void* preparsedData,
    const HIDP_CAPS& capabilities)
    : devicePath_(std::move(devicePath)),
      preparsedData_(preparsedData),
      capabilities_(capabilities) {

    inputReportByteLength_ = capabilities_.InputReportByteLength;
}

PrecisionTouchpadDecoder::~PrecisionTouchpadDecoder() {
    if (preparsedData_) {
        HidD_FreePreparsedData(
            reinterpret_cast<PHIDP_PREPARSED_DATA>(preparsedData_));
    }
}

std::unique_ptr<PrecisionTouchpadDecoder> PrecisionTouchpadDecoder::open(
    const std::wstring& devicePath) {

    UniqueHandle device(CreateFileW(
        devicePath.c_str(),
        0,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr));
    if (device.get() == INVALID_HANDLE_VALUE) {
        return nullptr;
    }

    PHIDP_PREPARSED_DATA preparsed = nullptr;
    if (!HidD_GetPreparsedData(device.get(), &preparsed) || !preparsed) {
        return nullptr;
    }
    UniquePreparsed ownedPreparsed(preparsed);
    HIDP_CAPS capabilities{};
    if (HidP_GetCaps(preparsed, &capabilities) != HIDP_STATUS_SUCCESS) {
        return nullptr;
    }
    if (capabilities.UsagePage != kDigitizerPage ||
        capabilities.Usage != kTouchPadUsage) {
        return nullptr;
    }

    auto decoder = std::unique_ptr<PrecisionTouchpadDecoder>(
        new PrecisionTouchpadDecoder(devicePath, nullptr, capabilities));
    decoder->preparsedData_ = ownedPreparsed.release();
    if (!decoder->initialize()) {
        return nullptr;
    }
    return decoder;
}

bool PrecisionTouchpadDecoder::initialize() {
    auto* preparsed = reinterpret_cast<PHIDP_PREPARSED_DATA>(preparsedData_);
    if (!preparsed) {
        return false;
    }

    USHORT buttonCount = capabilities_.NumberInputButtonCaps;
    std::vector<HIDP_BUTTON_CAPS> buttonCaps(buttonCount);
    if (buttonCount > 0) {
        const auto status = HidP_GetButtonCaps(
            HidP_Input,
            buttonCaps.data(),
            &buttonCount,
            preparsed);
        if (status != HIDP_STATUS_SUCCESS) {
            return false;
        }
        buttonCaps.resize(buttonCount);
    }

    std::vector<USHORT> contactCollections;
    for (const auto& caps : buttonCaps) {
        if (caps.UsagePage != kDigitizerPage ||
            !usageInRange(caps, kTipSwitch)) {
            continue;
        }
        if (std::find(
                contactCollections.begin(),
                contactCollections.end(),
                caps.LinkCollection) == contactCollections.end()) {
            contactCollections.push_back(caps.LinkCollection);
        }
    }
    std::sort(contactCollections.begin(), contactCollections.end());
    if (contactCollections.size() > gesture::kMaxContacts) {
        contactCollections.resize(gesture::kMaxContacts);
    }
    if (contactCollections.empty()) {
        return false;
    }

    USHORT valueCount = capabilities_.NumberInputValueCaps;
    std::vector<HIDP_VALUE_CAPS> valueCaps(valueCount);
    if (valueCount > 0) {
        const auto status = HidP_GetValueCaps(
            HidP_Input,
            valueCaps.data(),
            &valueCount,
            preparsed);
        if (status != HIDP_STATUS_SUCCESS) {
            return false;
        }
        valueCaps.resize(valueCount);
    }

    contacts_.clear();
    bool havePanelWidth = false;
    bool havePanelHeight = false;
    for (const auto linkCollection : contactCollections) {
        ContactLayout layout{};
        layout.linkCollection = linkCollection;

        bool haveX = false;
        bool haveY = false;
        for (const auto& caps : valueCaps) {
            if (caps.LinkCollection != linkCollection) {
                continue;
            }
            if (caps.UsagePage == kGenericDesktopPage && usageInRange(caps, kX)) {
                layout.xLogicalMin = caps.LogicalMin;
                layout.xLogicalMax = caps.LogicalMax;
                haveX = true;
                const auto physicalSpan =
                    static_cast<double>(caps.PhysicalMax) -
                    static_cast<double>(caps.PhysicalMin);
                if (physicalSpan > 0.0) {
                    const auto widthMm = physicalSpan * unitToMillimetres(
                        static_cast<int>(caps.Units),
                        signedUnitExponent(caps.UnitsExp));
                    if (validPanelMm(widthMm) && !havePanelWidth) {
                        panelWidthMm_ = widthMm;
                        havePanelWidth = true;
                    }
                }
            } else if (caps.UsagePage == kGenericDesktopPage && usageInRange(caps, kY)) {
                layout.yLogicalMin = caps.LogicalMin;
                layout.yLogicalMax = caps.LogicalMax;
                haveY = true;
                const auto physicalSpan =
                    static_cast<double>(caps.PhysicalMax) -
                    static_cast<double>(caps.PhysicalMin);
                if (physicalSpan > 0.0) {
                    const auto heightMm = physicalSpan * unitToMillimetres(
                        static_cast<int>(caps.Units),
                        signedUnitExponent(caps.UnitsExp));
                    if (validPanelMm(heightMm) && !havePanelHeight) {
                        panelHeightMm_ = heightMm;
                        havePanelHeight = true;
                    }
                }
            } else if (caps.UsagePage == kDigitizerPage &&
                       usageInRange(caps, kContactIdentifier)) {
                layout.hasContactId = true;
            }
        }
        if (!haveX || !haveY) {
            continue;
        }
        for (const auto& caps : buttonCaps) {
            if (caps.UsagePage == kDigitizerPage &&
                caps.LinkCollection == linkCollection &&
                usageInRange(caps, kConfidence)) {
                layout.hasConfidence = true;
                break;
            }
        }
        contacts_.push_back(layout);
    }

    contactCount_ = contacts_.size();
    if (contactCount_ == 0) {
        return false;
    }
    return true;
}

bool PrecisionTouchpadDecoder::decode(
    const std::uint8_t* report,
    std::size_t reportBytes,
    std::int64_t timestampNs,
    std::uint32_t sequence,
    gesture::ContactFrame& frame) const {

    if (!report || reportBytes == 0 || !preparsedData_) {
        return false;
    }
    auto* preparsed = reinterpret_cast<PHIDP_PREPARSED_DATA>(
        const_cast<void*>(preparsedData_));

    struct Sample {
        bool tip{};
        bool confidence{};
        ULONG id{};
        ULONG x{};
        ULONG y{};
    };
    std::array<Sample, gesture::kMaxContacts> samples{};
    std::size_t activeCount = 0;

    for (std::size_t index = 0; index < contactCount_; ++index) {
        const auto& layout = contacts_[index];
        auto& sample = samples[index];

        USAGE usages[8]{};
        ULONG usageLength = static_cast<ULONG>(std::size(usages));
        const auto usagesStatus = HidP_GetUsages(
            HidP_Input,
            kDigitizerPage,
            layout.linkCollection,
            usages,
            &usageLength,
            preparsed,
            reinterpret_cast<PCHAR>(const_cast<std::uint8_t*>(report)),
            static_cast<ULONG>(reportBytes));
        sample.confidence = !layout.hasConfidence;
        if (usagesStatus == HIDP_STATUS_SUCCESS) {
            for (ULONG i = 0; i < usageLength && i < std::size(usages); ++i) {
                if (usages[i] == kTipSwitch) {
                    sample.tip = true;
                } else if (usages[i] == kConfidence) {
                    sample.confidence = true;
                }
            }
        }

        ULONG value = 0;
        if (HidP_GetUsageValue(
                HidP_Input,
                kGenericDesktopPage,
                layout.linkCollection,
                kX,
                &value,
                preparsed,
                reinterpret_cast<PCHAR>(const_cast<std::uint8_t*>(report)),
                static_cast<ULONG>(reportBytes)) != HIDP_STATUS_SUCCESS) {
            return false;
        }
        sample.x = value;
        if (HidP_GetUsageValue(
                HidP_Input,
                kGenericDesktopPage,
                layout.linkCollection,
                kY,
                &value,
                preparsed,
                reinterpret_cast<PCHAR>(const_cast<std::uint8_t*>(report)),
                static_cast<ULONG>(reportBytes)) != HIDP_STATUS_SUCCESS) {
            return false;
        }
        sample.y = value;

        if (layout.hasContactId) {
            if (HidP_GetUsageValue(
                    HidP_Input,
                    kDigitizerPage,
                    layout.linkCollection,
                    kContactIdentifier,
                    &value,
                    preparsed,
                    reinterpret_cast<PCHAR>(const_cast<std::uint8_t*>(report)),
                    static_cast<ULONG>(reportBytes)) != HIDP_STATUS_SUCCESS) {
                return false;
            }
            sample.id = value;
        } else {
            sample.id = static_cast<ULONG>(index + 1);
        }
        if (sample.tip && sample.confidence) {
            ++activeCount;
        }
    }

    ULONG reportedCount = static_cast<ULONG>(activeCount);
    bool haveReportedCount = false;
    if (HidP_GetUsageValue(
            HidP_Input,
            kDigitizerPage,
            0,
            kContactCount,
            &reportedCount,
            preparsed,
            reinterpret_cast<PCHAR>(const_cast<std::uint8_t*>(report)),
            static_cast<ULONG>(reportBytes)) == HIDP_STATUS_SUCCESS) {
        haveReportedCount = true;
    } else {
        reportedCount = static_cast<ULONG>(activeCount);
    }
    if (reportedCount > contactCount_) {
        return false;
    }
    auto frameContactCount = static_cast<std::size_t>(reportedCount);
    if (frameContactCount < activeCount) {
        frameContactCount = activeCount;
    }
    if (frameContactCount > contactCount_) {
        return false;
    }

    ULONG scanTime = 0;
    (void)HidP_GetUsageValue(
        HidP_Input,
        kDigitizerPage,
        0,
        kScanTime,
        &scanTime,
        preparsed,
        reinterpret_cast<PCHAR>(const_cast<std::uint8_t*>(report)),
        static_cast<ULONG>(reportBytes));

    frame = {};
    frame.timestampNs = timestampNs;
    frame.sequence = sequence;
    frame.reportedContactCount = static_cast<std::uint8_t>(
        haveReportedCount ? reportedCount : frameContactCount);
    frame.contactCount = static_cast<std::uint8_t>(frameContactCount);
    frame.scanTime = static_cast<std::uint16_t>(scanTime);
    frame.panelWidthMm = panelWidthMm_;
    frame.panelHeightMm = panelHeightMm_;

    for (std::size_t index = 0; index < frameContactCount; ++index) {
        const auto& layout = contacts_[index];
        const auto& sample = samples[index];
        const auto xSpan = layout.xLogicalMax - layout.xLogicalMin;
        const auto ySpan = layout.yLogicalMax - layout.yLogicalMin;
        auto& target = frame.contacts[index];
        target.id = static_cast<std::uint16_t>(sample.id);
        target.x = xSpan > 0
            ? std::clamp(
                  (static_cast<double>(sample.x) - layout.xLogicalMin) /
                      static_cast<double>(xSpan),
                  0.0,
                  1.0)
            : 0.0;
        target.y = ySpan > 0
            ? std::clamp(
                  (static_cast<double>(sample.y) - layout.yLogicalMin) /
                      static_cast<double>(ySpan),
                  0.0,
                  1.0)
            : 0.0;
        target.tip = sample.tip;
        target.confidence = sample.confidence;
    }
    return true;
}

PtpHidDecoderCache::~PtpHidDecoderCache() = default;

void PtpHidDecoderCache::clear() {
    bindings_.clear();
    decoders_.clear();
    paths_.clear();
}

void PtpHidDecoderCache::refresh() {
    clear();

    HDEVINFO devices = SetupDiGetClassDevsW(
        &kHidClassGuid,
        nullptr,
        nullptr,
        DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (devices == INVALID_HANDLE_VALUE) {
        return;
    }

    SP_DEVICE_INTERFACE_DATA interfaceData{};
    interfaceData.cbSize = sizeof(interfaceData);
    for (DWORD index = 0;
         SetupDiEnumDeviceInterfaces(
             devices,
             nullptr,
             &kHidClassGuid,
             index,
             &interfaceData);
         ++index) {
        DWORD required = 0;
        SetupDiGetDeviceInterfaceDetailW(
            devices,
            &interfaceData,
            nullptr,
            0,
            &required,
            nullptr);
        if (required == 0) {
            continue;
        }
        std::vector<BYTE> detailBytes(required);
        auto* detail = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(
            detailBytes.data());
        detail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
        if (!SetupDiGetDeviceInterfaceDetailW(
                devices,
                &interfaceData,
                detail,
                required,
                nullptr,
                nullptr)) {
            continue;
        }

        UniqueHandle device(CreateFileW(
            detail->DevicePath,
            0,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            nullptr,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            nullptr));
        if (device.get() == INVALID_HANDLE_VALUE) {
            continue;
        }
        PHIDP_PREPARSED_DATA preparsed = nullptr;
        if (!HidD_GetPreparsedData(device.get(), &preparsed) || !preparsed) {
            continue;
        }
        HIDP_CAPS capabilities{};
        const auto status = HidP_GetCaps(preparsed, &capabilities);
        HidD_FreePreparsedData(preparsed);
        if (status != HIDP_STATUS_SUCCESS ||
            capabilities.UsagePage != kDigitizerPage ||
            capabilities.Usage != kTouchPadUsage) {
            continue;
        }

        const std::wstring path(detail->DevicePath);
        if (std::find(paths_.begin(), paths_.end(), path) != paths_.end()) {
            continue;
        }
        auto decoder = PrecisionTouchpadDecoder::open(path);
        if (!decoder) {
            continue;
        }
        paths_.push_back(path);
        decoders_.push_back(std::move(decoder));
    }

    SetupDiDestroyDeviceInfoList(devices);
}

PrecisionTouchpadDecoder* PtpHidDecoderCache::decoderFor(HANDLE rawInputDevice) {
    for (const auto& binding : bindings_) {
        if (binding.rawInputDevice == rawInputDevice) {
            return binding.decoder;
        }
    }

    PrecisionTouchpadDecoder* chosen = nullptr;
    const auto rawName = rawInputDeviceName(rawInputDevice);
    if (!rawName.empty()) {
        const auto normalizedRaw = normalizedDeviceName(rawName);
        for (std::size_t index = 0; index < decoders_.size(); ++index) {
            if (normalizedDeviceName(paths_[index]) == normalizedRaw) {
                chosen = decoders_[index].get();
                break;
            }
        }
    }
    if (!chosen && decoders_.size() == 1) {
        chosen = decoders_.front().get();
    }
    bindings_.push_back(HandleBinding{rawInputDevice, chosen});
    return chosen;
}

} // namespace gesture::agent
