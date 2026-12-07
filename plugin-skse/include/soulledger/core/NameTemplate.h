// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#pragma once

#include <string>

namespace SoulLedger::Core
{
	struct NameTokens
	{
		std::string item;
		std::string enchantment;
		std::string soul;
		int index = 0;
	};

	// Replaces {item}, {enchantment}, {soul}, {n} wherever they occur in
	// a_template. Unknown tokens (e.g. "{foo}") are left untouched. Returns
	// an empty string unchanged (see file comment).
	std::string RenderNameTemplate(const std::string& a_template, const NameTokens& a_tokens);
}
