// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#include "TestFramework.h"
#include "soulledger/core/AllocationPolicy.h"

using namespace SoulLedger::Core;

namespace
{
	std::vector<SoulGemStock> SimpleStock(std::uint32_t petty, std::uint32_t lesser,
		std::uint32_t common, std::uint32_t greater, std::uint32_t grand)
	{
		return {
			{ SoulSize::Petty, petty, false },
			{ SoulSize::Lesser, lesser, false },
			{ SoulSize::Common, common, false },
			{ SoulSize::Greater, greater, false },
			{ SoulSize::Grand, grand, false },
		};
	}
}

// --- SmallestSufficient basics ---------------------------------------------

SL_TEST(SmallestSufficient_UsesSmallestSizeFirst)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::SmallestSufficient;

	const AllocationResult result = AllocateGems(3, SimpleStock(2, 0, 5, 0, 0), policy);

	SL_CHECK_EQ(result.allocated.size(), std::size_t{ 3 });
	SL_CHECK(result.allocated[0].size == SoulSize::Petty);
	SL_CHECK(result.allocated[1].size == SoulSize::Petty);
	SL_CHECK(result.allocated[2].size == SoulSize::Common);  // petty ran out after 2
	SL_CHECK_EQ(result.unallocatedCount, std::size_t{ 0 });
}

SL_TEST(LargestFirst_UsesLargestSizeFirst)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::LargestFirst;

	const AllocationResult result = AllocateGems(2, SimpleStock(5, 0, 0, 0, 1), policy);

	SL_CHECK_EQ(result.allocated.size(), std::size_t{ 2 });
	SL_CHECK(result.allocated[0].size == SoulSize::Grand);
	SL_CHECK(result.allocated[1].size == SoulSize::Petty);  // grand ran out after 1
}

SL_TEST(ExactSize_OnlyUsesTheChosenSize)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::ExactSize;
	policy.exactSize = SoulSize::Common;

	const AllocationResult result = AllocateGems(2, SimpleStock(10, 10, 1, 10, 10), policy);

	SL_CHECK_EQ(result.allocated.size(), std::size_t{ 1 });
	SL_CHECK(result.allocated[0].size == SoulSize::Common);
	SL_CHECK_EQ(result.unallocatedCount, std::size_t{ 1 });  // common ran out, no fallback
}

SL_TEST(Custom_FollowsPreferenceOrderAndIgnoresSizesNotListedEvenIfInStock)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::Custom;
	policy.customOrder = { SoulSize::Greater, SoulSize::Petty };

	// Lesser/Common have plenty of stock but are not in customOrder, so they
	// must never be used - once Greater (1) and Petty (0) are both
	// exhausted/absent, remaining items stay unallocated instead of
	// silently falling back to an unlisted size.
	const AllocationResult result = AllocateGems(3, SimpleStock(0, 10, 10, 1, 0), policy);

	SL_CHECK_EQ(result.allocated.size(), std::size_t{ 1 });
	SL_CHECK(result.allocated[0].size == SoulSize::Greater);
	SL_CHECK_EQ(result.unallocatedCount, std::size_t{ 2 });
}

// --- Sobra de gems (surplus) -----------------------------------------------

SL_TEST(Surplus_ReportsLeftoverStock)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::SmallestSufficient;

	const AllocationResult result = AllocateGems(3, SimpleStock(10, 0, 0, 0, 0), policy);

	SL_CHECK_EQ(result.allocated.size(), std::size_t{ 3 });
	SL_CHECK_EQ(result.unallocatedCount, std::size_t{ 0 });
	SL_CHECK_EQ(result.remaining.at(SoulSize::Petty), std::uint32_t{ 7 });
}

// --- Falta de gems (shortage) -----------------------------------------------

SL_TEST(Shortage_LeavesItemsUnallocatedInsteadOfFailingSilently)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::SmallestSufficient;

	const AllocationResult result = AllocateGems(5, SimpleStock(2, 0, 0, 0, 0), policy);

	SL_CHECK_EQ(result.allocated.size(), std::size_t{ 2 });
	SL_CHECK_EQ(result.unallocatedCount, std::size_t{ 3 });
	SL_CHECK(result.remaining.find(SoulSize::Petty) == result.remaining.end());
}

// --- Gems reutilizaveis (Azura's Star / Black Star) -------------------------

SL_TEST(ReusableGem_ReservedByDefault_NotAvailable)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::SmallestSufficient;
	policy.reserveReusable = true;

	std::vector<SoulGemStock> stock = { { SoulSize::Grand, 1, true } };  // Azura's Star, no regular stock

	const AllocationResult result = AllocateGems(1, stock, policy);

	SL_CHECK_EQ(result.allocated.size(), std::size_t{ 0 });
	SL_CHECK_EQ(result.unallocatedCount, std::size_t{ 1 });
}

SL_TEST(ReusableGem_WhenAllowed_NeverDepletes)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::SmallestSufficient;
	policy.reserveReusable = false;

	std::vector<SoulGemStock> stock = { { SoulSize::Grand, 1, true } };



	const AllocationResult result = AllocateGems(20, stock, policy);

	SL_CHECK_EQ(result.allocated.size(), std::size_t{ 20 });
	SL_CHECK_EQ(result.unallocatedCount, std::size_t{ 0 });
	for (const auto& allocation : result.allocated) {
		SL_CHECK(allocation.fromReusable == true);
	}
}

SL_TEST(ReusableGem_PrefersFiniteStockBeforeReusable)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::SmallestSufficient;
	policy.reserveReusable = false;

	std::vector<SoulGemStock> stock = {
		{ SoulSize::Grand, 2, false },
		{ SoulSize::Grand, 1, true },
	};

	const AllocationResult result = AllocateGems(3, stock, policy);

	SL_CHECK_EQ(result.allocated.size(), std::size_t{ 3 });
	SL_CHECK(result.allocated[0].fromReusable == false);
	SL_CHECK(result.allocated[1].fromReusable == false);
	SL_CHECK(result.allocated[2].fromReusable == true);  // finite stock exhausted after 2
}

// --- Exclusoes ---------------------------------------------------------------

SL_TEST(ExcludedSize_NeverUsedEvenIfInStock)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::SmallestSufficient;
	policy.excludedSizes = { SoulSize::Petty };

	const AllocationResult result = AllocateGems(2, SimpleStock(10, 10, 0, 0, 0), policy);

	SL_CHECK_EQ(result.allocated.size(), std::size_t{ 2 });
	SL_CHECK(result.allocated[0].size == SoulSize::Lesser);
	SL_CHECK(result.allocated[1].size == SoulSize::Lesser);
}




SL_TEST(BlackSoulGem_Excluded_NeverUsedEvenAsLargestOrdinalWithStock)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::LargestFirst;
	policy.excludedSizes = { SoulSize::BlackSoulGem };

	std::vector<SoulGemStock> stock = {
		{ SoulSize::Grand, 2, false },
		{ SoulSize::BlackSoulGem, 5, false },
	};

	const AllocationResult result = AllocateGems(2, stock, policy);

	SL_CHECK_EQ(result.allocated.size(), std::size_t{ 2 });
	for (const auto& allocation : result.allocated) {
		SL_CHECK(allocation.size == SoulSize::Grand);
	}
}

SL_TEST(BlackSoulGem_WhenAllowed_IsIndependentBucketFromGrand)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::SmallestSufficient;

	std::vector<SoulGemStock> stock = {
		{ SoulSize::Grand, 1, false },
		{ SoulSize::BlackSoulGem, 1, false },
	};

	const AllocationResult result = AllocateGems(2, stock, policy);

	SL_CHECK_EQ(result.allocated.size(), std::size_t{ 2 });
	SL_CHECK(result.allocated[0].size == SoulSize::Grand);
	SL_CHECK(result.allocated[1].size == SoulSize::BlackSoulGem);  // grand ran out after 1
}

// --- Empate de tamanho (deterministic tie-breaking) --------------------------

SL_TEST(SizeTie_SmallestSufficientPrefersSmallerOrdinalOnTie)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::SmallestSufficient;

	// Petty and Lesser tied at 5 each.
	const AllocationResult result = AllocateGems(6, SimpleStock(5, 5, 0, 0, 0), policy);

	SL_CHECK_EQ(result.allocated.size(), std::size_t{ 6 });
	for (std::size_t i = 0; i < 5; ++i) {
		SL_CHECK(result.allocated[i].size == SoulSize::Petty);
	}
	SL_CHECK(result.allocated[5].size == SoulSize::Lesser);
}

SL_TEST(SizeTie_LargestFirstPrefersLargerOrdinalOnTie)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::LargestFirst;

	// Greater and Grand tied at 5 each.
	const AllocationResult result = AllocateGems(6, SimpleStock(0, 0, 0, 5, 5), policy);

	SL_CHECK_EQ(result.allocated.size(), std::size_t{ 6 });
	for (std::size_t i = 0; i < 5; ++i) {
		SL_CHECK(result.allocated[i].size == SoulSize::Grand);
	}
	SL_CHECK(result.allocated[5].size == SoulSize::Greater);
}

// --- Lote vazio / lote de 1 / lote de 200 -------------------------------------

SL_TEST(EmptyBatch_ProducesEmptyResultWithoutCrashing)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::SmallestSufficient;

	const AllocationResult result = AllocateGems(0, SimpleStock(10, 10, 10, 10, 10), policy);

	SL_CHECK_EQ(result.allocated.size(), std::size_t{ 0 });
	SL_CHECK_EQ(result.unallocatedCount, std::size_t{ 0 });
}

SL_TEST(EmptyBatch_WithEmptyStock_ProducesEmptyResult)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::SmallestSufficient;

	const AllocationResult result = AllocateGems(0, {}, policy);

	SL_CHECK_EQ(result.allocated.size(), std::size_t{ 0 });
	SL_CHECK_EQ(result.unallocatedCount, std::size_t{ 0 });
	SL_CHECK(result.remaining.empty());
}

SL_TEST(BatchOfOne_AllocatesExactlyOneGem)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::SmallestSufficient;

	const AllocationResult result = AllocateGems(1, SimpleStock(1, 0, 0, 0, 0), policy);

	SL_CHECK_EQ(result.allocated.size(), std::size_t{ 1 });
	SL_CHECK(result.allocated[0].size == SoulSize::Petty);
	SL_CHECK(result.remaining.find(SoulSize::Petty) == result.remaining.end());
}

SL_TEST(BatchOf200_AllocatesAndReportsShortageCorrectly)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::SmallestSufficient;

	// 150 gems available for 200 items: 50 must be left unallocated, and
	// every allocated item index must land in [0, 200).
	const AllocationResult result = AllocateGems(200, SimpleStock(150, 0, 0, 0, 0), policy);

	SL_CHECK_EQ(result.allocated.size(), std::size_t{ 150 });
	SL_CHECK_EQ(result.unallocatedCount, std::size_t{ 50 });

	for (std::size_t i = 0; i < result.allocated.size(); ++i) {
		SL_CHECK_EQ(result.allocated[i].itemIndex, i);
	}
}

SL_TEST(BatchOf200_WithExactMatchingStock_LeavesNothingUnallocatedOrLeftover)
{
	AllocationPolicy policy;
	policy.kind = AllocationPolicyKind::LargestFirst;

	const AllocationResult result = AllocateGems(200, SimpleStock(40, 40, 40, 40, 40), policy);

	SL_CHECK_EQ(result.allocated.size(), std::size_t{ 200 });
	SL_CHECK_EQ(result.unallocatedCount, std::size_t{ 0 });
	SL_CHECK(result.remaining.empty());
}
