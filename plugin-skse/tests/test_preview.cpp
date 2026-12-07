// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#include "TestFramework.h"
#include "soulledger/core/Preview.h"

using namespace SoulLedger::Core;

namespace
{
	std::vector<SoulGemStock> SimpleStock(std::uint32_t petty, std::uint32_t common)
	{
		return {
			{ SoulSize::Petty, petty, false },
			{ SoulSize::Common, common, false },
		};
	}
}

SL_TEST(BuildPreview_SingleStack_ExpandsStackCountIntoOneRowPerUnit)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::SmallestSufficient;

	std::vector<EnchantTarget> selected = {
		{ 100, Category::Weapons, "Orcish Dagger", 3 },
	};

	const PreviewResult result = BuildPreview(selected, SimpleStock(10, 0), policy);

	SL_CHECK_EQ(result.rows.size(), std::size_t{ 3 });
	for (const auto& row : result.rows) {
		SL_CHECK_EQ(row.targetId, std::uint32_t{ 100 });
		SL_CHECK(row.displayName == "Orcish Dagger");
		SL_CHECK(row.gemSize == SoulSize::Petty);
	}
	SL_CHECK_EQ(result.unallocatedCount, std::size_t{ 0 });
	SL_CHECK_EQ(result.remaining.at(SoulSize::Petty), std::uint32_t{ 7 });
}

SL_TEST(BuildPreview_MultipleStacks_PreservesSelectionOrderAcrossTargets)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::SmallestSufficient;

	std::vector<EnchantTarget> selected = {
		{ 1, Category::Weapons, "Iron Sword", 2 },
		{ 2, Category::Weapons, "Steel Mace", 1 },
	};

	// 2 petty (covers the 2 Iron Swords), then Steel Mace falls through to
	// common once petty is exhausted.
	const PreviewResult result = BuildPreview(selected, SimpleStock(2, 5), policy);

	SL_CHECK_EQ(result.rows.size(), std::size_t{ 3 });
	SL_CHECK_EQ(result.rows[0].targetId, std::uint32_t{ 1 });
	SL_CHECK(result.rows[0].gemSize == SoulSize::Petty);
	SL_CHECK_EQ(result.rows[1].targetId, std::uint32_t{ 1 });
	SL_CHECK(result.rows[1].gemSize == SoulSize::Petty);
	SL_CHECK_EQ(result.rows[2].targetId, std::uint32_t{ 2 });
	SL_CHECK(result.rows[2].gemSize == SoulSize::Common);
}

SL_TEST(BuildPreview_Shortage_LeavesLaterUnitsUnallocated)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::SmallestSufficient;

	std::vector<EnchantTarget> selected = {
		{ 1, Category::Weapons, "Orcish Dagger", 8 },
	};



	const PreviewResult result = BuildPreview(selected, SimpleStock(5, 0), policy);

	SL_CHECK_EQ(result.rows.size(), std::size_t{ 5 });
	SL_CHECK_EQ(result.unallocatedCount, std::size_t{ 3 });
}

SL_TEST(BuildPreview_EmptySelection_ProducesEmptyResultWithoutCrashing)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::SmallestSufficient;

	const PreviewResult result = BuildPreview({}, SimpleStock(10, 10), policy);

	SL_CHECK_EQ(result.rows.size(), std::size_t{ 0 });
	SL_CHECK_EQ(result.unallocatedCount, std::size_t{ 0 });
}
