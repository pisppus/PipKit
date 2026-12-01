#pragma once

#include <PipCore.hpp>

#include "Core/Config/Defaults.hpp"
#include "Core/Config/Version.hpp"
#include "Core/String.hpp"
#include "Core/UiLayout.hpp"
#include "Core/Types.hpp"
#include "Core/GUI.hpp"
#include "Core/API/Builders.hpp"
#include "Core/API/Builders/Factories.hpp"
#include "Core/Internal/ScreenRegistry.hpp"
#include "Core/Debug/Debug.hpp"
#include "Core/Debug/MemoryHooks.hpp"
#include "Graphics/Utils/Colors.hpp"
#include "Graphics/Text/Icons/Metrics.hpp"
#include "Graphics/Text/Icons/AnimMetrics.hpp"
#include "Platform/Platform.hpp"
#include "Systems/Network/Wifi.hpp"
#include "Systems/Update/Ota.hpp"

#define SCREEN(ID, ORDER)                                                                       \
    static constexpr uint8_t ID = (ORDER);                                                      \
    static void __pipkit_screen_##ID(pipkit::GUI &ui);                                          \
    static ::pipkit::detail::ScreenRegistration __pipkit_reg_##ID(__pipkit_screen_##ID, ORDER); \
    static void __pipkit_screen_##ID(pipkit::GUI &ui)
