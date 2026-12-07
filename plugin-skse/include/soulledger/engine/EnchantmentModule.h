// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#pragma once

#include "soulledger/core/EnchantOption.h"

#include <cstdint>
#include <span>
#include <vector>

namespace RE
{
    class EnchantmentItem;
    class TESForm;
}

namespace SoulLedger::Engine::EnchantmentModule
{


    std::vector<Core::EnchantOption> ListKnownEnchantments(Core::Category a_category);

    bool IsCompatible(const RE::TESForm& a_item, const RE::EnchantmentItem& a_enchantment,
        Core::OptionType a_type);

    std::vector<Core::EnchantOption> ListCompatibleEnchantments(std::span<const Core::EnchantOption> a_options,
        std::span<const std::uint32_t> a_targetIds, bool a_requireAll);



    std::uint32_t MaxEnchantmentsAllowed();
}
