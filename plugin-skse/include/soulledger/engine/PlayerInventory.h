// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// PlayerInventory.h
// Soul Ledger - Engine layer (CommonLibSSE adapter).
//
// Shared inventory-walk helper for InventoryModule/EnchantmentModule/
// SoulGemModule (Fase 3) - all three need the same traversal of the
// player's inventory (RE::PlayerCharacter::GetInventoryChanges(),
// RE/T/TESObjectREFR.h:408, entryList member at RE/I/InventoryChanges.h:100),
// so it lives once here instead of being duplicated three times.

#pragma once

#include <functional>

namespace RE
{
    class InventoryEntryData;
}

namespace SoulLedger::Engine::PlayerInventory
{


    void ForEachEntry(const std::function<void(RE::InventoryEntryData&)>& a_visitor);
}
