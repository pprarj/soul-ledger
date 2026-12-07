// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// Config.cpp
// Soul Ledger - Core layer (pure logic).

#include "soulledger/core/Config.h"

namespace SoulLedger::Core
{
	bool ClampToSafeRanges(Config& a_config)
	{
		bool unchanged = true;

		auto clampScanCode = [&unchanged](std::uint32_t& a_code) {
			if (a_code > 0xFF) {
				a_code = 0xFF;
				unchanged = false;
			}
		};
		clampScanCode(a_config.hotkeys.openPanel);
		clampScanCode(a_config.hotkeys.confirm);
		clampScanCode(a_config.hotkeys.cancel);

		if (a_config.hotkeys.openPanelModifiers & ~HotkeyModifier::kAll) {
			a_config.hotkeys.openPanelModifiers &= HotkeyModifier::kAll;
			unchanged = false;
		}

		if (a_config.queue.delaySeconds < 0.001) {
			a_config.queue.delaySeconds = 0.001;
			unchanged = false;
		}

		if (a_config.logging.level != "trace" &&
			a_config.logging.level != "debug" &&
			a_config.logging.level != "info") {
			a_config.logging.level = "info";
			unchanged = false;
		}

		return unchanged;
	}

	AllocationPolicy ToAllocationPolicy(const AllocationConfig& a_config)
	{
		AllocationPolicy policy;
		policy.kind = a_config.policy;
		policy.excludedSizes = a_config.excludedSizes;
		policy.reserveReusable = a_config.reserveReusable;
		policy.exactSize = a_config.exactSize;
		policy.customOrder = a_config.customOrder;
		return policy;
	}
}
