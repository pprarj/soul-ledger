// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// test_grouping.cpp
// Soul Ledger - Core layer unit tests.

#include "TestFramework.h"
#include "soulledger/core/Grouping.h"

using namespace SoulLedger::Core;

SL_TEST(GroupByBaseType_MergesSameBaseIdSummingCounts)
{
	const std::vector<RawEnchantableItem> items = {
		{ 100, Category::Weapons, "Orcish Dagger", 1 },
		{ 100, Category::Weapons, "Orcish Dagger", 7 },
		{ 200, Category::Chest, "Iron Armor", 2 },
	};

	const std::vector<EnchantTarget> targets = GroupByBaseType(items);

	SL_CHECK_EQ(targets.size(), std::size_t{ 2 });
	SL_CHECK_EQ(targets[0].id, std::uint32_t{ 100 });
	SL_CHECK_EQ(targets[0].stackCount, std::uint32_t{ 8 });
	SL_CHECK(targets[0].displayName == "Orcish Dagger");
	SL_CHECK_EQ(targets[1].id, std::uint32_t{ 200 });
	SL_CHECK_EQ(targets[1].stackCount, std::uint32_t{ 2 });
}

SL_TEST(GroupByBaseType_PreservesFirstSeenOrder)
{
	const std::vector<RawEnchantableItem> items = {
		{ 300, Category::Shield, "Steel Shield", 1 },
		{ 100, Category::Weapons, "Orcish Dagger", 1 },
		{ 300, Category::Shield, "Steel Shield", 1 },
	};

	const std::vector<EnchantTarget> targets = GroupByBaseType(items);

	SL_CHECK_EQ(targets.size(), std::size_t{ 2 });
	SL_CHECK_EQ(targets[0].id, std::uint32_t{ 300 });
	SL_CHECK_EQ(targets[1].id, std::uint32_t{ 100 });
}

SL_TEST(GroupByBaseType_EmptyInputProducesEmptyOutput)
{
	const std::vector<EnchantTarget> targets = GroupByBaseType({});
	SL_CHECK(targets.empty());
}
