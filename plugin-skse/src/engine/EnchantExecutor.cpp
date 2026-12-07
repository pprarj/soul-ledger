// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// EnchantExecutor.cpp
// Soul Ledger - Engine layer.

#include "soulledger/engine/EnchantExecutor.h"

#include "soulledger/engine/EnchantValue.h"
#include "soulledger/engine/UnitInventory.h"
#include "soulledger/engine/EnchantmentModule.h"
#include "soulledger/engine/HotkeyModule.h"
#include "soulledger/engine/NameLog.h"

#include "soulledger/core/NameTemplate.h"

#include <utility>

namespace SoulLedger::Engine::EnchantExecutor
{
	namespace
	{
		using EnchantConstructMenu = RE::CraftingSubMenus::EnchantConstructMenu;

		// Inverse of Engine::SoulGemModule's ToSoulSize() (SoulGemModule.cpp) -
		// RE::SOUL_LEVEL, RE/S/SoulLevels.h: kNone=0, kPetty=1, kLesser=2,
		// kCommon=3, kGreater=4, kGrand=5.
		RE::SOUL_LEVEL ToSoulLevel(Core::SoulSize a_size)
		{
			switch (a_size) {
			case Core::SoulSize::Petty:
				return RE::SOUL_LEVEL::kPetty;
			case Core::SoulSize::Lesser:
				return RE::SOUL_LEVEL::kLesser;
			case Core::SoulSize::Common:
				return RE::SOUL_LEVEL::kCommon;
			case Core::SoulSize::Greater:
				return RE::SOUL_LEVEL::kGreater;
			case Core::SoulSize::Grand:
				return RE::SOUL_LEVEL::kGrand;
			case Core::SoulSize::BlackSoulGem:


				return RE::SOUL_LEVEL::kGrand;
			}
			return RE::SOUL_LEVEL::kNone;
		}



		float SoulGemRatio(RE::SOUL_LEVEL a_level)
		{
			return static_cast<float>(std::to_underlying(a_level)) / static_cast<float>(std::to_underlying(RE::SOUL_LEVEL::kGrand));
		}



		EnchantConstructMenu::ItemChangeEntry* FindItemEntry(EnchantConstructMenu& a_menu, std::uint32_t a_baseFormId)
		{
			for (auto& entryPtr : a_menu.listEntries) {
				auto* raw = entryPtr.get();
				if (!raw) {
					continue;
				}
				if (!raw->filterFlag.any(
						EnchantConstructMenu::FilterFlag::EnchantWeapon, EnchantConstructMenu::FilterFlag::EnchantArmor)) {
					continue;
				}
				auto* item = skyrim_cast<EnchantConstructMenu::ItemChangeEntry*>(raw);
				if (!item || !item->data || !item->data->object) {
					continue;
				}
				if (item->data->object->GetFormID() != a_baseFormId) {
					continue;
				}


				return item;
			}
			return nullptr;
		}



		EnchantConstructMenu::EnchantmentEntry* FindEnchantmentEntry(
			EnchantConstructMenu& a_menu, std::uint32_t a_enchantmentId, const RE::TESForm& a_item)
		{
			for (auto& entryPtr : a_menu.listEntries) {
				auto* raw = entryPtr.get();
				if (!raw) {
					continue;
				}
				if (!raw->filterFlag.any(
						EnchantConstructMenu::FilterFlag::EffectWeapon, EnchantConstructMenu::FilterFlag::EffectArmor)) {
					continue;
				}
				auto* entry = skyrim_cast<EnchantConstructMenu::EnchantmentEntry*>(raw);
				if (!entry || !entry->data || entry->data->GetFormID() != a_enchantmentId) {
					continue;
				}
				const auto type = raw->filterFlag.any(EnchantConstructMenu::FilterFlag::EffectArmor) ?
				                      Core::OptionType::Armor : Core::OptionType::Weapon;
				if (EnchantmentModule::IsCompatible(a_item, *entry->data, type)) {
					return entry;
				}
			}
			return nullptr;
		}
	}

	std::optional<BestSelection> SelectBest(
		const BestEnchantmentLog::Request& a_request, std::span<const Core::EnchantOption> a_options)
	{
		const auto& pairing = a_request.pairing;
		auto* menu = HotkeyModule::GetOpenEnchantConstructMenu();
		if (!menu || !EnchantValue::IsSupportedRuntime() || pairing.gemFromReusable) {
			return std::nullopt;
		}
		const auto item = UnitInventory::Resolve(pairing.unitId);
		if (!item || item->object->GetFormID() != pairing.targetId) {
			return std::nullopt;
		}
        const auto gem = UnitInventory::Resolve(pairing.gemUnitId);
        if (!gem || !UnitInventory::GemMatches(pairing.gemUnitId, pairing.gemSize)) {
            return std::nullopt;
        }
        const auto gemId = gem->object->GetFormID();
        spdlog::debug("Best Enchantment: request={} event=unit unit={} gem_unit={} item={:#010x} gem={:#010x} base_gold={} health={}",
            a_request.id, pairing.unitId, pairing.gemUnitId, pairing.targetId, gemId, item->baseGold, item->health);


		std::vector<Core::EnchantOption> options;
		std::vector<RE::EnchantmentItem*> enchantments;
		for (const auto& option : a_options) {
			if (std::ranges::contains(options, option.id, &Core::EnchantOption::id)) {
				continue;
			}
			const auto* entry = FindEnchantmentEntry(*menu, option.id, *item->object);
			if (!entry) {
				return std::nullopt;
			}
			options.push_back(option);
			enchantments.push_back(entry->data);
		}
		auto best = EnchantValue::SelectBest(*item->object, ToSoulLevel(pairing.gemSize),
			options, enchantments, EnchantmentModule::MaxEnchantmentsAllowed(), a_request, gemId, item->baseGold);
		if (!best) {
			return std::nullopt;
		}
		return BestSelection{ gemId, std::move(*best) };
	}

    bool Validate(const Core::Pairing& a_pairing, const BatchContext& a_batch)
    {
        auto* menu = HotkeyModule::GetOpenEnchantConstructMenu();
        const auto item = UnitInventory::Resolve(a_pairing.unitId);
        const auto gem = UnitInventory::Resolve(a_pairing.gemUnitId);
        if (!menu || !item || !gem || a_pairing.gemFromReusable ||
            item->object->GetFormID() != a_pairing.targetId ||
            !UnitInventory::GemMatches(a_pairing.gemUnitId, a_pairing.gemSize) ||
            a_batch.enchantmentIds.empty() || a_batch.enchantmentIds.size() > menu->selected.numEnchantmentsAllowed) {
            spdlog::warn("EnchantExecutor: validation rejected unit={} gem_unit={} - refresh required.",
                a_pairing.unitId, a_pairing.gemUnitId);
            return false;
        }
        return std::ranges::all_of(a_batch.enchantmentIds, [&](auto id) {
            return FindEnchantmentEntry(*menu, id, *item->object) != nullptr;
        });
    }

	bool Apply(const Core::Pairing& a_pairing, const BatchContext& a_batch, int a_sequenceIndex)
	{
		auto* menu = HotkeyModule::GetOpenEnchantConstructMenu();
		if (!menu) {
			spdlog::error("EnchantExecutor: apply aborted - Arcane Enchanter closed before this item ran.");
			return false;
		}

        if (!Validate(a_pairing, a_batch)) {
            return false;
        }
        const auto unit = UnitInventory::Resolve(a_pairing.unitId);
        const auto gemUnit = UnitInventory::Resolve(a_pairing.gemUnitId);
        if (!unit || !gemUnit) {
            return false;
        }
        auto* itemEntry = FindItemEntry(*menu, a_pairing.targetId);
        EnchantConstructMenu::ItemChangeEntry* gemEntry = nullptr;
        // Soul gems have their own menu filter.
        for (const auto& raw : menu->listEntries) {
            if (raw && raw->filterFlag.any(EnchantConstructMenu::FilterFlag::SoulGem)) {
                auto* candidate = skyrim_cast<EnchantConstructMenu::ItemChangeEntry*>(raw.get());
                if (candidate && candidate->data && candidate->data->object == gemUnit->object) {
                    gemEntry = candidate;
                    break;
                }
            }
        }
        if (!itemEntry || !gemEntry) {
            return false;
        }




		std::vector<EnchantConstructMenu::EnchantmentEntry*> enchantEntries;
		for (const auto enchantmentId : a_batch.enchantmentIds) {
			auto* entry = FindEnchantmentEntry(*menu, enchantmentId, *itemEntry->data->object);
			if (!entry) {
				spdlog::error(
					"EnchantExecutor: apply aborted - enchantment {:#010x} unavailable for item {:#010x}. "
					"Nothing was consumed.",
					enchantmentId, a_pairing.targetId);
				return false;
			}
			enchantEntries.push_back(entry);
		}
		if (enchantEntries.empty()) {
			spdlog::error("EnchantExecutor: apply aborted - batch has no enchantment selected. Nothing consumed.");
			return false;
		}

		std::optional<std::uint16_t> computedCharge;
		if (EnchantValue::IsSupportedRuntime()) {
			computedCharge = EnchantValue::CalculateCharge(
				*itemEntry->data->object, ToSoulLevel(a_pairing.gemSize), *enchantEntries.front()->data);
			if (!computedCharge) {
				spdlog::error("EnchantExecutor: apply aborted - could not calculate the soul gem charge.");
				return false;
			}
		}

		const std::string itemName = unit->name;



		spdlog::info(
			"EnchantExecutor: about to enchant '{}' (baseId={:#08x}) with enchantment '{}' using a {} soul "
			"gem (reusable={}).",
			itemName, a_pairing.targetId, a_batch.enchantmentName, Core::ToString(a_pairing.gemSize),
			a_pairing.gemFromReusable);

		Core::NameTokens tokens;
		tokens.item = unit->nameSeed;
		tokens.enchantment = a_batch.enchantmentName;
		tokens.soul = Core::ToString(a_pairing.gemSize);
		tokens.index = a_sequenceIndex;
		const std::string renderedName = unit->canOverrideName ?
            Core::RenderNameTemplate(a_batch.nameTemplate, tokens) : "";
        spdlog::debug("{}", NameLog::Input(a_pairing.unitId, a_pairing.gemUnitId, unit->health,
            itemName, unit->nameSeed, unit->canOverrideName, a_batch.nameTemplate, renderedName,
            unit->baseName, unit->nameMetadata));
        if (!Core::ValidOverrideName(renderedName)) {
            spdlog::warn("EnchantExecutor: event=name_rejected unit={} reason=invalid_or_overlong_render bytes={}; nothing consumed.",
                a_pairing.unitId, renderedName.size());
            return false;
        }



		menu->selected.item = RE::BSTSmartPointer<EnchantConstructMenu::ItemChangeEntry>(itemEntry);
		menu->selected.soulGem = RE::BSTSmartPointer<EnchantConstructMenu::ItemChangeEntry>(gemEntry);
		menu->selected.effects.clear();
		for (auto* entry : enchantEntries) {
			menu->selected.effects.push_back(RE::BSTSmartPointer<EnchantConstructMenu::EnchantmentEntry>(entry));
		}

		menu->UpdateInterface();

		auto& functor = menu->createEffectFunctor;
		functor.createdEffects.clear();
		functor.costliestEffect = nullptr;
		functor.createdEnchantment = nullptr;
		functor.formType = itemEntry->data->object->GetFormType();
		functor.baseObject = itemEntry->data->object;
		functor.soulGemRatio = SoulGemRatio(ToSoulLevel(a_pairing.gemSize));



		for (std::size_t i = 0; i < enchantEntries.size(); ++i) {
			functor.enchantmentParams = enchantEntries[i];
			functor.index = static_cast<std::uint32_t>(i);
			enchantEntries[i]->data->Traverse(functor);
		}



		if (functor.createdEffects.empty()) {
			spdlog::error(
				"EnchantExecutor: apply aborted - Traverse() produced zero effects for '{}'. Nothing was "
				"consumed (Docs/BLOCKERS.md B002).",
				itemName);
			return false;
		}

		auto* createdObjectManager = RE::BGSCreatedObjectManager::GetSingleton();
		if (!createdObjectManager) {
			spdlog::error(
				"EnchantExecutor: apply aborted - BGSCreatedObjectManager singleton unavailable. Nothing "
				"consumed.");
			return false;
		}

		auto* createdEnchantment = functor.formType == RE::FormType::Weapon ?
			createdObjectManager->AddWeaponEnchantment(functor.createdEffects) :
			createdObjectManager->AddArmorEnchantment(functor.createdEffects);
		if (!createdEnchantment) {
			spdlog::error(
				"EnchantExecutor: apply aborted - BGSCreatedObjectManager did not return an EnchantmentItem "
				"for '{}'. Nothing was consumed (Docs/BLOCKERS.md B002).",
				itemName);
			return false;
		}

		auto* player = RE::PlayerCharacter::GetSingleton();
		auto* playerChanges = player ? player->GetInventoryChanges() : nullptr;
		if (!playerChanges) {
			spdlog::error("EnchantExecutor: apply aborted - no PlayerCharacter/InventoryChanges. Nothing consumed.");
			return false;
		}

		const std::uint16_t charge = computedCharge ? *computedCharge :
			(menu->chargeAmount > 0.0f ? static_cast<std::uint16_t>(menu->chargeAmount) : std::uint16_t{ 0 });

		auto* itemObject = itemEntry->data->object->As<RE::TESBoundObject>();
		if (!itemObject) {
			spdlog::error("EnchantExecutor: apply aborted - '{}' is not a TESBoundObject. Nothing consumed.", itemName);
			return false;
		}

        const auto verified = UnitInventory::Resolve(a_pairing.unitId);
        const auto verifiedGem = UnitInventory::Resolve(a_pairing.gemUnitId);
        if (!verified || !verifiedGem) {
            return false;
        }
        auto* resultExtraList = playerChanges->EnchantObject(itemObject, verified->extra, createdEnchantment, charge);
		if (!resultExtraList) {
			spdlog::error(
				"EnchantExecutor: native mutation failed - EnchantObject() returned null for '{}'. Stop and inspect inventory; no rollback is available.",
				itemName);
			return false;
		}

        const auto* resultHealth = resultExtraList->GetByType<RE::ExtraHealth>();
        const float health = resultHealth ? resultHealth->health : 1.0f;
        const auto* resultEnchantment = resultExtraList->GetByType<RE::ExtraEnchantment>();
        if (!resultEnchantment || resultEnchantment->enchantment != createdEnchantment ||
            resultEnchantment->charge != charge || health != verified->health ||
            !UnitInventory::ResultMatches(*verified, resultExtraList)) {
            spdlog::critical("EnchantExecutor: partial mutation, result state/count mismatch unit={} health_before={} health_after={}. Stop and inspect.",
                a_pairing.unitId, unit->health, health);
            return false;
        }



		if (!renderedName.empty()) {
			resultExtraList->SetOverrideName(renderedName.c_str());
		}



		auto* gemObject = gemEntry->data->object->As<RE::TESBoundObject>();
		if (gemObject && player) {
			player->RemoveItem(gemObject, 1, RE::ITEM_REMOVE_REASON::kRemove, verifiedGem->extra, nullptr);
		}

        if (!UnitInventory::Commit(a_pairing.unitId, false, resultExtraList) || !UnitInventory::Commit(a_pairing.gemUnitId, true)) {
            return false;
        }
        const auto resultGold = UnitInventory::Value(*itemObject, resultExtraList);
        spdlog::info("EnchantExecutor: event=unit_applied unit={} gem_unit={} item={:#010x} gem={:#010x} gold={} health={} charge={}",
            a_pairing.unitId, a_pairing.gemUnitId, a_pairing.targetId, gemUnit->object->GetFormID(),
            resultGold.value_or(0), health, charge);



		if (player) {
			player->AddSkillExperience(RE::ActorValue::kEnchanting, 1.0f);
		}



		RE::SendHUDMessage::ShowInventoryChangeMessage(itemObject, 1, true, true,
			renderedName.empty() ? nullptr : renderedName.c_str());



		menu->UpdateInterface();

		spdlog::info(
			"EnchantExecutor: applied '{}' to '{}' via InventoryChanges::EnchantObject (charge={}) - "
			"Docs/DECISIONS.md D033, Accept()-based path abandoned (Docs/BLOCKERS.md B002). Granted 1.0 "
			"raw Enchanting XP unit (Docs/DECISIONS.md D045).",
			a_batch.enchantmentName, itemName, charge);

		return true;
	}
}
