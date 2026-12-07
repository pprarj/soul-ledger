// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// ConfigLoader.cpp
// Soul Ledger - Engine layer

#include "soulledger/engine/ConfigLoader.h"

#include "soulledger/core/ConfigLoader.h"

#include <fstream>
#include <sstream>

namespace SoulLedger::Engine::ConfigLoader
{
    namespace
    {


        constexpr auto kConfigPath = "Data/SKSE/Plugins/SoulLedger.toml";

        std::string ReadFileOrEmpty(const char* a_path)
        {
            std::ifstream file(a_path, std::ios::binary);
            if (!file) {
                return {};
            }
            std::ostringstream buffer;
            buffer << file.rdbuf();
            return buffer.str();
        }
    }

    Core::Config Load()
    {
        const auto text = ReadFileOrEmpty(kConfigPath);
        if (text.empty()) {
            spdlog::warn("ConfigLoader: '{}' not found or empty - using built-in defaults.", kConfigPath);
        }

        auto result = Core::LoadConfigFromToml(text);
        for (const auto& warning : result.warnings) {
            spdlog::warn("ConfigLoader: {}", warning);
        }

        return result.config;
    }

    bool SaveToFile(const Core::Config& a_config)
    {


        const auto existing = ReadFileOrEmpty(kConfigPath);
        const auto text = Core::SerializeConfigPreservingComments(a_config, existing);

        std::ofstream file(kConfigPath, std::ios::trunc | std::ios::binary);
        if (!file) {
            spdlog::error("ConfigLoader::SaveToFile: could not open '{}' for writing.", kConfigPath);
            return false;
        }

        file << text;
        return true;
    }
}
