// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
#pragma once

#include "soulledger/core/EnchantSelection.h"
#include "soulledger/engine/BestEnchantmentLog.h"

namespace RE
{
	class EnchantmentItem;
	class TESBoundObject;
	enum class SOUL_LEVEL;
}

namespace SoulLedger::Engine::EnchantValue
{
	bool IsSupportedRuntime();

	// Charge written to the newly enchanted stack. Base-item charge takes
	// precedence at valuation time, independently of the stack's charge.
	std::optional<std::uint16_t> CalculateCharge(RE::TESBoundObject& a_item,
		RE::SOUL_LEVEL a_soul, RE::EnchantmentItem& a_firstEnchantment);

	std::optional<Core::RankedEnchantment> SelectBest(
		RE::TESBoundObject& a_item, RE::SOUL_LEVEL a_soul,
		std::span<const Core::EnchantOption> a_options, std::span<RE::EnchantmentItem* const> a_enchantments,
		std::uint32_t a_cap, const BestEnchantmentLog::Request& a_request, std::uint32_t a_gemId,
		std::int32_t a_baseGold);
}
