#include <cstring>

#include "Core/Config/Select.hpp"
#include "Systems/Network/Wifi.hpp"

namespace pipkit::net
{
        namespace
        {
                inline void configureOnce() noexcept
                {
#if PIPKIT_WIFI
                        static bool configured = false;
                        if (configured)
                                return;
                        pipcore::net::WifiConfig cfg;
                        std::strncpy(cfg.ssid, PIPKIT_WIFI_SSID, sizeof(cfg.ssid) - 1);
                        std::strncpy(cfg.password, PIPKIT_WIFI_PASSWORD, sizeof(cfg.password) - 1);
                        pipcore::net::wifiConfigure(cfg);
                        configured = true;
#endif
                }
        }

        void wifiRequest(bool enabled) noexcept
        {
#if PIPKIT_WIFI
                if (enabled)
                        configureOnce();
                pipcore::net::wifiRequest(enabled);
#else
                (void)enabled;
#endif
        }

        void wifiService() noexcept
        {
#if PIPKIT_WIFI
                configureOnce();
                pipcore::net::wifiService();
#endif
        }

        WifiState wifiState() noexcept
        {
#if PIPKIT_WIFI
                return pipcore::net::wifiState();
#else
                return WifiState::Off;
#endif
        }

        bool wifiConnected() noexcept
        {
#if PIPKIT_WIFI
                return pipcore::net::wifiConnected();
#else
                return false;
#endif
        }

        uint32_t wifiLocalIpV4() noexcept
        {
#if PIPKIT_WIFI
                return pipcore::net::wifiLocalIpV4();
#else
                return 0;
#endif
        }
}
