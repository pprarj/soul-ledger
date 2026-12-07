// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// test_name_template.cpp
// Soul Ledger - Core layer unit tests.

#include "TestFramework.h"
#include "soulledger/core/NameTemplate.h"

using namespace SoulLedger::Core;

SL_TEST(RenderNameTemplate_ReplacesAllKnownTokens)
{
	NameTokens tokens;
	tokens.item = "Orcish Dagger";
	tokens.enchantment = "Fire Damage";
	tokens.soul = "grand";
	tokens.index = 3;

	const std::string rendered = RenderNameTemplate("{item} of {enchantment} [{soul}] #{n}", tokens);

	SL_CHECK(rendered == "Orcish Dagger of Fire Damage [grand] #3");
}

SL_TEST(RenderNameTemplate_EmptyTemplateReturnsEmptyString)
{
	NameTokens tokens;
	tokens.item = "Orcish Dagger";

	SL_CHECK(RenderNameTemplate("", tokens).empty());
}

SL_TEST(RenderNameTemplate_UnknownTokenLeftUntouched)
{
	NameTokens tokens;
	tokens.item = "Orcish Dagger";

	const std::string rendered = RenderNameTemplate("{item} {foo}", tokens);

	SL_CHECK(rendered == "Orcish Dagger {foo}");
}

SL_TEST(RenderNameTemplate_RepeatedTokenReplacedEverywhere)
{
	NameTokens tokens;
	tokens.item = "Dagger";

	const std::string rendered = RenderNameTemplate("{item}-{item}", tokens);

	SL_CHECK(rendered == "Dagger-Dagger");
}
