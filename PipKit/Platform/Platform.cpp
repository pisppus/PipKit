#include "Platform/Platform.hpp"

#include <PipCore.hpp>

#if PIPCORE_TARGET_ESP32

#include <esp_timer.h>
#include <driver/ledc.h>
#include <sdkconfig.h>

#if defined(CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG)
#include <driver/usb_serial_jtag.h>
#include <driver/usb_serial_jtag_vfs.h>
#define PIPKIT_SERIAL_USJ 1
#else
#include <driver/uart.h>
#include <driver/uart_vfs.h>
#define PIPKIT_SERIAL_USJ 0
#endif

namespace pipkit
{
    uint32_t uptimeMs() noexcept { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }

    uint64_t uptimeUs() noexcept { return static_cast<uint64_t>(esp_timer_get_time()); }
}

namespace pipkit::platform
{
    namespace
    {
        constexpr size_t kSerialTxBuffer = 16 * 1024;

        bool g_serialReady = false;
        bool g_serialExclusive = false;
        bool g_serialFailed = false;

#if !PIPKIT_SERIAL_USJ
#if defined(CONFIG_ESP_CONSOLE_UART_NUM)
        constexpr uart_port_t kUart = static_cast<uart_port_t>(CONFIG_ESP_CONSOLE_UART_NUM);
#else
        constexpr uart_port_t kUart = UART_NUM_0;
#endif
#endif

        bool ensureSerial() noexcept
        {
            if (g_serialReady)
                return true;
            if (g_serialFailed)
                return false;
#if PIPKIT_SERIAL_USJ
            if (!usb_serial_jtag_is_driver_installed())
            {
                usb_serial_jtag_driver_config_t cfg = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
                cfg.tx_buffer_size = kSerialTxBuffer;
                if (usb_serial_jtag_driver_install(&cfg) != ESP_OK)
                {
                    g_serialFailed = true;
                    return false;
                }
            }
            usb_serial_jtag_vfs_use_driver();
#else
            if (!uart_is_driver_installed(kUart))
            {
                if (uart_driver_install(kUart, 256, kSerialTxBuffer, 0, nullptr, 0) != ESP_OK)
                {
                    g_serialFailed = true;
                    return false;
                }
            }
            uart_vfs_dev_use_driver(kUart);
#endif
            g_serialReady = true;
            return true;
        }

        struct BacklightState
        {
            bool configured = false;
            bool activeLow = false;
            uint8_t bits = 12;
            ledc_channel_t channel = LEDC_CHANNEL_0;
        } g_backlight;

        constexpr const char *kMaxBrightnessKey = "gui.blmax";
    }

    size_t serialWritable() noexcept
    {
        if (!ensureSerial())
            return 0;
#if PIPKIT_SERIAL_USJ
        return kSerialTxBuffer;
#else
        size_t free = 0;
        if (uart_get_tx_buffer_free_size(kUart, &free) != ESP_OK)
            return 0;
        return free;
#endif
    }

    size_t serialWrite(const void *data, size_t len) noexcept
    {
        if (!data || !len || !ensureSerial())
            return 0;
#if PIPKIT_SERIAL_USJ
        const int n = usb_serial_jtag_write_bytes(data, len, 0);
        return n > 0 ? static_cast<size_t>(n) : 0;
#else
        size_t free = 0;
        if (uart_get_tx_buffer_free_size(kUart, &free) != ESP_OK || free == 0)
            return 0;
        if (len > free)
            len = free;
        const int n = uart_write_bytes(kUart, data, len);
        return n > 0 ? static_cast<size_t>(n) : 0;
#endif
    }

    void serialSetExclusive(bool exclusive) noexcept { g_serialExclusive = exclusive; }

    bool serialExclusive() noexcept { return g_serialExclusive; }

    bool backlightConfigure(uint8_t pin, uint8_t channel, uint32_t freqHz, uint8_t resolutionBits, bool activeLow) noexcept
    {
        const uint8_t bits = (resolutionBits >= 1 && resolutionBits <= 14) ? resolutionBits : 12;
        if (channel >= LEDC_CHANNEL_MAX)
            channel = 0;

        ledc_timer_config_t timer = {};
        timer.speed_mode = LEDC_LOW_SPEED_MODE;
        timer.duty_resolution = static_cast<ledc_timer_bit_t>(bits);
        timer.timer_num = LEDC_TIMER_3;
        timer.freq_hz = freqHz ? freqHz : 5000;
        timer.clk_cfg = LEDC_AUTO_CLK;
        if (ledc_timer_config(&timer) != ESP_OK)
            return false;

        ledc_channel_config_t ch = {};
        ch.gpio_num = pin;
        ch.speed_mode = LEDC_LOW_SPEED_MODE;
        ch.channel = static_cast<ledc_channel_t>(channel);
        ch.timer_sel = LEDC_TIMER_3;
        ch.duty = activeLow ? ((1u << bits) - 1u) : 0;
        ch.hpoint = 0;
        if (ledc_channel_config(&ch) != ESP_OK)
            return false;

        g_backlight.configured = true;
        g_backlight.activeLow = activeLow;
        g_backlight.bits = bits;
        g_backlight.channel = static_cast<ledc_channel_t>(channel);
        return true;
    }

    void backlightSetPercent(uint8_t percent) noexcept
    {
        if (!g_backlight.configured)
            return;
        if (percent > 100)
            percent = 100;
        const uint32_t dutyMax = (1u << g_backlight.bits) - 1u;
        const uint32_t duty = (dutyMax * percent + 50u) / 100u;
        ledc_set_duty(LEDC_LOW_SPEED_MODE, g_backlight.channel, g_backlight.activeLow ? (dutyMax - duty) : duty);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, g_backlight.channel);
    }

    uint8_t loadMaxBrightness() noexcept
    {
#if PIPCORE_ENABLE_PREFS
        uint8_t v = 100;
        if (pipcore::prefs::getU8(kMaxBrightnessKey, v) && v >= 1 && v <= 100)
            return v;
#endif
        return 100;
    }

    void storeMaxBrightness(uint8_t percent) noexcept
    {
#if PIPCORE_ENABLE_PREFS
        uint8_t cur = 0;
        if (pipcore::prefs::getU8(kMaxBrightnessKey, cur) && cur == percent)
            return;
        (void)pipcore::prefs::setU8(kMaxBrightnessKey, percent);
#else
        (void)percent;
#endif
    }
}

#else

namespace pipkit
{
    uint32_t uptimeMs() noexcept
    {
        pipcore::Platform *plat = pipcore::GetPlatform();
        return plat ? plat->nowMs() : 0;
    }

    uint64_t uptimeUs() noexcept
    {
        pipcore::Platform *plat = pipcore::GetPlatform();
        return plat ? plat->nowUs() : 0;
    }
}

namespace pipkit::platform
{
    namespace
    {
        bool g_serialExclusive = false;
        uint8_t g_maxBrightness = 100;
    }

    size_t serialWritable() noexcept { return 0; }

    size_t serialWrite(const void *, size_t) noexcept { return 0; }

    void serialSetExclusive(bool exclusive) noexcept { g_serialExclusive = exclusive; }

    bool serialExclusive() noexcept { return g_serialExclusive; }

    bool backlightConfigure(uint8_t, uint8_t, uint32_t, uint8_t, bool) noexcept { return true; }

    void backlightSetPercent(uint8_t) noexcept {}

    uint8_t loadMaxBrightness() noexcept
    {
#if PIPCORE_ENABLE_PREFS
        uint8_t v = 100;
        if (pipcore::prefs::getU8("gui.blmax", v) && v >= 1 && v <= 100)
            return v;
#endif
        return g_maxBrightness;
    }

    void storeMaxBrightness(uint8_t percent) noexcept
    {
        g_maxBrightness = percent;
#if PIPCORE_ENABLE_PREFS
        (void)pipcore::prefs::setU8("gui.blmax", percent);
#endif
    }
}

#endif
