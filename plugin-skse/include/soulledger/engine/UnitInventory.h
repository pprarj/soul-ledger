// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
#pragma once

#include "soulledger/core/InventoryUnits.h"
#include "soulledger/core/Grouping.h"
#include "soulledger/core/Preview.h"
#include "soulledger/core/NameSeed.h"

namespace SoulLedger::Engine::UnitInventory
{
    struct Scan
    {
        std::vector<Core::RawEnchantableItem> items;
        std::vector<Core::SoulGemStock> gems;
        std::string message;
    };

    struct Resolved
    {
        RE::TESBoundObject* object = nullptr;
        RE::ExtraDataList* extra = nullptr;
        Core::InventoryUnit unit;
        Core::InventoryGroup group;
        std::string name;
        std::int32_t baseGold = 0;
        float health = 1.0f;
        std::string preservedState;
        std::string nameSeed;
        bool canOverrideName = true;
        std::string baseName;
        std::optional<Core::TextNameData> nameMetadata;
    };

    // Capture/Resolve/Commit run inside a UI task. Bind only reads value data.
    Scan Capture(const std::vector<Core::RawEnchantableItem>& a_menuItems);
    void Invalidate();
    void Bind(Core::PreviewResult& a_preview);
    std::optional<Resolved> Resolve(std::uint64_t a_token);
    bool Commit(std::uint64_t a_token, bool a_removed, RE::ExtraDataList* a_result = nullptr);
    bool GemMatches(std::uint64_t a_token, Core::SoulSize a_size);
    bool ResultMatches(const Resolved& a_before, RE::ExtraDataList* a_result);
    std::optional<std::int32_t> Value(RE::TESBoundObject& a_object, RE::ExtraDataList* a_extra);
}
