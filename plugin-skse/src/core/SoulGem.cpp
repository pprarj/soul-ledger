// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// SoulGem.cpp
// Soul Ledger - Core layer (pure logic).

#include "soulledger/core/SoulGem.h"

namespace SoulLedger::Core
{
	std::optional<SoulSize> ParseSoulSize(const std::string& a_text)
	{
		if (a_text == "petty") {
			return SoulSize::Petty;
		}
		if (a_text == "lesser") {
			return SoulSize::Lesser;
		}
		if (a_text == "common") {
			return SoulSize::Common;
		}
		if (a_text == "greater") {
			return SoulSize::Greater;
		}
		if (a_text == "grand") {
			return SoulSize::Grand;
		}
		if (a_text == "black") {
			return SoulSize::BlackSoulGem;
		}
		return std::nullopt;
	}
}
