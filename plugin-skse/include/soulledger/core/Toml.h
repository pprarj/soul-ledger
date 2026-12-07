// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <variant>
#include <vector>

namespace SoulLedger::Core::Toml
{
	using Value = std::variant<
		std::monostate,
		bool,
		std::int64_t,
		double,
		std::string,
		std::vector<std::string>,
		std::vector<std::int64_t>>;

	// Keyed by section name; top-level keys (before any [section] header)
	// live under the empty-string section.
	using Section = std::map<std::string, Value>;
	using Table = std::map<std::string, Section>;

	struct ParseResult
	{
		Table table;



		std::vector<std::string> errors;
	};

	ParseResult Parse(const std::string& a_text);

	// nullptr if the section or key does not exist.
	const Value* Find(const Table& a_table, const std::string& a_section, const std::string& a_key);
}
