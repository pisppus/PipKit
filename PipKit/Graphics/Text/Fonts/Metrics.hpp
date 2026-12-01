#pragma once
#include <cstdint>

namespace pipkit
{
namespace psdf_fonts
{
enum FontId : uint16_t
{
    FontWixMadeForDisplay = 0,
    FontKronaOne = 1
};

inline constexpr uint16_t FontCount = 2;
}
}

namespace pipkit
{
using FontId = ::pipkit::psdf_fonts::FontId;
inline constexpr FontId FontWixMadeForDisplay = ::pipkit::psdf_fonts::FontWixMadeForDisplay;
inline constexpr FontId FontKronaOne = ::pipkit::psdf_fonts::FontKronaOne;
}

inline constexpr pipkit::FontId WixMadeForDisplay = ::pipkit::psdf_fonts::FontWixMadeForDisplay;
inline constexpr pipkit::FontId KronaOne = ::pipkit::psdf_fonts::FontKronaOne;
