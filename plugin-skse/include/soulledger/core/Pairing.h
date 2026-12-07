// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#pragma once

#include "SoulGem.h"

#include <cstdint>

namespace SoulLedger::Core
{
	struct Pairing
	{
		// Base form used for compatibility. Unit tokens bind the concrete
		// item and gem from the scan through validation and application.
		std::uint32_t targetId = 0;

		SoulSize gemSize = SoulSize::Petty;
		bool gemFromReusable = false;

		// Not computed by this layer. See file comment above.
		int previewMagnitude = 0;
		int previewCharge = 0;
		std::uint64_t unitId = 0;
		std::uint64_t gemUnitId = 0;
	};
}
