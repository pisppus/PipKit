#pragma once

#include "Core/Types.hpp"

namespace pipkit
{
    namespace detail
    {
        struct ScreenRegistration
        {
            ScreenCallback callback;
            uint8_t order;
            ScreenRegistration *next;

            [[nodiscard]] static ScreenRegistration *&head() noexcept
            {
                static ScreenRegistration *listHead = nullptr;
                return listHead;
            }

            ScreenRegistration(ScreenCallback cb, uint8_t screenOrder) noexcept
                : callback(cb), order(screenOrder), next(head())
            {
                head() = this;
            }
        };
    }
}
