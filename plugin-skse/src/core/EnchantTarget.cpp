// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// EnchantTarget.cpp
// Soul Ledger - Core layer (pure logic).

#include "soulledger/core/EnchantTarget.h"

namespace SoulLedger::Core
{
	std::optional<Category> ParseCategory(const std::string& a_text)
	{
		if (a_text == "weapons") {
			return Category::Weapons;
		}
		if (a_text == "chest") {
			return Category::Chest;
		}
		if (a_text == "hands") {
			return Category::Hands;
		}
		if (a_text == "feet") {
			return Category::Feet;
		}
		if (a_text == "head") {
			return Category::Head;
		}
		if (a_text == "shield") {
			return Category::Shield;
		}
		if (a_text == "accessories") {
			return Category::Accessories;
		}
		if (a_text == "other") {
			return Category::Other;
		}
		return std::nullopt;
	}
}
