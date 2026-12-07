// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#pragma once

#include "SoulGem.h"

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace SoulLedger::Core
{
	enum class AllocationPolicyKind : std::uint8_t
	{
		SmallestSufficient = 0,
		LargestFirst = 1,
		ExactSize = 2,
		Custom = 3,
	};

	std::optional<AllocationPolicyKind> ParseAllocationPolicyKind(const std::string& a_text);
	const char* ToString(AllocationPolicyKind a_kind);

	struct AllocationPolicy
	{
		AllocationPolicyKind kind = AllocationPolicyKind::SmallestSufficient;



		std::vector<SoulSize> excludedSizes;



		bool reserveReusable = true;

		// Used only when kind == ExactSize.
		SoulSize exactSize = SoulSize::Common;

		// Used only when kind == Custom: preference order, highest priority
		// first. Sizes not listed are never used.
		std::vector<SoulSize> customOrder;
	};

	struct GemAllocation
	{
		// Index into the caller's item list (0-based, input order).
		std::size_t itemIndex = 0;
		SoulSize size = SoulSize::Petty;
		bool fromReusable = false;
	};

	struct AllocationResult
	{
		// One entry per successfully allocated item, in item index order.
		std::vector<GemAllocation> allocated;



		std::size_t unallocatedCount = 0;

		// Leftover finite (non-reusable) stock per size after allocation,
		// for the preview summary line ("18 itens, 18 gems, 4 petty
		// sobrando"). Reusable gems never appear here - they do not deplete.
		std::map<SoulSize, std::uint32_t> remaining;
	};

	// Allocates one gem per item, itemCount items, in order 0..itemCount-1.
	// stock is consumed (copied by value - the caller's original stock is
	// never mutated).
	AllocationResult AllocateGems(std::size_t a_itemCount,
		std::vector<SoulGemStock> a_stock,
		const AllocationPolicy& a_policy);
}
