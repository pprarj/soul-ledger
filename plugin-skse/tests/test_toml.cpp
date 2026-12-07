// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// test_toml.cpp
// Soul Ledger - Core layer unit tests.

#include "TestFramework.h"
#include "soulledger/core/Toml.h"

using namespace SoulLedger::Core::Toml;

SL_TEST(Toml_ParsesSectionsAndScalarTypes)
{
	const std::string text =
		"[allocation]\n"
		"policy = \"smallest_sufficient\"\n"
		"reserve_reusable = true\n"
		"exact_size = \"common\"\n"
		"\n"
		"[queue]\n"
		"delay_seconds = 0.35\n"
		"hotkey_test = 35\n";

	const ParseResult result = Parse(text);

	SL_CHECK(result.errors.empty());

	const Value* policy = Find(result.table, "allocation", "policy");
	SL_CHECK(policy != nullptr);
	SL_CHECK(std::get<std::string>(*policy) == "smallest_sufficient");

	const Value* reserve = Find(result.table, "allocation", "reserve_reusable");
	SL_CHECK(reserve != nullptr);
	SL_CHECK(std::get<bool>(*reserve) == true);

	const Value* delay = Find(result.table, "queue", "delay_seconds");
	SL_CHECK(delay != nullptr);
	SL_CHECK_NEAR(std::get<double>(*delay), 0.35, 1e-9);

	const Value* hotkey = Find(result.table, "queue", "hotkey_test");
	SL_CHECK(hotkey != nullptr);
	SL_CHECK_EQ(std::get<std::int64_t>(*hotkey), std::int64_t{ 35 });
}

SL_TEST(Toml_ParsesStringAndIntegerArrays)
{
	const std::string text =
		"[allocation]\n"
		"excluded_sizes = [\"grand\", \"greater\"]\n"
		"[misc]\n"
		"numbers = [1, 2, 3]\n";

	const ParseResult result = Parse(text);

	SL_CHECK(result.errors.empty());

	const Value* excluded = Find(result.table, "allocation", "excluded_sizes");
	SL_CHECK(excluded != nullptr);
	const auto& excludedList = std::get<std::vector<std::string>>(*excluded);
	SL_CHECK_EQ(excludedList.size(), std::size_t{ 2 });
	SL_CHECK(excludedList[0] == "grand");
	SL_CHECK(excludedList[1] == "greater");

	const Value* numbers = Find(result.table, "misc", "numbers");
	SL_CHECK(numbers != nullptr);
	const auto& numberList = std::get<std::vector<std::int64_t>>(*numbers);
	SL_CHECK_EQ(numberList.size(), std::size_t{ 3 });
	SL_CHECK_EQ(numberList[2], std::int64_t{ 3 });
}

SL_TEST(Toml_IgnoresCommentsIncludingInlineAndInsideStrings)
{
	const std::string text =
		"# full line comment\n"
		"[naming]\n"
		"template = \"{item} of {enchantment}\" # trailing comment\n"
		"literal_hash = \"contains # not a comment\"\n";

	const ParseResult result = Parse(text);

	SL_CHECK(result.errors.empty());

	const Value* tmpl = Find(result.table, "naming", "template");
	SL_CHECK(tmpl != nullptr);
	SL_CHECK(std::get<std::string>(*tmpl) == "{item} of {enchantment}");

	const Value* literal = Find(result.table, "naming", "literal_hash");
	SL_CHECK(literal != nullptr);
	SL_CHECK(std::get<std::string>(*literal) == "contains # not a comment");
}

SL_TEST(Toml_MalformedLineIsSkippedAndRecordedButDoesNotStopParsing)
{
	const std::string text =
		"[queue]\n"
		"this line has no equals sign\n"
		"delay_seconds = 0.5\n";

	const ParseResult result = Parse(text);

	SL_CHECK_EQ(result.errors.size(), std::size_t{ 1 });

	const Value* delay = Find(result.table, "queue", "delay_seconds");
	SL_CHECK(delay != nullptr);
	SL_CHECK_NEAR(std::get<double>(*delay), 0.5, 1e-9);
}

SL_TEST(Toml_EmptyTextParsesWithoutErrors)
{
	const ParseResult result = Parse("");
	SL_CHECK(result.errors.empty());
	SL_CHECK(Find(result.table, "anything", "anything") == nullptr);
}

SL_TEST(Toml_FindReturnsNullptrForMissingSectionOrKey)
{
	const ParseResult result = Parse("[queue]\ndelay_seconds = 0.5\n");
	SL_CHECK(Find(result.table, "queue", "missing_key") == nullptr);
	SL_CHECK(Find(result.table, "missing_section", "delay_seconds") == nullptr);
}
