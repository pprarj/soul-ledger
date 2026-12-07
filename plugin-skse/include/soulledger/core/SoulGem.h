// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace SoulLedger::Core
{


	enum class SoulSize : std::uint8_t
	{
		Petty = 0,
		Lesser = 1,
		Common = 2,
		Greater = 3,
		Grand = 4,
		BlackSoulGem = 5,
	};

	inline constexpr std::uint8_t kSoulSizeCount = 6;

	inline const char* ToString(SoulSize a_size)
	{
		switch (a_size) {
		case SoulSize::Petty:
			return "petty";
		case SoulSize::Lesser:
			return "lesser";
		case SoulSize::Common:
			return "common";
		case SoulSize::Greater:
			return "greater";
		case SoulSize::Grand:
			return "grand";
		case SoulSize::BlackSoulGem:


			return "black";
		}
		return "unknown";
	}

	// Case-insensitive; used by ConfigLoader when reading policy exclusions,
	// exact_size and custom_order from the TOML file. Returns nullopt for
	// anything that does not match one of the five names exactly.
	std::optional<SoulSize> ParseSoulSize(const std::string& a_text);

	// One stock entry: a count of gems of a given size, or a single reusable
	// gem (Azura's Star / The Black Star) which never depletes.
	struct SoulGemStock
	{
		SoulSize size = SoulSize::Petty;

		// Ignored (treated as inexhaustible) when reusable == true.
		std::uint32_t quantity = 0;



		bool reusable = false;
	};
}
