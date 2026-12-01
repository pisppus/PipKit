#pragma once

#include "Core/API/Builders/Base.hpp"
#include "Graphics/Utils/Colors.hpp"

#define PIPKIT_DEFAULT_FLUENT_MOVE(Type)     \
    Type(const Type &) = default;            \
    Type &operator=(const Type &) = default; \
    Type(Type &&) = default;                 \
    Type &operator=(Type &&) = default;      \
    [[nodiscard]] Type derive()              \
    {                                        \
        Type copy(*this);                    \
        this->_consumed = true;              \
        return copy;                         \
    }

#include "Builders/BuilderConfig.hpp"
#include "Builders/Primitives.hpp"
#include "Builders/Effects.hpp"
#include "Builders/Widgets.hpp"
#include "Builders/Text.hpp"

#undef PIPKIT_DEFAULT_FLUENT_MOVE
#undef PIPKIT_FLUENT_GUARD
