// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace SoulLedger::Core
{
	enum class Category : std::uint8_t
	{
		Weapons = 0,
		Chest = 1,
		Hands = 2,
		Feet = 3,
		Head = 4,
		Shield = 5,


		Accessories = 6,


		Other = 7,
	};

	inline constexpr std::uint8_t kCategoryCount = 8;

	inline const char* ToString(Category a_category)
	{
		switch (a_category) {
		case Category::Weapons:
			return "weapons";
		case Category::Chest:
			return "chest";
		case Category::Hands:
			return "hands";
		case Category::Feet:
			return "feet";
		case Category::Head:
			return "head";
		case Category::Shield:
			return "shield";
		case Category::Accessories:
			return "accessories";
		case Category::Other:
			return "other";
		}
		return "unknown";
	}

	std::optional<Category> ParseCategory(const std::string& a_text);



	struct EnchantTarget
	{
		std::uint32_t id = 0;
		Category category = Category::Weapons;
		std::string displayName;
		std::uint32_t stackCount = 1;
		std::vector<std::uint64_t> unitIds;
	};
}
