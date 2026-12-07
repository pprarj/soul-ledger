// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// NameTemplate.cpp
// Soul Ledger - Core layer (pure logic).

#include "soulledger/core/NameTemplate.h"

namespace SoulLedger::Core
{
	namespace
	{
		void ReplaceAll(std::string& a_text, const std::string& a_token, const std::string& a_value)
		{
			std::size_t pos = 0;
			while ((pos = a_text.find(a_token, pos)) != std::string::npos) {
				a_text.replace(pos, a_token.size(), a_value);
				pos += a_value.size();
			}
		}
	}

	std::string RenderNameTemplate(const std::string& a_template, const NameTokens& a_tokens)
	{
		if (a_template.empty()) {
			return {};
		}

		std::string result = a_template;
		ReplaceAll(result, "{item}", a_tokens.item);
		ReplaceAll(result, "{enchantment}", a_tokens.enchantment);
		ReplaceAll(result, "{soul}", a_tokens.soul);
		ReplaceAll(result, "{n}", std::to_string(a_tokens.index));
		return result;
	}
}
