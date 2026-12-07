// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
#pragma once

#include <algorithm>
#include <cmath>

namespace SoulLedger::UI
{


    inline float ListViewportHeight(float paddingY, float frameHeightWithSpacing, float available)
    {
        const float minimum = std::ceil(2.f * paddingY + frameHeightWithSpacing);
        return (std::max)(minimum, available);
    }
}
