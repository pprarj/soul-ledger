// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
#pragma once

#include "soulledger/core/NameSeed.h"

#include <format>

namespace SoulLedger::Engine::NameLog
{
    inline std::string Quote(std::string_view a_text)
    {
        std::string out = "\"";
        const bool valid = Core::ValidNameText(a_text);
        constexpr char hex[] = "0123456789abcdef";
        for (const unsigned char byte : a_text) {
            if (byte == '"' || byte == '\\') {
                out += '\\';
                out += static_cast<char>(byte);
            } else if (byte < 0x20 || (!valid && byte >= 0x80)) {
                // Byte escapes keep malformed input diagnostic and one line.
                out += "\\u00";
                out += hex[byte >> 4];
                out += hex[byte & 0xF];
            } else {
                out += static_cast<char>(byte);
            }
        }
        return out + '"';
    }

    inline std::string Metadata(std::string_view a_baseName, const std::optional<Core::TextNameData>& a_text)
    {
        return std::format("base_name={} text_present={} ownerInstance={} customNameLength={} temperFactor={} displayName={} message={} quest={}",
            Quote(a_baseName), a_text.has_value(),
            a_text ? std::to_string(a_text->ownerInstance) : "null",
            a_text ? std::to_string(a_text->customNameLength) : "null",
            a_text ? std::format("{}", a_text->temperFactor) : "null",
            a_text ? Quote(a_text->displayName) : "null",
            a_text ? std::string(a_text->message ? "true" : "false") : "null",
            a_text ? std::string(a_text->quest ? "true" : "false") : "null");
    }

    inline std::string Input(std::uint64_t a_unit, std::uint64_t a_gem, float a_health,
        std::string_view a_label, std::string_view a_seed, bool a_canOverride,
        std::string_view a_template, std::string_view a_render,
        std::string_view a_baseName, const std::optional<Core::TextNameData>& a_text)
    {
        return std::format("EnchantExecutor: event=name_input unit={} gem_unit={} health={} label={} seed={} template={} rendered={} can_override={} {}",
            a_unit, a_gem, a_health, Quote(a_label), Quote(a_seed), Quote(a_template), Quote(a_render),
            a_canOverride, Metadata(a_baseName, a_text));
    }
}
