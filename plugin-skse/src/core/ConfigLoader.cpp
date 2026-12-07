// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// ConfigLoader.cpp
// Soul Ledger - Core layer (pure logic).

#include "soulledger/core/ConfigLoader.h"

#include "soulledger/core/Toml.h"

#include <sstream>

namespace SoulLedger::Core
{
	namespace
	{
		void WarnBadType(std::vector<std::string>& a_warnings,
			const std::string& a_section,
			const std::string& a_key)
		{
			a_warnings.push_back(
				"[" + a_section + "]." + a_key + ": tipo invalido, usando default");
		}

		void WarnBadValue(std::vector<std::string>& a_warnings,
			const std::string& a_section,
			const std::string& a_key,
			const std::string& a_reason)
		{
			a_warnings.push_back(
				"[" + a_section + "]." + a_key + ": " + a_reason + ", usando default");
		}

		bool ReadUint32(const Toml::Table& a_table,
			const std::string& a_section,
			const std::string& a_key,
			std::uint32_t& a_out,
			std::vector<std::string>& a_warnings)
		{
			const Toml::Value* value = Toml::Find(a_table, a_section, a_key);
			if (!value) {
				return false;
			}
			if (const auto* intValue = std::get_if<std::int64_t>(value)) {
				if (*intValue < 0) {
					WarnBadValue(a_warnings, a_section, a_key, "negativo");
					return false;
				}
				a_out = static_cast<std::uint32_t>(*intValue);
				return true;
			}
			WarnBadType(a_warnings, a_section, a_key);
			return false;
		}

		bool ReadDouble(const Toml::Table& a_table,
			const std::string& a_section,
			const std::string& a_key,
			double& a_out,
			std::vector<std::string>& a_warnings)
		{
			const Toml::Value* value = Toml::Find(a_table, a_section, a_key);
			if (!value) {
				return false;
			}
			if (const auto* doubleValue = std::get_if<double>(value)) {
				a_out = *doubleValue;
				return true;
			}
			if (const auto* intValue = std::get_if<std::int64_t>(value)) {
				a_out = static_cast<double>(*intValue);
				return true;
			}
			WarnBadType(a_warnings, a_section, a_key);
			return false;
		}

		bool ReadBool(const Toml::Table& a_table,
			const std::string& a_section,
			const std::string& a_key,
			bool& a_out,
			std::vector<std::string>& a_warnings)
		{
			const Toml::Value* value = Toml::Find(a_table, a_section, a_key);
			if (!value) {
				return false;
			}
			if (const auto* boolValue = std::get_if<bool>(value)) {
				a_out = *boolValue;
				return true;
			}
			WarnBadType(a_warnings, a_section, a_key);
			return false;
		}

		bool ReadString(const Toml::Table& a_table,
			const std::string& a_section,
			const std::string& a_key,
			std::string& a_out,
			std::vector<std::string>& a_warnings)
		{
			const Toml::Value* value = Toml::Find(a_table, a_section, a_key);
			if (!value) {
				return false;
			}
			if (const auto* stringValue = std::get_if<std::string>(value)) {
				a_out = *stringValue;
				return true;
			}
			WarnBadType(a_warnings, a_section, a_key);
			return false;
		}

		bool ReadStringArray(const Toml::Table& a_table,
			const std::string& a_section,
			const std::string& a_key,
			std::vector<std::string>& a_out,
			std::vector<std::string>& a_warnings)
		{
			const Toml::Value* value = Toml::Find(a_table, a_section, a_key);
			if (!value) {
				return false;
			}
			if (const auto* arrayValue = std::get_if<std::vector<std::string>>(value)) {
				a_out = *arrayValue;
				return true;
			}
			WarnBadType(a_warnings, a_section, a_key);
			return false;
		}

		std::vector<SoulSize> ParseSoulSizeList(const std::vector<std::string>& a_names,
			const std::string& a_section,
			const std::string& a_key,
			std::vector<std::string>& a_warnings)
		{
			std::vector<SoulSize> sizes;
			sizes.reserve(a_names.size());
			for (const auto& name : a_names) {
				if (const auto size = ParseSoulSize(name)) {
					sizes.push_back(*size);
				} else {
					a_warnings.push_back(
						"[" + a_section + "]." + a_key + ": tamanho de alma desconhecido '" +
						name + "', ignorado");
				}
			}
			return sizes;
		}

		std::string EscapeTomlString(const std::string& a_text)
		{
			std::string out;
			out.reserve(a_text.size());
			for (const char c : a_text) {
				switch (c) {
				case '"':
					out += "\\\"";
					break;
				case '\\':
					out += "\\\\";
					break;
				case '\n':
					out += "\\n";
					break;
				case '\t':
					out += "\\t";
					break;
				default:
					out.push_back(c);
				}
			}
			return out;
		}

		std::string QuotedSoulSizeArray(const std::vector<SoulSize>& a_sizes)
		{
			std::string out = "[";
			for (std::size_t i = 0; i < a_sizes.size(); ++i) {
				if (i != 0) {
					out += ", ";
				}
				out += "\"";
				out += ToString(a_sizes[i]);
				out += "\"";
			}
			out += "]";
			return out;
		}

		const char* BoolText(bool a_value) { return a_value ? "true" : "false"; }

		// One writable setting, rendered exactly as it must appear on the
		// right-hand side of its "key = " in the file. The list below is the
		// single source of truth for the comment-preserving writer; a unit
		// test asserts it stays in sync with SerializeConfigToToml, because
		// two writers that can disagree WILL disagree eventually.
		struct TomlEntry
		{
			const char* section;
			const char* key;
			std::string value;
		};

		std::vector<TomlEntry> RenderConfigEntries(const Config& a_config)
		{
			// Matches SerializeConfigToToml's "out << delaySeconds": default
			// ostream formatting, not to_string (which would pad to 6 zeros).
			std::ostringstream delay;
			delay << a_config.queue.delaySeconds;

			std::vector<TomlEntry> entries;
			entries.push_back({ "hotkeys", "open_panel", std::to_string(a_config.hotkeys.openPanel) });
			entries.push_back({ "hotkeys", "open_panel_modifiers", std::to_string(a_config.hotkeys.openPanelModifiers) });
			entries.push_back({ "hotkeys", "confirm", std::to_string(a_config.hotkeys.confirm) });
			entries.push_back({ "hotkeys", "cancel", std::to_string(a_config.hotkeys.cancel) });
			entries.push_back({ "allocation", "policy", std::string("\"") + ToString(a_config.allocation.policy) + "\"" });
			entries.push_back({ "allocation", "excluded_sizes", QuotedSoulSizeArray(a_config.allocation.excludedSizes) });
			entries.push_back({ "allocation", "exact_size", std::string("\"") + ToString(a_config.allocation.exactSize) + "\"" });
			entries.push_back({ "allocation", "custom_order", QuotedSoulSizeArray(a_config.allocation.customOrder) });
			entries.push_back({ "allocation", "reserve_reusable", BoolText(a_config.allocation.reserveReusable) });
			entries.push_back({ "naming", "template", "\"" + EscapeTomlString(a_config.naming.templateText) + "\"" });
			entries.push_back({ "queue", "delay_seconds", delay.str() });
			entries.push_back({ "queue", "pause_on_save", BoolText(a_config.queue.pauseOnSave) });
			entries.push_back({ "queue", "pause_on_menu_exit", BoolText(a_config.queue.pauseOnMenuExit) });
			entries.push_back({ "ui", "initial_category", std::string("\"") + ToString(a_config.ui.initialCategory) + "\"" });
			entries.push_back({ "ui", "group_by_type", BoolText(a_config.ui.groupByType) });
			entries.push_back({ "ui", "show_preview", BoolText(a_config.ui.showPreview) });
			entries.push_back({ "features", "reuse_dynamic_enchantment", BoolText(a_config.features.reuseDynamicEnchantment) });
			entries.push_back({ "features", "enable_execution", BoolText(a_config.features.enableExecution) });
			entries.push_back({ "logging", "level", "\"" + EscapeTomlString(a_config.logging.level) + "\"" });
			return entries;
		}

		std::string TrimAscii(const std::string& a_text)
		{
			const auto first = a_text.find_first_not_of(" \t\r\n");
			if (first == std::string::npos) {
				return {};
			}
			const auto last = a_text.find_last_not_of(" \t\r\n");
			return a_text.substr(first, last - first + 1);
		}

		// Splits into lines KEEPING each line's own terminator, so a file
		// written with CRLF stays CRLF and one with LF stays LF. Rewriting a
		// player's file with different line endings would be a gratuitous
		// whole-file diff for a one-value change.
		std::vector<std::string> SplitKeepingTerminators(const std::string& a_text)
		{
			std::vector<std::string> lines;
			std::size_t start = 0;
			while (start < a_text.size()) {
				const auto newline = a_text.find('\n', start);
				if (newline == std::string::npos) {
					lines.push_back(a_text.substr(start));
					break;
				}
				lines.push_back(a_text.substr(start, newline - start + 1));
				start = newline + 1;
			}
			return lines;
		}

		// "[section]" -> section name, else empty. Ignores a trailing comment.
		std::string SectionNameOf(const std::string& a_trimmedLine)
		{
			if (a_trimmedLine.size() < 2 || a_trimmedLine.front() != '[') {
				return {};
			}
			const auto close = a_trimmedLine.find(']');
			if (close == std::string::npos) {
				return {};
			}
			return TrimAscii(a_trimmedLine.substr(1, close - 1));
		}

		// Key on the left of '=', or empty when the line is not an assignment
		// (blank, comment, section header, malformed).
		std::string AssignmentKeyOf(const std::string& a_line, std::size_t& a_equalsPos)
		{
			const std::string trimmed = TrimAscii(a_line);
			if (trimmed.empty() || trimmed.front() == '#' || trimmed.front() == '[') {
				return {};
			}
			a_equalsPos = a_line.find('=');
			if (a_equalsPos == std::string::npos) {
				return {};
			}
			const std::string key = TrimAscii(a_line.substr(0, a_equalsPos));
			if (key.empty() || key.find_first_of(" \t\"'#[]") != std::string::npos) {
				return {};
			}
			return key;
		}

		// Trailing "# ..." of the value part, if any, so an inline comment the
		// player wrote survives the value being rewritten. Quote-aware: a '#'
		// inside a string is part of the value, not a comment.
		std::string InlineCommentOf(const std::string& a_valuePart)
		{
			bool inString = false;
			for (std::size_t i = 0; i < a_valuePart.size(); ++i) {
				const char c = a_valuePart[i];
				if (c == '\\' && inString) {
					++i;
					continue;
				}
				if (c == '"') {
					inString = !inString;
					continue;
				}
				if (c == '#' && !inString) {
					return TrimAscii(a_valuePart.substr(i));
				}
			}
			return {};
		}

		std::string LineTerminatorOf(const std::string& a_line)
		{
			if (a_line.size() >= 2 && a_line.compare(a_line.size() - 2, 2, "\r\n") == 0) {
				return "\r\n";
			}
			if (!a_line.empty() && a_line.back() == '\n') {
				return "\n";
			}
			return {};
		}
	}

	ConfigLoadResult LoadConfigFromToml(const std::string& a_tomlText)
	{
		ConfigLoadResult result;

		const Toml::ParseResult parsed = Toml::Parse(a_tomlText);
		for (const auto& error : parsed.errors) {
			result.warnings.push_back("toml: " + error);
		}

		Config& config = result.config;
		auto& warnings = result.warnings;
		const Toml::Table& table = parsed.table;

		ReadUint32(table, "hotkeys", "open_panel", config.hotkeys.openPanel, warnings);
		ReadUint32(table, "hotkeys", "open_panel_modifiers", config.hotkeys.openPanelModifiers, warnings);
		ReadUint32(table, "hotkeys", "confirm", config.hotkeys.confirm, warnings);
		ReadUint32(table, "hotkeys", "cancel", config.hotkeys.cancel, warnings);

		std::string policyText;
		if (ReadString(table, "allocation", "policy", policyText, warnings)) {
			if (const auto kind = ParseAllocationPolicyKind(policyText)) {
				config.allocation.policy = *kind;
			} else {
				WarnBadValue(warnings, "allocation", "policy", "politica desconhecida '" + policyText + "'");
			}
		}

		std::vector<std::string> excludedNames;
		if (ReadStringArray(table, "allocation", "excluded_sizes", excludedNames, warnings)) {
			config.allocation.excludedSizes = ParseSoulSizeList(excludedNames, "allocation", "excluded_sizes", warnings);
		}

		std::string exactSizeText;
		if (ReadString(table, "allocation", "exact_size", exactSizeText, warnings)) {
			if (const auto size = ParseSoulSize(exactSizeText)) {
				config.allocation.exactSize = *size;
			} else {
				WarnBadValue(warnings, "allocation", "exact_size", "tamanho de alma desconhecido '" + exactSizeText + "'");
			}
		}

		std::vector<std::string> customOrderNames;
		if (ReadStringArray(table, "allocation", "custom_order", customOrderNames, warnings)) {
			config.allocation.customOrder = ParseSoulSizeList(customOrderNames, "allocation", "custom_order", warnings);
		}

		ReadBool(table, "allocation", "reserve_reusable", config.allocation.reserveReusable, warnings);

		ReadString(table, "naming", "template", config.naming.templateText, warnings);

		ReadDouble(table, "queue", "delay_seconds", config.queue.delaySeconds, warnings);
		ReadBool(table, "queue", "pause_on_save", config.queue.pauseOnSave, warnings);
		ReadBool(table, "queue", "pause_on_menu_exit", config.queue.pauseOnMenuExit, warnings);

		std::string categoryText;
		if (ReadString(table, "ui", "initial_category", categoryText, warnings)) {
			if (const auto category = ParseCategory(categoryText)) {
				config.ui.initialCategory = *category;
			} else {
				WarnBadValue(warnings, "ui", "initial_category", "categoria desconhecida '" + categoryText + "'");
			}
		}
		ReadBool(table, "ui", "group_by_type", config.ui.groupByType, warnings);
		ReadBool(table, "ui", "show_preview", config.ui.showPreview, warnings);

		ReadBool(table, "features", "reuse_dynamic_enchantment", config.features.reuseDynamicEnchantment, warnings);
		ReadBool(table, "features", "enable_execution", config.features.enableExecution, warnings);

		std::string levelText;
		if (ReadString(table, "logging", "level", levelText, warnings)) {
			if (levelText == "trace" || levelText == "debug" || levelText == "info") {
				config.logging.level = levelText;
			} else {
				WarnBadValue(warnings, "logging", "level", "nivel desconhecido '" + levelText + "'");
			}
		}

		ClampToSafeRanges(config);

		return result;
	}

	std::string SerializeConfigToToml(const Config& a_config)
	{
		std::ostringstream out;

		out << "# SoulLedger.toml\n"
			<< "# Configuration for Soul Ledger - Batch Enchanting and Queue.\n"
			<< "#\n"
			<< "# Written by the F1 Mod Control Panel -> Soul Ledger -> Settings entry's Save\n"
			<< "# button. A missing file, a missing key, or a malformed value never crashes\n"
			<< "# the plugin: the affected field silently falls back to its default and a\n"
			<< "# warning is written to SoulLedger.log (Documents/My Games/Skyrim Special\n"
			<< "# Edition/SKSE/).\n\n";

		out << "[hotkeys]\n"
			<< "# DirectInput scan codes. open_panel_modifiers is a bitmask: 1=Shift,\n"
			<< "# 2=Ctrl, 4=Alt, 0=no modifier required. Any key and any combination of\n"
			<< "# modifiers is accepted - rebind from the F1 Settings entry instead of\n"
			<< "# editing these by hand.\n"
			<< "open_panel = " << a_config.hotkeys.openPanel << "\n"
			<< "open_panel_modifiers = " << a_config.hotkeys.openPanelModifiers << "\n"
			<< "confirm = " << a_config.hotkeys.confirm << "\n"
			<< "cancel = " << a_config.hotkeys.cancel << "\n\n";

		out << "[allocation]\n"
			<< "# One of: smallest_sufficient, largest_first, exact_size, custom.\n"
			<< "policy = \"" << ToString(a_config.allocation.policy) << "\"\n"
			<< "# Soul sizes the chosen policy will never touch. One of: petty, lesser,\n"
			<< "# common, greater, grand, black. black excluded by default (same soul\n"
			<< "# level as grand, kept separate on purpose).\n"
			<< "excluded_sizes = " << QuotedSoulSizeArray(a_config.allocation.excludedSizes) << "\n"
			<< "# Only used when policy = \"exact_size\".\n"
			<< "exact_size = \"" << ToString(a_config.allocation.exactSize) << "\"\n"
			<< "# Only used when policy = \"custom\" - ordered list of preferred soul sizes.\n"
			<< "custom_order = " << QuotedSoulSizeArray(a_config.allocation.customOrder) << "\n"
			<< "# Azura's Star / The Black Star are never used by a batch at all anymore -\n"
			<< "# this setting has no effect, kept for backward compatibility.\n"
			<< "reserve_reusable = " << BoolText(a_config.allocation.reserveReusable) << "\n\n";

		out << "[naming]\n"
			<< "# Tokens: {item} {enchantment} {soul} {n}. Empty falls back to vanilla auto-naming.\n"
			<< "template = \"" << EscapeTomlString(a_config.naming.templateText) << "\"\n\n";

		out << "[queue]\n"
			<< "delay_seconds = " << a_config.queue.delaySeconds << "\n"
			<< "pause_on_save = " << BoolText(a_config.queue.pauseOnSave) << "\n"
			<< "pause_on_menu_exit = " << BoolText(a_config.queue.pauseOnMenuExit) << "\n\n";

		out << "[ui]\n"
			<< "# One of: weapons, chest, hands, feet, head, shield.\n"
			<< "initial_category = \"" << ToString(a_config.ui.initialCategory) << "\"\n"
			<< "group_by_type = " << BoolText(a_config.ui.groupByType) << "\n"
			<< "show_preview = " << BoolText(a_config.ui.showPreview) << "\n\n";

		out << "[features]\n"
			<< "reuse_dynamic_enchantment = " << BoolText(a_config.features.reuseDynamicEnchantment) << "\n"
			<< "# Docs/DECISIONS.md D035: this is the single most destructive setting in\n"
			<< "# the mod - it consumes real inventory items/soul gems. On by default -\n"
			<< "# turn it off if you only want to preview pairings without applying them.\n"
			<< "enable_execution = " << BoolText(a_config.features.enableExecution) << "\n\n";

		out << "[logging]\n"
			<< "# One of: trace, debug, info.\n"
			<< "level = \"" << a_config.logging.level << "\"\n";

		return out.str();
	}

	std::string SerializeConfigPreservingComments(const Config& a_config,
		const std::string& a_existingToml)
	{
		// No file yet (first run, or the player deleted it): nothing to
		// preserve, so write the full documented template.
		if (TrimAscii(a_existingToml).empty()) {
			return SerializeConfigToToml(a_config);
		}

		const std::vector<TomlEntry> entries = RenderConfigEntries(a_config);
		std::vector<bool> written(entries.size(), false);
		const std::vector<std::string> lines = SplitKeepingTerminators(a_existingToml);

		// Which section each line belongs to. A key means nothing without
		// its section - "level" is only [logging].level.
		std::vector<std::string> lineSection(lines.size());
		{
			std::string current;
			for (std::size_t i = 0; i < lines.size(); ++i) {
				const std::string name = SectionNameOf(TrimAscii(lines[i]));
				if (!name.empty()) {
					current = name;
				}
				lineSection[i] = current;
			}
		}

		// Last non-blank line of each section, so a key missing from the
		// file is appended INSIDE its own section instead of at the end of
		// the file, where it would silently belong to whatever came last.
		std::vector<std::string> sectionNames;
		std::vector<std::size_t> sectionLastLine;
		for (std::size_t i = 0; i < lines.size(); ++i) {
			if (lineSection[i].empty() || TrimAscii(lines[i]).empty()) {
				continue;
			}
			bool found = false;
			for (std::size_t s = 0; s < sectionNames.size(); ++s) {
				if (sectionNames[s] == lineSection[i]) {
					sectionLastLine[s] = i;
					found = true;
					break;
				}
			}
			if (!found) {
				sectionNames.push_back(lineSection[i]);
				sectionLastLine.push_back(i);
			}
		}

		std::string terminator = "\n";
		for (const auto& line : lines) {
			const std::string found = LineTerminatorOf(line);
			if (!found.empty()) {
				terminator = found;
				break;
			}
		}

		const auto endsWithNewline = [](const std::string& a_text) {
			return !a_text.empty() && a_text.back() == '\n';
		};

		std::string out;
		for (std::size_t i = 0; i < lines.size(); ++i) {
			const std::string& line = lines[i];

			std::size_t equalsPos = 0;
			const std::string key = AssignmentKeyOf(line, equalsPos);
			bool replaced = false;
			if (!key.empty()) {
				for (std::size_t e = 0; e < entries.size(); ++e) {
					if (lineSection[i] != entries[e].section || key != entries[e].key) {
						continue;
					}
					const std::string lineEnd = LineTerminatorOf(line);
					const std::string valuePart = line.substr(equalsPos + 1,
						line.size() - equalsPos - 1 - lineEnd.size());

					// Everything left of '=' is kept byte for byte, so the
					// player's own indentation and spacing survive.
					out += line.substr(0, equalsPos + 1);
					out += " ";
					out += entries[e].value;

					const std::string comment = InlineCommentOf(valuePart);
					if (!comment.empty()) {
						out += "  ";
						out += comment;
					}
					out += lineEnd;

					written[e] = true;
					replaced = true;
					break;
				}
			}
			if (!replaced) {
				out += line;
			}

			for (std::size_t s = 0; s < sectionNames.size(); ++s) {
				if (sectionLastLine[s] != i) {
					continue;
				}
				for (std::size_t e = 0; e < entries.size(); ++e) {
					if (written[e] || sectionNames[s] != entries[e].section) {
						continue;
					}
					if (!endsWithNewline(out)) {
						out += terminator;
					}
					out += entries[e].key;
					out += " = ";
					out += entries[e].value;
					out += terminator;
					written[e] = true;
				}
			}
		}

		// Sections absent from the file entirely - appended at the end with
		// their header, in the canonical order of RenderConfigEntries.
		for (std::size_t e = 0; e < entries.size(); ++e) {
			if (written[e]) {
				continue;
			}
			if (!endsWithNewline(out)) {
				out += terminator;
			}
			out += terminator;
			out += "[";
			out += entries[e].section;
			out += "]";
			out += terminator;
			for (std::size_t rest = e; rest < entries.size(); ++rest) {
				if (written[rest] || std::string(entries[rest].section) != entries[e].section) {
					continue;
				}
				out += entries[rest].key;
				out += " = ";
				out += entries[rest].value;
				out += terminator;
				written[rest] = true;
			}
		}

		return out;
	}
}
