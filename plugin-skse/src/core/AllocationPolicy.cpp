// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// AllocationPolicy.cpp
// Soul Ledger - Core layer (pure logic).

#include "soulledger/core/AllocationPolicy.h"

#include <array>

namespace SoulLedger::Core
{
	namespace
	{
		std::size_t Idx(SoulSize a_size) { return static_cast<std::size_t>(a_size); }
	}

	std::optional<AllocationPolicyKind> ParseAllocationPolicyKind(const std::string& a_text)
	{
		if (a_text == "smallest_sufficient") {
			return AllocationPolicyKind::SmallestSufficient;
		}
		if (a_text == "largest_first") {
			return AllocationPolicyKind::LargestFirst;
		}
		if (a_text == "exact_size") {
			return AllocationPolicyKind::ExactSize;
		}
		if (a_text == "custom") {
			return AllocationPolicyKind::Custom;
		}
		return std::nullopt;
	}

	const char* ToString(AllocationPolicyKind a_kind)
	{
		switch (a_kind) {
		case AllocationPolicyKind::SmallestSufficient:
			return "smallest_sufficient";
		case AllocationPolicyKind::LargestFirst:
			return "largest_first";
		case AllocationPolicyKind::ExactSize:
			return "exact_size";
		case AllocationPolicyKind::Custom:
			return "custom";
		}
		return "unknown";
	}

	namespace
	{
		struct Pool
		{
			std::array<std::uint32_t, kSoulSizeCount> finite{};
			std::array<bool, kSoulSizeCount> infinite{};
			std::array<bool, kSoulSizeCount> excluded{};

			bool Available(std::size_t a_idx) const
			{
				return !excluded[a_idx] && (finite[a_idx] > 0 || infinite[a_idx]);
			}

			GemAllocation Draw(std::size_t a_itemIndex, std::size_t a_idx)
			{
				GemAllocation allocation;
				allocation.itemIndex = a_itemIndex;
				allocation.size = static_cast<SoulSize>(a_idx);

				if (finite[a_idx] > 0) {
					--finite[a_idx];
					allocation.fromReusable = false;
				} else {
					// Only infinite (reusable) stock left for this size.
					allocation.fromReusable = true;
				}

				return allocation;
			}
		};

		Pool BuildPool(const std::vector<SoulGemStock>& a_stock, const AllocationPolicy& a_policy)
		{
			Pool pool;

			for (const auto& entry : a_stock) {
				const std::size_t idx = Idx(entry.size);
				if (entry.reusable) {
					if (!a_policy.reserveReusable) {
						pool.infinite[idx] = true;
					}
				} else {
					pool.finite[idx] += entry.quantity;
				}
			}

			for (const SoulSize excludedSize : a_policy.excludedSizes) {
				pool.excluded[Idx(excludedSize)] = true;
			}

			return pool;
		}

		// Returns the size index to draw from for this item, or nullopt if
		// nothing is available under this policy.
		std::optional<std::size_t> ChooseSize(const Pool& a_pool, const AllocationPolicy& a_policy)
		{
			switch (a_policy.kind) {
			case AllocationPolicyKind::SmallestSufficient:
				for (std::size_t idx = 0; idx < kSoulSizeCount; ++idx) {
					if (a_pool.Available(idx)) {
						return idx;
					}
				}
				return std::nullopt;

			case AllocationPolicyKind::LargestFirst:
				for (std::size_t i = 0; i < kSoulSizeCount; ++i) {
					const std::size_t idx = kSoulSizeCount - 1 - i;
					if (a_pool.Available(idx)) {
						return idx;
					}
				}
				return std::nullopt;

			case AllocationPolicyKind::ExactSize: {
				const std::size_t idx = Idx(a_policy.exactSize);
				if (a_pool.Available(idx)) {
					return idx;
				}
				return std::nullopt;
			}

			case AllocationPolicyKind::Custom:
				for (const SoulSize size : a_policy.customOrder) {
					const std::size_t idx = Idx(size);
					if (a_pool.Available(idx)) {
						return idx;
					}
				}
				return std::nullopt;
			}

			return std::nullopt;
		}
	}

	AllocationResult AllocateGems(std::size_t a_itemCount,
		std::vector<SoulGemStock> a_stock,
		const AllocationPolicy& a_policy)
	{
		AllocationResult result;

		Pool pool = BuildPool(a_stock, a_policy);

		for (std::size_t itemIndex = 0; itemIndex < a_itemCount; ++itemIndex) {
			const std::optional<std::size_t> chosen = ChooseSize(pool, a_policy);
			if (!chosen) {
				++result.unallocatedCount;
				continue;
			}

			result.allocated.push_back(pool.Draw(itemIndex, *chosen));
		}

		for (std::size_t idx = 0; idx < kSoulSizeCount; ++idx) {
			if (pool.finite[idx] > 0) {
				result.remaining[static_cast<SoulSize>(idx)] = pool.finite[idx];
			}
		}

		return result;
	}
}
