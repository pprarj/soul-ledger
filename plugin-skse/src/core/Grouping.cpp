// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// Grouping.cpp
// Soul Ledger - Core layer (pure logic).

#include "soulledger/core/Grouping.h"

#include <unordered_map>

namespace SoulLedger::Core
{
	std::vector<EnchantTarget> GroupByBaseType(const std::vector<RawEnchantableItem>& a_items)
	{
		std::vector<EnchantTarget> result;
		std::unordered_map<std::uint32_t, std::size_t> indexByBaseId;
		indexByBaseId.reserve(a_items.size());

		for (const auto& item : a_items) {
			const auto it = indexByBaseId.find(item.baseId);
			if (it == indexByBaseId.end()) {
				EnchantTarget target;
				target.id = item.baseId;
				target.category = item.category;
				target.displayName = item.displayName;
				target.stackCount = item.count;
				target.unitIds = item.unitIds;

				indexByBaseId.emplace(item.baseId, result.size());
				result.push_back(std::move(target));
			} else {
				result[it->second].stackCount += item.count;
				auto& ids = result[it->second].unitIds;
				ids.insert(ids.end(), item.unitIds.begin(), item.unitIds.end());
			}
		}

		return result;
	}
}
