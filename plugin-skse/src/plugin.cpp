// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#include "soulledger/engine/AppConfig.h"
#include "soulledger/engine/HotkeyModule.h"
#include "soulledger/engine/Log.h"
#include "soulledger/engine/PanelModule.h"
#include "Version.h"

namespace
{
    void OnMessage(SKSE::MessagingInterface::Message* a_msg)
    {
        if (!a_msg) {
            return;
        }

        if (a_msg->type == SKSE::MessagingInterface::kDataLoaded) {
            // PanelModule registers the window SKSEMenuFramework will call
            // back into every frame; HotkeyModule's listener is what
            // toggles it (Engine::PanelModule::Toggle(), Fase 4). Order
            // between the two does not matter - SKSEMenuFramework itself
            // stays passive until the player presses the hotkey.
            SoulLedger::Engine::PanelModule::OnDataLoaded();
            SoulLedger::Engine::HotkeyModule::OnDataLoaded();
        } else if (a_msg->type == SKSE::MessagingInterface::kPreLoadGame) {
            SoulLedger::Engine::PanelModule::ResetForLoad();
        } else if (a_msg->type == SKSE::MessagingInterface::kPostLoadGame ||
                   a_msg->type == SKSE::MessagingInterface::kNewGame) {
            SoulLedger::Engine::PanelModule::ResetForLoad();
            SoulLedger::Engine::PanelModule::CompleteLoad();
        } else if (a_msg->type == SKSE::MessagingInterface::kSaveGame) {


            if (SoulLedger::Engine::AppConfig::Get().queue.pauseOnSave) {
                SoulLedger::Engine::PanelModule::PauseQueueForSave();
            }
        }
    }
}



SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
    if (!SoulLedger::Engine::Log::Init()) {
        SKSE::stl::report_and_fail("SKSE log directory not provided.");
    }

    // a_log = false: with the default (true), CommonLibSSE-NG builds its own
    // logger on top of the one Log::Init() just configured - it truncates the
    // file, replaces the pattern, and drops trace to info in release builds.
    // Confirmed in src/SKSE/API.cpp:97-100 and src/SKSE/Logger.cpp:126-151 of
    // v6.7.1. Do not drop the second argument. Campaign
    // 2026-09-04-skse-init-preserva-o-logger-do-plugin.
    SKSE::Init(a_skse, false);



    SoulLedger::Engine::AppConfig::Load();
    SoulLedger::Engine::Log::ApplyConfiguredLevel(SoulLedger::Engine::AppConfig::Get().logging.level);

    spdlog::info("{} v{} loaded successfully.", SoulLedger::Version::kProjectName, SoulLedger::Version::kString);



    spdlog::info(
        "SoulLedger config: enable_execution={} reuse_dynamic_enchantment={} log_level='{}'",
        SoulLedger::Engine::AppConfig::Get().features.enableExecution,
        SoulLedger::Engine::AppConfig::Get().features.reuseDynamicEnchantment,
        SoulLedger::Engine::AppConfig::Get().logging.level);

    if (!SKSE::GetMessagingInterface()->RegisterListener(OnMessage)) {
        spdlog::error("Failed to register the SKSE message listener - the hotkey will not be available.");
        return false;
    }

    return true;
}
