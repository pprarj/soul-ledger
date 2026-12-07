// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// EnchantOption.h
// Soul Ledger - Core layer (pure logic). No CommonLibSSE dependency.
//
// Item compatibility is supplied by the engine layer from game records.

#pragma once

#include "EnchantTarget.h"

#include <cstdint>
#include <string>
#include <vector>

namespace SoulLedger::Core
{
	enum class OptionType : std::uint8_t
	{
		Weapon = 0,
		Armor = 1,
	};



	struct EnchantOption
	{
		std::uint32_t id = 0;
		std::string name;
		OptionType type = OptionType::Weapon;
		std::vector<Category> allowedSlots;
	};
}
