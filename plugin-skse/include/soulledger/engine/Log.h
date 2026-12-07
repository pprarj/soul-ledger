// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// Log.h
// Soul Ledger - Engine layer (CommonLibSSE adapter).
//
// Owns the plugin's spdlog setup. Every module logs the same way, to the
// same file, without knowing the details.
//
// Log file: Documents/My Games/Skyrim Special Edition/SKSE/SoulLedger.log
//
// Usage from any engine/plugin module (spdlog is pulled in by PCH.h):
//     spdlog::info("something happened: {}", value);

#pragma once

#include <string>

namespace SoulLedger::Engine::Log
{
    // Initializes the plugin log file and installs it as the default
    // logger. Must be called once, first thing in SKSEPluginLoad, before
    // any spdlog:: call. Returns false if the SKSE log directory could not
    // be resolved.
    bool Init();



    void ApplyConfiguredLevel(const std::string& a_level);
}
