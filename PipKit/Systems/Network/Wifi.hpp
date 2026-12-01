#pragma once

#include <Network/Wifi.hpp>

namespace pipkit::net
{
    using WifiState = pipcore::net::WifiState;

    void wifiRequest(bool enabled) noexcept;
    void wifiService() noexcept;

    [[nodiscard]] WifiState wifiState() noexcept;
    [[nodiscard]] bool wifiConnected() noexcept;
    [[nodiscard]] uint32_t wifiLocalIpV4() noexcept;
}
