#include "Core/String.hpp"

#include <cstdio>
#include <cstdlib>

namespace pipkit
{
    void String::release() noexcept
    {
        if (_heap)
        {
            std::free(_heap);
            _heap = nullptr;
        }
        _cap = 0;
        _len = 0;
        _sso[0] = '\0';
    }

    void String::moveFrom(String &other) noexcept
    {
        _len = other._len;
        if (other._heap)
        {
            _heap = other._heap;
            _cap = other._cap;
            other._heap = nullptr;
            other._cap = 0;
            _sso[0] = '\0';
        }
        else
        {
            _heap = nullptr;
            _cap = 0;
            std::memcpy(_sso, other._sso, other._len + 1);
        }
        other._len = 0;
        other._sso[0] = '\0';
    }

    bool String::reserve(size_t len)
    {
        if (len <= capacity())
            return true;

        size_t cap = capacity() * 2;
        if (cap < len)
            cap = len;
        char *buf = static_cast<char *>(std::malloc(cap + 1));
        if (!buf)
            return false;
        std::memcpy(buf, c_str(), _len + 1);
        if (_heap)
            std::free(_heap);
        _heap = buf;
        _cap = cap;
        return true;
    }

    void String::assign(const char *s, size_t len)
    {
        if (!s)
            len = 0;
        if (len > capacity() && !reserve(len))
        {
            clear();
            return;
        }
        char *dst = data();
        if (len)
            std::memmove(dst, s, len);
        dst[len] = '\0';
        _len = len;
    }

    String &String::append(const char *s, size_t len)
    {
        if (!s || !len)
            return *this;
        const size_t total = _len + len;
        if (total > capacity())
        {
            const char *base = c_str();
            const bool self = (s >= base) && (s < base + _len + 1);
            const size_t off = self ? static_cast<size_t>(s - base) : 0;
            if (!reserve(total))
                return *this;
            if (self)
                s = c_str() + off;
        }
        char *dst = data();
        std::memmove(dst + _len, s, len);
        _len = total;
        dst[_len] = '\0';
        return *this;
    }

    String String::substring(size_t from, size_t to) const
    {
        if (from > to)
        {
            const size_t t = from;
            from = to;
            to = t;
        }
        if (from >= _len)
            return String();
        if (to > _len)
            to = _len;
        return String(c_str() + from, to - from);
    }

    int String::indexOf(char c, size_t from) const noexcept
    {
        if (from >= _len)
            return -1;
        const char *base = c_str();
        const void *hit = std::memchr(base + from, static_cast<unsigned char>(c), _len - from);
        return hit ? static_cast<int>(static_cast<const char *>(hit) - base) : -1;
    }

    int String::indexOf(const char *s, size_t from) const noexcept
    {
        if (!s || from > _len)
            return -1;
        const char *base = c_str();
        const char *hit = std::strstr(base + from, s);
        return hit ? static_cast<int>(hit - base) : -1;
    }

    int String::lastIndexOf(char c) const noexcept
    {
        const char *base = c_str();
        for (size_t i = _len; i > 0; --i)
        {
            if (base[i - 1] == c)
                return static_cast<int>(i - 1);
        }
        return -1;
    }

    bool String::startsWith(const char *s) const noexcept
    {
        if (!s)
            return false;
        const size_t n = std::strlen(s);
        return n <= _len && std::memcmp(c_str(), s, n) == 0;
    }

    bool String::endsWith(const char *s) const noexcept
    {
        if (!s)
            return false;
        const size_t n = std::strlen(s);
        return n <= _len && std::memcmp(c_str() + (_len - n), s, n) == 0;
    }

    void String::trim() noexcept
    {
        char *p = data();
        size_t begin = 0;
        size_t end = _len;
        while (begin < end && (p[begin] == ' ' || (p[begin] >= '\t' && p[begin] <= '\r')))
            ++begin;
        while (end > begin && (p[end - 1] == ' ' || (p[end - 1] >= '\t' && p[end - 1] <= '\r')))
            --end;
        _len = end - begin;
        if (begin)
            std::memmove(p, p + begin, _len);
        p[_len] = '\0';
    }

    long String::toInt() const noexcept { return std::strtol(c_str(), nullptr, 10); }

    float String::toFloat() const noexcept { return std::strtof(c_str(), nullptr); }

    void String::appendUnsigned(unsigned long long v, uint8_t base)
    {
        if (base < 2 || base > 16)
            base = 10;
        char buf[66];
        size_t n = 0;
        do
        {
            const unsigned d = static_cast<unsigned>(v % base);
            buf[n++] = static_cast<char>(d < 10 ? ('0' + d) : ('A' + d - 10));
            v /= base;
        } while (v);
        char out[66];
        for (size_t i = 0; i < n; ++i)
            out[i] = buf[n - 1 - i];
        append(out, n);
    }

    void String::appendSigned(long long v, uint8_t base)
    {
        if (v < 0 && base == DEC)
        {
            append("-", 1);
            appendUnsigned(static_cast<unsigned long long>(-(v + 1)) + 1ull, base);
            return;
        }
        appendUnsigned(static_cast<unsigned long long>(v), base);
    }

    void String::appendFloat(double v, uint8_t decimals)
    {
        if (decimals > 9)
            decimals = 9;
        char buf[48];
        const int n = std::snprintf(buf, sizeof(buf), "%.*f", static_cast<int>(decimals), v);
        if (n > 0)
            append(buf, static_cast<size_t>(n) < sizeof(buf) ? static_cast<size_t>(n) : sizeof(buf) - 1);
    }
}
