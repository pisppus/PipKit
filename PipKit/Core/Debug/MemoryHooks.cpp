#include "Core/Debug/MemoryHooks.hpp"

namespace pipkit::debug
{
    MemoryEventHandler g_memoryEventHandler = nullptr;

    void setMemoryEventHandler(MemoryEventHandler handler) noexcept
    {
        g_memoryEventHandler = handler;
    }

    MemoryEventHandler memoryEventHandler() noexcept
    {
        return g_memoryEventHandler;
    }
}
