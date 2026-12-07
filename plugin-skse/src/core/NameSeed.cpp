// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
#include "soulledger/core/NameSeed.h"

#include <cmath>

namespace SoulLedger::Core
{
    bool ValidNameText(std::string_view a_text)
    {
        for (std::size_t i = 0; i < a_text.size();) {
            const auto first = static_cast<unsigned char>(a_text[i]);
            if (first == 0) {
                return false;
            }
            if (first < 0x80) {
                ++i;
                continue;
            }
            const std::size_t count = first >= 0xC2 && first <= 0xDF ? 2 :
                first >= 0xE0 && first <= 0xEF ? 3 : first >= 0xF0 && first <= 0xF4 ? 4 : 0;
            if (!count || count > a_text.size() - i) {
                return false;
            }
            for (std::size_t n = 1; n < count; ++n) {
                const auto byte = static_cast<unsigned char>(a_text[i + n]);
                if (byte < 0x80 || byte > 0xBF) {
                    return false;
                }
            }
            const auto next = static_cast<unsigned char>(a_text[i + 1]);
            if ((first == 0xE0 && next < 0xA0) || (first == 0xED && next >= 0xA0) ||
                (first == 0xF0 && next < 0x90) || (first == 0xF4 && next >= 0x90)) {
                return false;
            }
            i += count;
        }
        return true;
    }

    bool ValidOverrideName(std::string_view a_text)
    {
        return a_text.size() <= kMaxCustomNameBytes && ValidNameText(a_text);
    }

    std::optional<NameSeed> ResolveNameSeed(std::string_view a_baseName,
        const std::optional<TextNameData>& a_text)
    {
        NameSeed result{ a_text && !a_text->displayName.empty() ? a_text->displayName : std::string(a_baseName),
            std::string(a_baseName) };
        if (a_text && (a_text->message || a_text->quest)) {
            // Those fields own the name. Do not reinterpret their custom length.
            result.seed.clear();
            result.canOverride = false;
            return result;
        }
        if (!ValidNameText(a_baseName) || (a_text &&
            (!std::isfinite(a_text->temperFactor) || !ValidNameText(a_text->displayName)))) {
            return std::nullopt;
        }
        if (a_text && a_text->ownerInstance == -2) {
            if (a_text->customNameLength > a_text->displayName.size() ||
                a_text->customNameLength > kMaxCustomNameBytes) {
                return std::nullopt;
            }
            result.seed = a_text->displayName.substr(0, a_text->customNameLength);
            if (!ValidNameText(result.seed)) {
                return std::nullopt;
            }
        }
        return result;
    }
}
