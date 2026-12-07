// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#pragma once

#include "EnchantTarget.h"

#include <cstdint>
#include <string>
#include <vector>

namespace SoulLedger::Core
{
	// One raw, ungrouped row as read from the inventory by the engine layer.
	struct RawEnchantableItem
	{
		std::uint32_t baseId = 0;
		Category category = Category::Weapons;
		std::string displayName;
		std::uint32_t count = 1;
		std::vector<std::uint64_t> unitIds;
	};

	// Merges rows sharing the same baseId into one EnchantTarget with a
	// summed stackCount. First-seen order is preserved (stable UI ordering,
	// independent of any sort the caller applies later). category/
	// displayName of the resulting EnchantTarget come from the first row
	// seen for that baseId - later rows for the same baseId only contribute
	// their count.
	std::vector<EnchantTarget> GroupByBaseType(const std::vector<RawEnchantableItem>& a_items);
}
