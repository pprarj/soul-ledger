// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
#pragma once

#include "soulledger/core/Pairing.h"

#include <algorithm>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace SoulLedger::Engine::BestEnchantmentLog
{
	struct Request
	{
		std::uint64_t id;
		Core::Pairing pairing;
	};

	inline std::string Event(const Request& a_request, std::string_view a_event)
	{
		return std::format("Best Enchantment: request={} event={} item={:#010x} soul={}",
			a_request.id, a_event, a_request.pairing.targetId, Core::ToString(a_request.pairing.gemSize));
	}

	inline std::string Outcome(const Request& a_request, std::string_view a_event, std::string_view a_reason)
	{
		return std::format("{} reason={}", Event(a_request, a_event), a_reason);
	}

	inline std::string Quote(const Request& a_request, std::string_view a_event,
		std::uint32_t a_gemId, std::span<const std::uint32_t> a_enchantmentIds,
		std::optional<std::int32_t> a_gold)
	{
		std::string ids;
		for (const auto id : a_enchantmentIds) {
			if (!ids.empty()) {
				ids += ',';
			}
			ids += std::format("{:#010x}", id);
		}
		return std::format("{} gem={:#010x} ench=[{}] gold={}", Event(a_request, a_event),
			a_gemId, ids, a_gold ? std::to_string(*a_gold) : "unavailable");
	}

	inline std::string Candidate(const Request& a_request, std::uint32_t a_gemId,
		std::span<const std::uint32_t> a_enchantmentIds, std::optional<std::int32_t> a_gold,
		std::uint16_t a_charge, float a_cost, bool a_cacheHit, std::string a_names)
	{
		std::ranges::replace(a_names, '\r', ' ');
		std::ranges::replace(a_names, '\n', ' ');
		return std::format("{} charge={} cost={} cache={} candidate='{}'",
			Quote(a_request, "candidate", a_gemId, a_enchantmentIds, a_gold),
			a_charge, a_cost, a_cacheHit ? "hit" : "miss", a_names);
	}
}
