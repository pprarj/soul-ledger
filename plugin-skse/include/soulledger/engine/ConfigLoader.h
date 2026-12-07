// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#pragma once

#include "soulledger/core/Config.h"

namespace SoulLedger::Engine::ConfigLoader
{


    Core::Config Load();



    bool SaveToFile(const Core::Config& a_config);
}
