// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
#pragma once

#include "soulledger/ui/ListViewport.h"

namespace SoulLedger::UI::CompactLayout
{
    // Minima include each list's own padding. Table cells add their padding.
    inline unsigned Columns(float width, float items, float enchantments, float operation, float cellPaddingX, float stackedLists)
    {
        if (width >= items + enchantments + operation + 6.f * cellPaddingX) return 3;
        if (width >= stackedLists + operation + 4.f * cellPaddingX) return 2;
        return 1;
    }

    inline float ListHeight(float contentHeight, float paddingY, float frameWithSpacing, float budget)
    {
        const float minimum = ListViewportHeight(paddingY, frameWithSpacing, 0);
        return (std::min)((std::max)(minimum, std::ceil(contentHeight + 2.f * paddingY)),
            (std::max)(minimum, std::floor(budget)));
    }

    inline float FooterHeight(float actions, float queue)
    {
        return std::ceil((std::max)(0.f, actions) + (std::max)(0.f, queue));
    }

    inline float FooterTop(float cursor, float bottom, float height)
    {
        // Empty/short tables do not move the action bar up. Never move back
        // over content if the window is smaller than its complete controls.
        return (std::max)(cursor, std::floor(bottom - height));
    }
}
