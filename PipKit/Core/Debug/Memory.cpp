#include "Core/Config/Select.hpp"

extern "C" void pipkit_memory_hooks_link() {}

#if PIPKIT_DEBUG_METRICS

#include "Core/Debug/MemoryHooks.hpp"

#include <cstddef>
#include <cstdlib>
#include <new>

namespace
{
    [[nodiscard]] void *debugMalloc(size_t bytes, const char *tag)
    {
        void *ptr = std::malloc(bytes);
        pipkit::debug::memoryEvent(ptr ? pipkit::debug::MemoryEvent::Alloc : pipkit::debug::MemoryEvent::AllocFail,
                                    tag, ptr, nullptr, bytes, 0);
        if (!ptr)
        {
#if defined(__cpp_exceptions)
            throw std::bad_alloc();
#else
            std::abort();
#endif
        }
        return ptr;
    }

    void debugFree(void *ptr, const char *tag) noexcept
    {
        if (!ptr)
            return;
        pipkit::debug::memoryEvent(pipkit::debug::MemoryEvent::Free, tag, ptr, nullptr, 0, 0);
        std::free(ptr);
    }
}

void *operator new(size_t bytes)
{
    return debugMalloc(bytes, "global.new");
}

void *operator new[](size_t bytes)
{
    return debugMalloc(bytes, "global.new[]");
}

void *operator new(size_t bytes, const std::nothrow_t &) noexcept
{
    void *ptr = std::malloc(bytes);
    pipkit::debug::memoryEvent(ptr ? pipkit::debug::MemoryEvent::Alloc : pipkit::debug::MemoryEvent::AllocFail,
                                "global.new.nothrow", ptr, nullptr, bytes, 0);
    return ptr;
}

void *operator new[](size_t bytes, const std::nothrow_t &) noexcept
{
    void *ptr = std::malloc(bytes);
    pipkit::debug::memoryEvent(ptr ? pipkit::debug::MemoryEvent::Alloc : pipkit::debug::MemoryEvent::AllocFail,
                                "global.new[].nothrow", ptr, nullptr, bytes, 0);
    return ptr;
}

void operator delete(void *ptr) noexcept
{
    debugFree(ptr, "global.delete");
}

void operator delete[](void *ptr) noexcept
{
    debugFree(ptr, "global.delete[]");
}

void operator delete(void *ptr, size_t) noexcept
{
    debugFree(ptr, "global.delete.sized");
}

void operator delete[](void *ptr, size_t) noexcept
{
    debugFree(ptr, "global.delete[].sized");
}

void operator delete(void *ptr, const std::nothrow_t &) noexcept
{
    debugFree(ptr, "global.delete.nothrow");
}

void operator delete[](void *ptr, const std::nothrow_t &) noexcept
{
    debugFree(ptr, "global.delete[].nothrow");
}

#endif
