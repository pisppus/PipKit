#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace pipkit
{
    inline constexpr uint8_t DEC = 10;
    inline constexpr uint8_t HEX = 16;
    inline constexpr uint8_t OCT = 8;
    inline constexpr uint8_t BIN = 2;

    class String
    {
    public:
        static constexpr size_t kInlineCap = 24;

        String() noexcept { _sso[0] = '\0'; }
        String(const char *s) { assign(s, s ? std::strlen(s) : 0); }
        String(const char *s, size_t len) { assign(s, s ? len : 0); }
        String(const String &other) { assign(other.c_str(), other._len); }
        String(String &&other) noexcept { moveFrom(other); }
        explicit String(char c)
        {
            const char buf[2] = {c, '\0'};
            assign(buf, 1);
        }

        template <typename T, typename std::enable_if<std::is_integral<T>::value && !std::is_same<T, char>::value && !std::is_same<T, bool>::value, int>::type = 0>
        explicit String(T value, uint8_t base = DEC)
        {
            _sso[0] = '\0';
            if constexpr (std::is_signed<T>::value)
                appendSigned(static_cast<long long>(value), base);
            else
                appendUnsigned(static_cast<unsigned long long>(value), base);
        }

        explicit String(float value, uint8_t decimals = 2) { _sso[0] = '\0'; appendFloat(value, decimals); }
        explicit String(double value, uint8_t decimals = 2) { _sso[0] = '\0'; appendFloat(value, decimals); }

        ~String() { release(); }

        String &operator=(const String &other)
        {
            if (this != &other)
                assign(other.c_str(), other._len);
            return *this;
        }

        String &operator=(String &&other) noexcept
        {
            if (this != &other)
            {
                release();
                moveFrom(other);
            }
            return *this;
        }

        String &operator=(const char *s)
        {
            assign(s, s ? std::strlen(s) : 0);
            return *this;
        }

        [[nodiscard]] const char *c_str() const noexcept { return _heap ? _heap : _sso; }
        [[nodiscard]] size_t length() const noexcept { return _len; }
        [[nodiscard]] bool isEmpty() const noexcept { return _len == 0; }
        [[nodiscard]] size_t capacity() const noexcept { return _heap ? _cap : kInlineCap - 1; }

        bool reserve(size_t len);

        [[nodiscard]] char operator[](size_t i) const noexcept { return i < _len ? c_str()[i] : '\0'; }
        [[nodiscard]] char charAt(size_t i) const noexcept { return (*this)[i]; }
        void setCharAt(size_t i, char c) noexcept
        {
            if (i < _len)
                data()[i] = c;
        }

        [[nodiscard]] String substring(size_t from) const { return substring(from, _len); }
        [[nodiscard]] String substring(size_t from, size_t to) const;

        [[nodiscard]] int indexOf(char c, size_t from = 0) const noexcept;
        [[nodiscard]] int indexOf(const char *s, size_t from = 0) const noexcept;
        [[nodiscard]] int indexOf(const String &s, size_t from = 0) const noexcept { return indexOf(s.c_str(), from); }
        [[nodiscard]] int lastIndexOf(char c) const noexcept;

        [[nodiscard]] bool startsWith(const char *s) const noexcept;
        [[nodiscard]] bool endsWith(const char *s) const noexcept;
        [[nodiscard]] bool equals(const char *s) const noexcept { return std::strcmp(c_str(), s ? s : "") == 0; }

        void trim() noexcept;
        void clear() noexcept
        {
            _len = 0;
            data()[0] = '\0';
        }
        [[nodiscard]] long toInt() const noexcept;
        [[nodiscard]] float toFloat() const noexcept;

        String &append(const char *s, size_t len);
        String &operator+=(const String &s) { return append(s.c_str(), s._len); }
        String &operator+=(const char *s) { return append(s, s ? std::strlen(s) : 0); }
        String &operator+=(char c) { return append(&c, 1); }
        template <typename T, typename std::enable_if<std::is_integral<T>::value && !std::is_same<T, char>::value && !std::is_same<T, bool>::value, int>::type = 0>
        String &operator+=(T value)
        {
            if constexpr (std::is_signed<T>::value)
                appendSigned(static_cast<long long>(value), DEC);
            else
                appendUnsigned(static_cast<unsigned long long>(value), DEC);
            return *this;
        }
        String &operator+=(float value) { appendFloat(value, 2); return *this; }
        String &operator+=(double value) { appendFloat(value, 2); return *this; }

        template <typename T>
        String &concat(const T &v) { return *this += v; }

        [[nodiscard]] bool operator==(const String &o) const noexcept
        {
            return _len == o._len && std::memcmp(c_str(), o.c_str(), _len) == 0;
        }
        [[nodiscard]] bool operator!=(const String &o) const noexcept { return !(*this == o); }
        [[nodiscard]] bool operator==(const char *s) const noexcept { return equals(s); }
        [[nodiscard]] bool operator!=(const char *s) const noexcept { return !equals(s); }
        [[nodiscard]] bool operator<(const String &o) const noexcept { return std::strcmp(c_str(), o.c_str()) < 0; }

    private:
        [[nodiscard]] char *data() noexcept { return _heap ? _heap : _sso; }
        void assign(const char *s, size_t len);
        void release() noexcept;
        void moveFrom(String &other) noexcept;
        void appendUnsigned(unsigned long long v, uint8_t base);
        void appendSigned(long long v, uint8_t base);
        void appendFloat(double v, uint8_t decimals);

        char *_heap = nullptr;
        size_t _len = 0;
        size_t _cap = 0;
        char _sso[kInlineCap];
    };

    [[nodiscard]] inline String operator+(const String &a, const String &b)
    {
        String r;
        r.reserve(a.length() + b.length());
        r += a;
        r += b;
        return r;
    }
    [[nodiscard]] inline String operator+(String &&a, const String &b)
    {
        a += b;
        return static_cast<String &&>(a);
    }
    [[nodiscard]] inline String operator+(const String &a, const char *b)
    {
        String r(a);
        r += b;
        return r;
    }
    [[nodiscard]] inline String operator+(String &&a, const char *b)
    {
        a += b;
        return static_cast<String &&>(a);
    }
    [[nodiscard]] inline String operator+(const char *a, const String &b)
    {
        String r(a);
        r += b;
        return r;
    }
    [[nodiscard]] inline String operator+(const String &a, char b)
    {
        String r(a);
        r += b;
        return r;
    }
    [[nodiscard]] inline String operator+(String &&a, char b)
    {
        a += b;
        return static_cast<String &&>(a);
    }
    template <typename T, typename std::enable_if<std::is_arithmetic<T>::value && !std::is_same<T, char>::value && !std::is_same<T, bool>::value, int>::type = 0>
    [[nodiscard]] inline String operator+(const String &a, T b)
    {
        String r(a);
        r += b;
        return r;
    }
    template <typename T, typename std::enable_if<std::is_arithmetic<T>::value && !std::is_same<T, char>::value && !std::is_same<T, bool>::value, int>::type = 0>
    [[nodiscard]] inline String operator+(String &&a, T b)
    {
        a += b;
        return static_cast<String &&>(a);
    }
    [[nodiscard]] inline bool operator==(const char *a, const String &b) noexcept { return b == a; }
    [[nodiscard]] inline bool operator!=(const char *a, const String &b) noexcept { return b != a; }
}
