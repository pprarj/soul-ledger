// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace SoulLedger::Core
{
    struct TextNameData
    {
        std::string displayName;
        std::int32_t ownerInstance = -1;
        std::uint16_t customNameLength = 0;
        float temperFactor = 1.0f;
        bool message = false;
        bool quest = false;
        bool operator==(const TextNameData&) const = default;
    };

    struct NameSeed
    {
        std::string label;
        std::string seed;
        bool canOverride = true;
        bool operator==(const NameSeed&) const = default;
    };

    // Native 1.7.104 cache-prefix restoration caps the copy at 0x103 bytes.
    // Refuse longer custom prefixes instead of letting a later read truncate.
    inline constexpr std::size_t kMaxCustomNameBytes = 0x103;
    bool ValidNameText(std::string_view a_text);
    bool ValidOverrideName(std::string_view a_text);
    std::optional<NameSeed> ResolveNameSeed(std::string_view a_baseName,
        const std::optional<TextNameData>& a_text);
}
