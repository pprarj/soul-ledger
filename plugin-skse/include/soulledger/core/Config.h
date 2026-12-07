// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#pragma once

#include "AllocationPolicy.h"
#include "EnchantTarget.h"
#include "Hotkey.h"
#include "SoulGem.h"

#include <cstdint>
#include <string>
#include <vector>

namespace SoulLedger::Core
{
	struct HotkeyConfig
	{


		std::uint32_t openPanel = 0x26;
		std::uint32_t openPanelModifiers = HotkeyModifier::kNone;
		std::uint32_t confirm = 0x1C;
		std::uint32_t cancel = 0x01;
	};

	struct AllocationConfig
	{
		AllocationPolicyKind policy = AllocationPolicyKind::SmallestSufficient;


		std::vector<SoulSize> excludedSizes{ SoulSize::BlackSoulGem };
		SoulSize exactSize = SoulSize::Common;
		std::vector<SoulSize> customOrder;
		bool reserveReusable = true;
	};

	struct NamingConfig
	{
		std::string templateText = "{item} of {enchantment}";
	};

	struct QueueConfig
	{
		double delaySeconds = 0.35;
		bool pauseOnSave = true;
		bool pauseOnMenuExit = true;
	};

	struct UiConfig
	{
		Category initialCategory = Category::Weapons;
		bool groupByType = true;
		bool showPreview = true;
	};

	struct FeaturesConfig
	{


		bool reuseDynamicEnchantment = false;



		bool enableExecution = true;
	};

	struct LoggingConfig
	{
		// One of "trace" / "debug" / "info".
		std::string level = "info";
	};

	struct Config
	{
		HotkeyConfig hotkeys;
		AllocationConfig allocation;
		NamingConfig naming;
		QueueConfig queue;
		UiConfig ui;
		FeaturesConfig features;
		LoggingConfig logging;
	};

	// Clamps every field to a safe range/value and returns true if
	// everything was already safe (false means at least one field was
	// changed). Scan codes are clamped to a single byte (0-0xFF, the
	// DirectInput scan code range); delaySeconds below 0.001 is clamped up
	// to 0.001 (EnchantQueue treats non-positive intervals as invalid);
	// logging.level not in {trace, debug, info} falls back to "info".
	bool ClampToSafeRanges(Config& a_config);

	// Fase 4: seeds the panel's initial (mutable, player-editable)
	// AllocationPolicy from the TOML-loaded AllocationConfig. A plain field
	// copy - AllocationConfig and AllocationPolicy have the same shape by
	// design (AllocationConfig IS "what an AllocationPolicy looks like on
	// disk"), but they stay separate types because AllocationConfig is only
	// ever read from TOML while AllocationPolicy is also the type
	// AllocateGems (Fase 1) operates on directly.
	AllocationPolicy ToAllocationPolicy(const AllocationConfig& a_config);
}
