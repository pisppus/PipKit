#pragma once

#include <cstddef>
#include <cstdint>

namespace pipkit
{
    [[nodiscard]] uint32_t uptimeMs() noexcept;
    [[nodiscard]] uint64_t uptimeUs() noexcept;
}

namespace pipkit::platform
{
    [[nodiscard]] size_t serialWritable() noexcept;
    size_t serialWrite(const void *data, size_t len) noexcept;
    void serialSetExclusive(bool exclusive) noexcept;
    [[nodiscard]] bool serialExclusive() noexcept;

    bool backlightConfigure(uint8_t pin, uint8_t channel, uint32_t freqHz, uint8_t resolutionBits,
                            bool activeLow = false) noexcept;
    void backlightSetPercent(uint8_t percent) noexcept;

    [[nodiscard]] uint8_t loadMaxBrightness() noexcept;
    void storeMaxBrightness(uint8_t percent) noexcept;
}
