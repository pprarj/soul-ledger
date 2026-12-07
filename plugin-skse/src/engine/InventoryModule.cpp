// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// InventoryModule.cpp
// Soul Ledger - Engine layer

#include "soulledger/engine/InventoryModule.h"

#include "soulledger/engine/HotkeyModule.h"

namespace SoulLedger::Engine::InventoryModule
{
    namespace
    {
        using EnchantConstructMenu = RE::CraftingSubMenus::EnchantConstructMenu;



        Core::Category CategoryForArmor(RE::TESObjectARMO* a_armor)
        {
            if (a_armor->IsHelmet()) {
                return Core::Category::Head;
            }
            if (a_armor->IsGauntlets()) {
                return Core::Category::Hands;
            }
            if (a_armor->IsBoots()) {
                return Core::Category::Feet;
            }
            if (a_armor->IsShield()) {
                return Core::Category::Shield;
            }
            if (a_armor->IsAccessory()) {
                return Core::Category::Accessories;
            }
            if (a_armor->IsChestpiece()) {
                return Core::Category::Chest;
            }


            return Core::Category::Other;
        }
    }

    std::vector<Core::RawEnchantableItem> ScanEnchantableItems()
    {
        std::vector<Core::RawEnchantableItem> result;



        auto* menu = HotkeyModule::GetOpenEnchantConstructMenu();
        if (!menu) {
            spdlog::warn("InventoryModule: Arcane Enchanter is not open - cannot scan enchantable items.");
            return result;
        }

        for (auto& entryPtr : menu->listEntries) {
            auto* raw = entryPtr.get();
            if (!raw) {
                continue;
            }

            const bool isWeaponEntry = raw->filterFlag.any(EnchantConstructMenu::FilterFlag::EnchantWeapon);
            const bool isArmorEntry = raw->filterFlag.any(EnchantConstructMenu::FilterFlag::EnchantArmor);
            if (!isWeaponEntry && !isArmorEntry) {
                continue;
            }

            auto* itemEntry = skyrim_cast<EnchantConstructMenu::ItemChangeEntry*>(raw);
            if (!itemEntry || !itemEntry->data || !itemEntry->data->object) {
                spdlog::trace("InventoryModule: skip - EnchantWeapon/EnchantArmor entry with no usable "
                               "ItemChangeEntry/InventoryEntryData/object.");
                continue;
            }

            auto& entryData = *itemEntry->data;
            auto* object = entryData.object;
            // Menu entries may retain expired EXDL addresses after a craft.
            // UnitInventory resolves display text only from current lists.
            const char* name = object->GetName();

            Core::RawEnchantableItem item;

            if (isWeaponEntry) {
                item.category = Core::Category::Weapons;
            } else {
                auto* armor = object->As<RE::TESObjectARMO>();
                if (!armor) {
                    spdlog::trace("InventoryModule: skip '{}' - EnchantArmor entry but As<TESObjectARMO>() null.",
                        name);
                    continue;
                }
                item.category = CategoryForArmor(armor);
            }

            if (entryData.countDelta <= 0) {
                spdlog::trace("InventoryModule: skip '{}' - countDelta={} (<= 0).", name, entryData.countDelta);
                continue;
            }

            item.baseId = object->GetFormID();
            item.displayName = name;
            item.count = static_cast<std::uint32_t>(entryData.countDelta);

            result.push_back(std::move(item));

            spdlog::trace("InventoryModule: eligible item baseId={:#08x} category={} name='{}' count={}",
                item.baseId, Core::ToString(item.category), item.displayName, item.count);
        }

        spdlog::debug("InventoryModule: {} enchantable item row(s) found.", result.size());

        return result;
    }
}
