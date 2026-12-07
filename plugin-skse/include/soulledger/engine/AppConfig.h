// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#pragma once

#include "soulledger/core/Config.h"

namespace SoulLedger::Engine::AppConfig
{


    void Load();

    const Core::Config& Get();



    Core::Config& GetMutable();



    bool SaveToFile();
}
