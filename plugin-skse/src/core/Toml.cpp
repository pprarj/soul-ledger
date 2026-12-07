// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// Toml.cpp
// Soul Ledger - Core layer (pure logic).

#include "soulledger/core/Toml.h"

#include <cctype>
#include <charconv>
#include <sstream>

namespace SoulLedger::Core::Toml
{
	namespace
	{
		std::string Trim(const std::string& a_text)
		{
			const std::size_t begin = a_text.find_first_not_of(" \t\r\n");
			if (begin == std::string::npos) {
				return {};
			}
			const std::size_t end = a_text.find_last_not_of(" \t\r\n");
			return a_text.substr(begin, end - begin + 1);
		}

		// Removes a trailing '#' comment, but never one that appears inside
		// a quoted string.
		std::string StripInlineComment(const std::string& a_line)
		{
			bool inQuotes = false;
			char quoteChar = '\0';

			for (std::size_t i = 0; i < a_line.size(); ++i) {
				const char c = a_line[i];
				if (inQuotes) {
					if (c == '\\' && i + 1 < a_line.size()) {
						++i;
						continue;
					}
					if (c == quoteChar) {
						inQuotes = false;
					}
					continue;
				}

				if (c == '"' || c == '\'') {
					inQuotes = true;
					quoteChar = c;
					continue;
				}

				if (c == '#') {
					return a_line.substr(0, i);
				}
			}

			return a_line;
		}

		// Splits on top-level commas only (not inside quotes), used for
		// array contents. Assumes a_text has already had its outer [ ]
		// stripped.
		std::vector<std::string> SplitTopLevelCommas(const std::string& a_text)
		{
			std::vector<std::string> parts;
			std::string current;
			bool inQuotes = false;
			char quoteChar = '\0';

			for (std::size_t i = 0; i < a_text.size(); ++i) {
				const char c = a_text[i];
				if (inQuotes) {
					current.push_back(c);
					if (c == '\\' && i + 1 < a_text.size()) {
						current.push_back(a_text[++i]);
						continue;
					}
					if (c == quoteChar) {
						inQuotes = false;
					}
					continue;
				}

				if (c == '"' || c == '\'') {
					inQuotes = true;
					quoteChar = c;
					current.push_back(c);
					continue;
				}

				if (c == ',') {
					parts.push_back(Trim(current));
					current.clear();
					continue;
				}

				current.push_back(c);
			}

			const std::string tail = Trim(current);
			if (!tail.empty()) {
				parts.push_back(tail);
			}

			return parts;
		}

		// nullopt-like via bool return: parses a double-quoted or
		// single-quoted string literal, unescaping \" \\ \n \t. Returns
		// false if a_text is not a well-formed quoted string.
		bool ParseQuotedString(const std::string& a_text, std::string& a_out)
		{
			if (a_text.size() < 2) {
				return false;
			}
			const char quote = a_text.front();
			if ((quote != '"' && quote != '\'') || a_text.back() != quote) {
				return false;
			}

			const std::size_t contentEnd = a_text.size() - 1;  // index of closing quote
			std::string result;
			for (std::size_t i = 1; i < contentEnd; ++i) {
				const char c = a_text[i];
				if (quote == '"' && c == '\\' && i + 1 < contentEnd) {
					const char next = a_text[i + 1];
					switch (next) {
					case '"':
						result.push_back('"');
						++i;
						continue;
					case '\\':
						result.push_back('\\');
						++i;
						continue;
					case 'n':
						result.push_back('\n');
						++i;
						continue;
					case 't':
						result.push_back('\t');
						++i;
						continue;
					default:
						break;
					}
				}
				result.push_back(c);
			}

			a_out = std::move(result);
			return true;
		}

		bool ParseInteger(const std::string& a_text, std::int64_t& a_out)
		{
			if (a_text.empty()) {
				return false;
			}
			const char* begin = a_text.data();
			const char* end = a_text.data() + a_text.size();
			const auto result = std::from_chars(begin, end, a_out);
			return result.ec == std::errc{} && result.ptr == end;
		}

		bool ParseFloat(const std::string& a_text, double& a_out)
		{
			if (a_text.empty()) {
				return false;
			}
			try {
				std::size_t consumed = 0;
				const double value = std::stod(a_text, &consumed);
				if (consumed != a_text.size()) {
					return false;
				}
				a_out = value;
				return true;
			} catch (...) {
				return false;
			}
		}

		bool IsArrayLiteral(const std::string& a_text)
		{
			return a_text.size() >= 2 && a_text.front() == '[' && a_text.back() == ']';
		}

		// Returns false (leaving a_out untouched) if a_text does not parse
		// as any recognized scalar or array shape.
		bool ParseValue(const std::string& a_text, Value& a_out)
		{
			std::string str;
			if (ParseQuotedString(a_text, str)) {
				a_out = std::move(str);
				return true;
			}

			if (a_text == "true") {
				a_out = true;
				return true;
			}
			if (a_text == "false") {
				a_out = false;
				return true;
			}

			if (IsArrayLiteral(a_text)) {
				const std::string inner = Trim(a_text.substr(1, a_text.size() - 2));
				if (inner.empty()) {
					a_out = std::vector<std::string>{};
					return true;
				}

				const std::vector<std::string> elements = SplitTopLevelCommas(inner);

				std::string firstStr;
				if (ParseQuotedString(elements.front(), firstStr)) {
					std::vector<std::string> values;
					values.reserve(elements.size());
					for (const auto& element : elements) {
						std::string value;
						if (!ParseQuotedString(element, value)) {
							return false;
						}
						values.push_back(std::move(value));
					}
					a_out = std::move(values);
					return true;
				}

				std::int64_t firstInt = 0;
				if (ParseInteger(elements.front(), firstInt)) {
					std::vector<std::int64_t> values;
					values.reserve(elements.size());
					for (const auto& element : elements) {
						std::int64_t value = 0;
						if (!ParseInteger(element, value)) {
							return false;
						}
						values.push_back(value);
					}
					a_out = std::move(values);
					return true;
				}

				return false;
			}

			std::int64_t intValue = 0;
			if (ParseInteger(a_text, intValue)) {
				a_out = intValue;
				return true;
			}

			double doubleValue = 0.0;
			if (ParseFloat(a_text, doubleValue)) {
				a_out = doubleValue;
				return true;
			}

			return false;
		}
	}

	ParseResult Parse(const std::string& a_text)
	{
		ParseResult result;
		result.table[""];  // top-level section always exists, even if empty

		std::istringstream stream(a_text);
		std::string rawLine;
		std::string currentSection;
		int lineNumber = 0;

		while (std::getline(stream, rawLine)) {
			++lineNumber;

			const std::string noComment = StripInlineComment(rawLine);
			const std::string line = Trim(noComment);

			if (line.empty()) {
				continue;
			}

			if (line.front() == '[') {
				if (line.back() != ']' || line.size() < 3) {
					result.errors.push_back(
						"linha " + std::to_string(lineNumber) + ": cabecalho de secao invalido");
					continue;
				}
				const std::string name = Trim(line.substr(1, line.size() - 2));
				if (name.empty()) {
					result.errors.push_back(
						"linha " + std::to_string(lineNumber) + ": nome de secao vazio");
					continue;
				}
				currentSection = name;
				result.table[currentSection];
				continue;
			}

			const std::size_t eq = line.find('=');
			if (eq == std::string::npos) {
				result.errors.push_back(
					"linha " + std::to_string(lineNumber) + ": esperado 'chave = valor'");
				continue;
			}

			const std::string key = Trim(line.substr(0, eq));
			const std::string valueText = Trim(line.substr(eq + 1));

			if (key.empty()) {
				result.errors.push_back("linha " + std::to_string(lineNumber) + ": chave vazia");
				continue;
			}

			Value value;
			if (!ParseValue(valueText, value)) {
				result.errors.push_back(
					"linha " + std::to_string(lineNumber) + ": valor invalido para '" + key + "'");
				continue;
			}

			result.table[currentSection][key] = std::move(value);
		}

		return result;
	}

	const Value* Find(const Table& a_table, const std::string& a_section, const std::string& a_key)
	{
		const auto sectionIt = a_table.find(a_section);
		if (sectionIt == a_table.end()) {
			return nullptr;
		}
		const auto keyIt = sectionIt->second.find(a_key);
		if (keyIt == sectionIt->second.end()) {
			return nullptr;
		}
		return &keyIt->second;
	}
}
