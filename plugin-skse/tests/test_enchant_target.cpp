// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#include "TestFramework.h"
#include "soulledger/core/EnchantTarget.h"

using namespace SoulLedger::Core;

SL_TEST(Category_ToStringParseCategory_RoundTripsEveryCategory)
{
	for (std::uint8_t i = 0; i < kCategoryCount; ++i) {
		const auto category = static_cast<Category>(i);
		const auto parsed = ParseCategory(ToString(category));
		SL_CHECK(parsed.has_value());
		if (parsed) {
			SL_CHECK(*parsed == category);
		}
	}
}

SL_TEST(Category_ParseCategory_Accessories)
{
	const auto parsed = ParseCategory("accessories");
	SL_CHECK(parsed.has_value());
	SL_CHECK(parsed && *parsed == Category::Accessories);
}

SL_TEST(Category_ParseCategory_Other)
{
	const auto parsed = ParseCategory("other");
	SL_CHECK(parsed.has_value());
	SL_CHECK(parsed && *parsed == Category::Other);
}

SL_TEST(Category_ParseCategory_UnknownTextReturnsNullopt)
{
	SL_CHECK(!ParseCategory("earrings").has_value());
	SL_CHECK(!ParseCategory("").has_value());
}

SL_TEST(Category_kCategoryCount_IsEight)
{
	SL_CHECK_EQ(kCategoryCount, std::uint8_t{ 8 });
}
