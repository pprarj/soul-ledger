// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#pragma once

#include "soulledger/core/SoulGem.h"

#include <vector>

namespace RE
{
    class TESSoulGem;
}

namespace SoulLedger::Engine::SoulGemModule
{
    // One entry per distinct (soul size, reusable-flag) stack found in the
    // player's inventory - may contain several entries of the same size if
    // it comes from more than one physical stack; Core::AllocateGems (Fase
    // 1) already sums quantity across entries sharing a size, so callers
    // never need to merge these themselves.
    std::vector<Core::SoulGemStock> ScanSoulGemStock();



    bool IsReusableSoulGem(const RE::TESSoulGem& a_gem);
}
