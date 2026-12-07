// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#pragma once

#include "soulledger/core/AllocationPolicy.h"
#include "soulledger/core/EnchantOption.h"
#include "soulledger/core/EnchantTarget.h"
#include "soulledger/core/Grouping.h"
#include "soulledger/core/Queue.h"
#include "soulledger/core/SoulGem.h"
#include "soulledger/engine/EnchantExecutor.h"

#include <array>
#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

namespace SoulLedger::Engine
{
	struct PanelState
	{
		// --- Scan cache (Engine::InventoryModule/EnchantmentModule/SoulGemModule) ---

		// All eligible rows across every category, from InventoryModule -
		// filtered/grouped per-category on demand (see PanelModule.cpp),
		// same source both the item list and "select all of type" use.
		std::vector<Core::RawEnchantableItem> rawItems;

		// Known enchantments are scanned once and filtered when the target
		// selection or the available items change.
		std::vector<Core::EnchantOption> weaponEnchantments;
		std::vector<Core::EnchantOption> apparelEnchantments;
		std::vector<Core::EnchantOption> compatibleEnchantments;
		bool enchantmentFilterDirty = true;
		bool enchantmentsRemoved = false;

		std::vector<Core::SoulGemStock> soulGemStock;

		bool hasScanned = false;




		Core::Category activeCategory = Core::Category::Weapons;



		std::vector<std::uint32_t> selectedTargetIds;



		std::vector<std::uint32_t> selectedEnchantmentIds;

		// Mutable copy the player edits via the panel's policy controls,
		// seeded from AppConfig::Get().allocation (Core::ToAllocationPolicy)
		// on first Rescan().
		Core::AllocationPolicy policy;

		// ImGuiMCP::InputText needs a fixed writable buffer, not std::string
		// directly. Seeded from AppConfig::Get().naming.templateText.
		std::array<char, 256> nameTemplateBuffer{};



		std::string lastActionMessage;



		Core::EnchantQueue queue;

		// True from the moment Start enqueues a real batch until the player
		// dismisses a fully-drained/cancelled queue (see PanelModule.cpp
		// RenderQueueProgress) - distinct from queue.IsEmpty() so a drained
		// queue's final Done/Failed rows stay visible until dismissed.
		bool queueActive = false;

		EnchantExecutor::BatchContext runningBatch;



		bool queueDrainedLogged = false;



		int nextSequenceIndex = 1;



		std::chrono::steady_clock::time_point lastQueueTick{};
		bool queueTickInitialized = false;

		[[nodiscard]] bool IsSelected(std::uint32_t a_targetId) const;
		void ToggleSelected(std::uint32_t a_targetId);
		void ClearTargetSelection();
		void SetCategory(Core::Category a_category);

		[[nodiscard]] bool IsEnchantmentSelected(std::uint32_t a_effectSettingId) const;


		void ToggleEnchantment(std::uint32_t a_effectSettingId, std::uint32_t a_cap);

		[[nodiscard]] const std::vector<Core::EnchantOption>& KnownEnchantmentsForActiveCategory() const;
	};
}
