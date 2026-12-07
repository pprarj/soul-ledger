// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// Preview.cpp
// Soul Ledger - Core layer (pure logic).

#include "soulledger/core/Preview.h"

namespace SoulLedger::Core
{
	PreviewResult BuildPreview(const std::vector<EnchantTarget>& a_selected,
		std::vector<SoulGemStock> a_stock,
		const AllocationPolicy& a_policy)
	{
		struct Unit
		{
			std::uint32_t targetId;
			const std::string* displayName;
			std::uint64_t unitId;
		};

		std::vector<Unit> units;
		for (const auto& target : a_selected) {
			for (std::uint32_t i = 0; i < target.stackCount; ++i) {
				units.push_back({ target.id, &target.displayName,
					i < target.unitIds.size() ? target.unitIds[i] : 0 });
			}
		}

		const AllocationResult allocation = AllocateGems(units.size(), std::move(a_stock), a_policy);

		PreviewResult result;
		result.rows.reserve(allocation.allocated.size());
		for (const auto& gem : allocation.allocated) {
			const Unit& unit = units[gem.itemIndex];
			result.rows.push_back({ unit.targetId, *unit.displayName, gem.size, gem.fromReusable, unit.unitId });
		}
		result.unallocatedCount = allocation.unallocatedCount;
		result.remaining = allocation.remaining;

		return result;
	}
}
