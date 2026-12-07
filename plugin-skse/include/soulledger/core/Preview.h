// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#pragma once

#include "AllocationPolicy.h"
#include "EnchantTarget.h"
#include "SoulGem.h"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace SoulLedger::Core
{
	struct PreviewRow
	{
		std::uint32_t targetId = 0;
		std::string displayName;
		SoulSize gemSize = SoulSize::Petty;
		bool gemFromReusable = false;
		std::uint64_t unitId = 0;
		std::uint64_t gemUnitId = 0;
	};

	struct PreviewResult
	{
		// One row per successfully allocated unit, in allocation order
		// (== input order, since AllocateGems processes units 0..N-1 in
		// order). A stack of 8 identical items selected as one EnchantTarget
		// produces up to 8 rows sharing the same targetId/displayName.
		std::vector<PreviewRow> rows;



		std::size_t unallocatedCount = 0;

		// Leftover finite stock per size after this preview's allocation,
		// same shape as AllocationResult::remaining (core/AllocationPolicy.h).
		std::map<SoulSize, std::uint32_t> remaining;
	};

	// a_selected are the EnchantTarget rows the player checked in the panel
	// (Fase 4), in the order they should be queued. a_stock is consumed by
	// value - the caller's original stock is never mutated (same contract as
	// AllocateGems).
	PreviewResult BuildPreview(const std::vector<EnchantTarget>& a_selected,
		std::vector<SoulGemStock> a_stock,
		const AllocationPolicy& a_policy);
}
