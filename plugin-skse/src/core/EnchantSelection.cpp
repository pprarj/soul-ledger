// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
#include "soulledger/core/EnchantSelection.h"

#include <algorithm>
#include <numeric>
#include <tuple>

namespace SoulLedger::Core
{
	std::vector<EnchantOption> FilterEnchantments(std::span<const EnchantOption> a_options,
		std::span<const std::vector<std::uint32_t>> a_acceptedByItem, bool a_requireAll)
	{
		std::vector<EnchantOption> filtered;
		if (a_acceptedByItem.empty()) {
			return filtered;
		}

		for (const auto& option : a_options) {
			const auto accepts = [id = option.id](const auto& a_row) {
				return std::ranges::contains(a_row, id);
			};
			const bool compatible = a_requireAll ? std::ranges::all_of(a_acceptedByItem, accepts) :
			                                      std::ranges::any_of(a_acceptedByItem, accepts);
			if (compatible) {
				filtered.push_back(option);
			}
		}
		return filtered;
	}

	std::optional<RankedEnchantment> RankEnchantments(std::span<const EnchantOption> a_options,
		std::uint32_t a_cap, const ScoreEnchantments& a_score)
	{
		std::vector<std::size_t> ordered(a_options.size());
		std::iota(ordered.begin(), ordered.end(), std::size_t{ 0 });
		std::stable_sort(ordered.begin(), ordered.end(), [&](auto a_left, auto a_right) {
			const auto& left = a_options[a_left];
			const auto& right = a_options[a_right];
			return std::tie(left.name, left.id) < std::tie(right.name, right.id);
		});

		std::optional<RankedEnchantment> best;
		std::vector<std::size_t> selection;
		std::vector<bool> used(a_options.size());
		const std::size_t cap = std::min<std::size_t>(a_cap, a_options.size());
		selection.reserve(cap);

		const auto visit = [&](const auto& a_visit) -> bool {
			if (selection.size() == cap) {
				return true;
			}
			for (const auto index : ordered) {
				if (used[index]) {
					continue;
				}
				used[index] = true;
				selection.push_back(index);
				const auto gold = a_score(selection);
				if (!gold) {
					return false;
				}
				// Visits candidates in lexicographic name/ID order.
				if (!best || *gold > best->gold) {
					best = RankedEnchantment{ {}, *gold };
					for (const auto selected : selection) {
						best->ids.push_back(a_options[selected].id);
					}
				}
				if (!a_visit(a_visit)) {
					return false;
				}
				selection.pop_back();
				used[index] = false;
			}
			return true;
		};

		return visit(visit) ? best : std::nullopt;
	}
}
