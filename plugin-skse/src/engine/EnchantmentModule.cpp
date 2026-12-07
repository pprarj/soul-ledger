// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// EnchantmentModule.cpp
// Soul Ledger - Engine layer

#include "soulledger/engine/EnchantmentModule.h"

#include "soulledger/core/EnchantSelection.h"
#include "soulledger/engine/HotkeyModule.h"

namespace SoulLedger::Engine::EnchantmentModule
{
    namespace
    {
        using EnchantConstructMenu = RE::CraftingSubMenus::EnchantConstructMenu;
    }

    std::vector<Core::EnchantOption> ListKnownEnchantments(Core::Category a_category)
    {
        std::vector<Core::EnchantOption> result;



        auto* menu = HotkeyModule::GetOpenEnchantConstructMenu();
        if (!menu) {
            spdlog::warn("EnchantmentModule: Arcane Enchanter is not open - cannot read known enchantments.");
            return result;
        }

        const bool wantWeapon = (a_category == Core::Category::Weapons);
        const auto wantedFlag =
            wantWeapon ? EnchantConstructMenu::FilterFlag::EffectWeapon : EnchantConstructMenu::FilterFlag::EffectArmor;



        for (auto& entryPtr : menu->listEntries) {
            auto* raw = entryPtr.get();
            if (!raw || !raw->filterFlag.any(wantedFlag)) {
                continue;
            }

            auto* entry = skyrim_cast<EnchantConstructMenu::EnchantmentEntry*>(raw);
            if (!entry || !entry->data || entry->data->effects.empty() ||
                !entry->data->effects[0] || !entry->data->effects[0]->baseEffect) {
                continue;
            }

            Core::EnchantOption option;
            // Distinct enchantments can share an EffectSetting. Keep the
            // record that supplies the exact effects and slot restrictions.
            option.id = entry->data->GetFormID();
            // CategoryListEntry::GetName() (virtual, EnchantConstructMenu.h)
            // dispatches into the game's own implementation - the exact text
            // the vanilla menu itself would show for this entry, correct
            // even for a multi-effect combo where no single EffectSetting's
            // own name would be accurate.
            option.name = entry->GetName();
            option.type = wantWeapon ? Core::OptionType::Weapon : Core::OptionType::Armor;
            result.push_back(std::move(option));
        }

        spdlog::debug("EnchantmentModule: {} known enchantment(s) for category '{}'.",
            result.size(), Core::ToString(a_category));

        return result;
    }

    bool IsCompatible(const RE::TESForm& a_item, const RE::EnchantmentItem& a_enchantment,
        Core::OptionType a_type)
    {
        if (a_type == Core::OptionType::Weapon) {
            return a_item.Is(RE::FormType::Weapon);
        }

        const auto* armor = a_item.As<RE::TESObjectARMO>();
        const auto* restrictions = a_enchantment.data.wornRestrictions;
        if (!armor || !restrictions) {
            return false;
        }

        // ASSUMPTION: earlier runtimes use the same predicate observed in
        // 1.7.104. The list can match an explicit keyword or the default.
        bool matches = false;
        armor->ForEachKeyword([&](const RE::BGSKeyword* a_keyword) {
            matches = restrictions->HasForm(a_keyword);
            return matches ? RE::BSContainer::ForEachResult::kStop : RE::BSContainer::ForEachResult::kContinue;
        });
        return matches || restrictions->HasForm(armor->GetDefaultKeyword());
    }

    std::vector<Core::EnchantOption> ListCompatibleEnchantments(std::span<const Core::EnchantOption> a_options,
        std::span<const std::uint32_t> a_targetIds, bool a_requireAll)
    {
        std::vector<std::vector<std::uint32_t>> acceptedByItem(a_targetIds.size());
        std::vector<const RE::TESForm*> items;
        items.reserve(a_targetIds.size());
        for (const auto id : a_targetIds) {
            items.push_back(RE::TESForm::LookupByID(id));
        }

        for (const auto& option : a_options) {
            const auto* enchantment = RE::TESForm::LookupByID<RE::EnchantmentItem>(option.id);
            if (!enchantment) {
                continue;
            }
            for (std::size_t i = 0; i < items.size(); ++i) {
                if (items[i] && IsCompatible(*items[i], *enchantment, option.type)) {
                    acceptedByItem[i].push_back(option.id);
                }
            }
        }
        return Core::FilterEnchantments(a_options, acceptedByItem, a_requireAll);
    }

    std::uint32_t MaxEnchantmentsAllowed()
    {
        auto* menu = HotkeyModule::GetOpenEnchantConstructMenu();
        if (!menu) {
            return 1;
        }



        const std::uint32_t raw = menu->selected.numEnchantmentsAllowed;
        return raw <= 1 ? 1 : raw;
    }
}
