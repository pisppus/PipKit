#pragma once

#include "Core/Types.hpp"
#include <Network/Ota.hpp>

namespace pipkit
{
    using OtaChannel = pipcore::ota::Channel;
    using OtaCheckMode = pipcore::ota::CheckMode;
    using OtaState = pipcore::ota::State;
    using OtaError = pipcore::ota::Error;
    using OtaManifest = pipcore::ota::Manifest;
    using OtaStatus = pipcore::ota::Status;
    using OtaStatusCallback = pipcore::ota::StatusCallback;

    inline constexpr OtaCheckMode NewerOnly = OtaCheckMode::NewerOnly;
    inline constexpr OtaCheckMode AllowDowngrade = OtaCheckMode::AllowDowngrade;
}

