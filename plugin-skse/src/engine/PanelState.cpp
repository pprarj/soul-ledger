// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// PanelState.cpp
// Soul Ledger - Engine layer.

#include "soulledger/engine/PanelState.h"

#include <algorithm>

namespace SoulLedger::Engine
{
	bool PanelState::IsSelected(std::uint32_t a_targetId) const
	{
		return std::find(selectedTargetIds.begin(), selectedTargetIds.end(), a_targetId) !=
		       selectedTargetIds.end();
	}

	void PanelState::ToggleSelected(std::uint32_t a_targetId)
	{
		const auto it = std::find(selectedTargetIds.begin(), selectedTargetIds.end(), a_targetId);
		if (it != selectedTargetIds.end()) {
			selectedTargetIds.erase(it);
		} else {
			selectedTargetIds.push_back(a_targetId);
		}
		enchantmentFilterDirty = true;
	}

	void PanelState::ClearTargetSelection()
	{
		if (!selectedTargetIds.empty()) {
			selectedTargetIds.clear();
			enchantmentFilterDirty = true;
		}
	}

	void PanelState::SetCategory(Core::Category a_category)
	{
		if (a_category == activeCategory) {
			return;
		}
		activeCategory = a_category;


		selectedTargetIds.clear();
		selectedEnchantmentIds.clear();
		enchantmentFilterDirty = true;
	}

	bool PanelState::IsEnchantmentSelected(std::uint32_t a_effectSettingId) const
	{
		return std::find(selectedEnchantmentIds.begin(), selectedEnchantmentIds.end(), a_effectSettingId) !=
		       selectedEnchantmentIds.end();
	}

	void PanelState::ToggleEnchantment(std::uint32_t a_effectSettingId, std::uint32_t a_cap)
	{
		const auto it = std::find(selectedEnchantmentIds.begin(), selectedEnchantmentIds.end(), a_effectSettingId);
		if (it != selectedEnchantmentIds.end()) {
			selectedEnchantmentIds.erase(it);
			return;
		}

		const std::uint32_t cap = a_cap == 0 ? 1 : a_cap;
		while (selectedEnchantmentIds.size() >= cap) {
			selectedEnchantmentIds.erase(selectedEnchantmentIds.begin());
		}
		selectedEnchantmentIds.push_back(a_effectSettingId);
	}

	const std::vector<Core::EnchantOption>& PanelState::KnownEnchantmentsForActiveCategory() const
	{
		return activeCategory == Core::Category::Weapons ? weaponEnchantments : apparelEnchantments;
	}
}
