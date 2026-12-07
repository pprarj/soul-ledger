// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// AppConfig.cpp
// Soul Ledger - Engine layer

#include "soulledger/engine/AppConfig.h"

#include "soulledger/engine/ConfigLoader.h"

namespace SoulLedger::Engine::AppConfig
{
    namespace
    {
        Core::Config g_config;
    }

    void Load() { g_config = ConfigLoader::Load(); }

    const Core::Config& Get() { return g_config; }

    Core::Config& GetMutable() { return g_config; }

    bool SaveToFile() { return ConfigLoader::SaveToFile(g_config); }
}
