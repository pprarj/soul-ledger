// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// PlayerInventory.cpp
// Soul Ledger - Engine layer

#include "soulledger/engine/PlayerInventory.h"

namespace SoulLedger::Engine::PlayerInventory
{
    void ForEachEntry(const std::function<void(RE::InventoryEntryData&)>& a_visitor)
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player) {
            spdlog::warn("PlayerInventory: PlayerCharacter singleton not available.");
            return;
        }

        // RE::TESObjectREFR::GetInventoryChanges, RE/T/TESObjectREFR.h:408.
        // PlayerCharacter inherits TESObjectREFR via Character -> Actor
        // (RE/P/PlayerCharacter.h:274-279, RE/A/Actor.h:143-150).
        auto* changes = player->GetInventoryChanges();
        if (!changes || !changes->entryList) {
            return;
        }

        // RE::InventoryChanges::entryList, RE/I/InventoryChanges.h:100 -
        // BSSimpleList<InventoryEntryData*>, iterable via ranged-for (the
        // same pattern CommonLibSSE-NG itself uses internally in
        // InventoryChanges::GetCount()).
        for (auto* entry : *changes->entryList) {
            if (entry) {
                a_visitor(*entry);
            }
        }
    }
}
