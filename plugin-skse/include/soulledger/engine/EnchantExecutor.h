// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#pragma once

#include "soulledger/core/EnchantSelection.h"
#include "soulledger/core/Pairing.h"
#include "soulledger/engine/BestEnchantmentLog.h"

#include <cstdint>
#include <string>
#include <vector>

namespace SoulLedger::Engine::EnchantExecutor
{
	// Everything about the running batch that does not vary per item.
	// Built once before the queue starts (Engine::PanelModule).
	//
	// The exact EnchantmentItem FormIDs selected for the batch, in the
	// player's selection order. The live menu determines the cap.
	struct BatchContext
	{
		std::vector<std::uint32_t> enchantmentIds;
		// Combined display name when enchantmentIds.size() > 1, e.g.
		// "Fiery Weapon + Absorb Health" (Engine::PanelModule joins with
		// " + "). Same as the single enchantment's name otherwise.
		std::string enchantmentName;



		std::string nameTemplate;
	};



	bool Validate(const Core::Pairing& a_pairing, const BatchContext& a_batch);

	struct BestSelection
	{
		std::uint32_t gemId;
		Core::RankedEnchantment ranked;
	};

	// Read the live item, gem and compatible ENCHs used by the queue.
	std::optional<BestSelection> SelectBest(
		const BestEnchantmentLog::Request& a_request, std::span<const Core::EnchantOption> a_options);



	bool Apply(const Core::Pairing& a_pairing, const BatchContext& a_batch, int a_sequenceIndex);
}
