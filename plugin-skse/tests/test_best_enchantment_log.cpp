// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
#include "TestFramework.h"
#include "soulledger/engine/BestEnchantmentLog.h"

#include <array>

namespace Trace = SoulLedger::Engine::BestEnchantmentLog;
using SoulLedger::Core::SoulSize;

namespace
{
	constexpr Trace::Request kFirst{ 41, { 0x123, SoulSize::Petty } };
	constexpr Trace::Request kNext{ 42, { 0x123, SoulSize::Grand } };
	constexpr std::array<std::uint32_t, 2> kForward{ 0x31, 0x12 };
	constexpr std::array<std::uint32_t, 2> kReverse{ 0x12, 0x31 };
}

SL_TEST(BestEnchantmentLog_CandidateAndAppliedShareOrderedIdentifiersAndGold)
{
	SL_CHECK_EQ(Trace::Candidate(kFirst, 0x7, kForward, 250, 300, 50.0f, true, "Fire\n+ Frost"),
		"Best Enchantment: request=41 event=candidate item=0x00000123 soul=petty"
		" gem=0x00000007 ench=[0x00000031,0x00000012] gold=250"
		" charge=300 cost=50 cache=hit candidate='Fire + Frost'");
	SL_CHECK_EQ(Trace::Quote(kFirst, "applied", 0x7, kForward, 250),
		"Best Enchantment: request=41 event=applied item=0x00000123 soul=petty"
		" gem=0x00000007 ench=[0x00000031,0x00000012] gold=250");
}

SL_TEST(BestEnchantmentLog_DistinguishesRequestsAndOppositePairOrders)
{
	SL_CHECK_EQ(Trace::Event(kFirst, "request"), "Best Enchantment: request=41 event=request item=0x00000123 soul=petty");
	SL_CHECK_EQ(Trace::Candidate(kNext, 0xab, kReverse, 600, 1400, 35.0f, false, "Frost + Fire"),
		"Best Enchantment: request=42 event=candidate item=0x00000123 soul=grand"
		" gem=0x000000ab ench=[0x00000012,0x00000031] gold=600"
		" charge=1400 cost=35 cache=miss candidate='Frost + Fire'");
}

SL_TEST(BestEnchantmentLog_DiscardsAndErrorsCannotBeReadAsAppliedSelections)
{
	SL_CHECK_EQ(Trace::Outcome(kFirst, "discarded", "selection_changed"),
		"Best Enchantment: request=41 event=discarded item=0x00000123 soul=petty reason=selection_changed");
	SL_CHECK_EQ(Trace::Candidate(kNext, 0xab, kReverse, std::nullopt, 0, 0.0f, false, "Frost + Fire"),
		"Best Enchantment: request=42 event=candidate item=0x00000123 soul=grand"
		" gem=0x000000ab ench=[0x00000012,0x00000031] gold=unavailable"
		" charge=0 cost=0 cache=miss candidate='Frost + Fire'");
	SL_CHECK_EQ(Trace::Outcome(kNext, "error", "quote_unavailable"),
		"Best Enchantment: request=42 event=error item=0x00000123 soul=grand reason=quote_unavailable");
}
