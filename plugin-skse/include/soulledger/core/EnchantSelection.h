// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
#pragma once

#include "soulledger/core/EnchantOption.h"

#include <functional>
#include <optional>
#include <span>

namespace SoulLedger::Core
{
	// Each row contains the enchantments accepted by one item. Preserve the
	// catalog order for display.
	std::vector<EnchantOption> FilterEnchantments(std::span<const EnchantOption> a_options,
		std::span<const std::vector<std::uint32_t>> a_acceptedByItem, bool a_requireAll);

	struct RankedEnchantment
	{
		std::vector<std::uint32_t> ids;
		std::int32_t gold = 0;
	};

	using ScoreEnchantments = std::function<std::optional<std::int32_t>(std::span<const std::size_t>)>;

	// Score ordered selections up to the cap. The callback receives indices
	// into a_options. A missing value means the maximum cannot be established.
	std::optional<RankedEnchantment> RankEnchantments(std::span<const EnchantOption> a_options,
		std::uint32_t a_cap, const ScoreEnchantments& a_score);
}
