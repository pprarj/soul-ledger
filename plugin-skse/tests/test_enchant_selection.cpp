// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
#include "TestFramework.h"
#include "soulledger/core/EnchantSelection.h"

using namespace SoulLedger::Core;

namespace
{
	const std::vector<EnchantOption> kOptions{
		{ 1, "Banish" },
		{ 2, "Absorb Health" },
		{ 3, "Fire Damage" },
	};
}

SL_TEST(FilterEnchantments_UsesUnionForVisibleItemsAndIntersectionForCheckedItems)
{
	const std::vector<std::vector<std::uint32_t>> byItem{ { 1, 2 }, { 2, 3 } };
	const auto visible = FilterEnchantments(kOptions, byItem, false);
	SL_CHECK_EQ(visible.size(), std::size_t{ 3 });
	if (visible.size() == 3) {
		SL_CHECK_EQ(visible.front().id, std::uint32_t{ 1 });
	}

	const auto checked = FilterEnchantments(kOptions, byItem, true);
	SL_CHECK_EQ(checked.size(), std::size_t{ 1 });
	if (!checked.empty()) {
		SL_CHECK_EQ(checked.front().id, std::uint32_t{ 2 });
	}
}

SL_TEST(FilterEnchantments_EmptyItemSetOrIncompatibleCheckedItemLeavesNoOptions)
{
	const std::vector<std::vector<std::uint32_t>> byItem{ { 1 }, {} };
	SL_CHECK(FilterEnchantments(kOptions, {}, false).empty());
	SL_CHECK(FilterEnchantments(kOptions, {}, true).empty());
	SL_CHECK(FilterEnchantments(kOptions, byItem, true).empty());
	SL_CHECK_EQ(FilterEnchantments(kOptions, byItem, false).size(), std::size_t{ 1 });
}

SL_TEST(RankEnchantments_ScoresBothOrdersOfEachPairRatherThanCombiningTopSingles)
{
	const auto best = RankEnchantments(kOptions, 2, [](std::span<const std::size_t> a_candidate) -> std::optional<std::int32_t> {
		if (a_candidate.size() == 1) {
			return 100 - static_cast<std::int32_t>(a_candidate[0]);
		}
		return a_candidate[0] == 2 && a_candidate[1] == 1 ? 300 : 150;
	});
	SL_CHECK(best.has_value());
	if (best) {
		const std::vector<std::uint32_t> expected{ 3, 2 };
		SL_CHECK(best->ids == expected);
		SL_CHECK_EQ(best->gold, 300);
	}
}

SL_TEST(RankEnchantments_BreaksGoldTiesByNameAndCanChooseBelowTheCap)
{
	const auto best = RankEnchantments(kOptions, 2, [](std::span<const std::size_t> a_candidate) {
		return a_candidate.size() == 1 ? 200 : 100;
	});
	SL_CHECK(best.has_value());
	if (best) {
		const std::vector<std::uint32_t> expected{ 2 };
		SL_CHECK(best->ids == expected);
	}
}

SL_TEST(RankEnchantments_ReachesTheLiveCapWithDistinctEnchantments)
{
	const auto best = RankEnchantments(kOptions, 3, [](std::span<const std::size_t> a_candidate) {
		return static_cast<std::int32_t>(a_candidate.size());
	});
	SL_CHECK(best.has_value());
	if (best) {
		const std::vector<std::uint32_t> expected{ 2, 1, 3 };
		SL_CHECK(best->ids == expected);
	}
}

SL_TEST(RankEnchantments_DoesNotClaimAMaximumIfACandidateCouldNotBePriced)
{
	const auto best = RankEnchantments(kOptions, 2, [](std::span<const std::size_t> a_candidate) -> std::optional<std::int32_t> {
		if (a_candidate.size() == 1) {
			return 100;
		}
		return std::nullopt;
	});
	SL_CHECK(!best);
}
