// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
#include "soulledger/engine/UnitInventory.h"

#include "soulledger/engine/SoulGemModule.h"
#include "soulledger/engine/HotkeyModule.h"
#include "soulledger/engine/NameLog.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <mutex>
#include <set>

namespace SoulLedger::Engine::UnitInventory
{
    namespace
    {
        std::mutex g_mutex;
        Core::InventoryUnits g_units;
        std::map<std::uint64_t, Core::SoulSize> g_gems;
        std::map<std::uint32_t, std::set<std::uint64_t>> g_allowed;
        RE::CraftingSubMenus::EnchantConstructMenu* g_menu = nullptr;

        template <class T>
        void Field(std::string& a_state, const T& a_value)
        {
            a_state += std::format("{};", a_value);
        }

        std::uint32_t FloatBits(float a_value)
        {
            return std::bit_cast<std::uint32_t>(a_value);
        }

        std::optional<std::string> State(RE::ExtraDataList* a_list, bool a_preservedOnly = false)
        {
            std::string state;
            std::map<RE::ExtraDataType, const RE::BSExtraData*> extras;
            if (!a_list) {
                return state;
            }
            for (const auto& extra : *a_list) {
                const auto type = extra.GetType();
                if (!extras.emplace(type, &extra).second) {
                    return std::nullopt;
                }
            }
            for (const auto& [type, pointer] : extras) {
                const auto& extra = *pointer;
                if (type == RE::ExtraDataType::kCount || (a_preservedOnly &&
                    (type == RE::ExtraDataType::kTextDisplayData || type == RE::ExtraDataType::kEnchantment ||
                     type == RE::ExtraDataType::kCharge))) {
                    continue;
                }
                Field(state, static_cast<std::uint32_t>(type));
                switch (type) {
                case RE::ExtraDataType::kHealth:
                    Field(state, FloatBits(static_cast<const RE::ExtraHealth&>(extra).health));
                    break;
                case RE::ExtraDataType::kCount:
                    // Count is recorded separately, with presence in the state.
                    break;
                case RE::ExtraDataType::kTextDisplayData: {
                    const auto& text = static_cast<const RE::ExtraTextDisplayData&>(extra);
                    const std::string name = text.displayName.c_str();
                    Field(state, name.size());
                    state += name;
                    Field(state, reinterpret_cast<std::uintptr_t>(text.displayNameText));
                    Field(state, reinterpret_cast<std::uintptr_t>(text.ownerQuest));
                    Field(state, text.ownerInstance.underlying());
                    Field(state, FloatBits(text.temperFactor));
                    Field(state, text.customNameLength);
                    break;
                }
                case RE::ExtraDataType::kWorn:
                case RE::ExtraDataType::kWornLeft:
                    break;
                case RE::ExtraDataType::kOwnership:
                    Field(state, reinterpret_cast<std::uintptr_t>(static_cast<const RE::ExtraOwnership&>(extra).owner));
                    break;
                case RE::ExtraDataType::kRank:
                    Field(state, static_cast<const RE::ExtraRank&>(extra).rank);
                    break;
                case RE::ExtraDataType::kCharge:
                    Field(state, FloatBits(static_cast<const RE::ExtraCharge&>(extra).charge));
                    break;
                case RE::ExtraDataType::kHotkey: {
                    const auto& key = static_cast<const RE::ExtraHotkey&>(extra);
                    Field(state, key.hotkey.underlying());
                    Field(state, key.unk11);
                    Field(state, key.unk12);
                    Field(state, key.unk14);
                    break;
                }
                case RE::ExtraDataType::kUniqueID: {
                    const auto& unique = static_cast<const RE::ExtraUniqueID&>(extra);
                    Field(state, unique.baseID);
                    Field(state, unique.uniqueID);
                    break;
                }
                case RE::ExtraDataType::kPoison: {
                    const auto& poison = static_cast<const RE::ExtraPoison&>(extra);
                    Field(state, reinterpret_cast<std::uintptr_t>(poison.poison));
                    Field(state, poison.count);
                    break;
                }
                case RE::ExtraDataType::kSoul:
                    Field(state, static_cast<const RE::ExtraSoul&>(extra).soul.underlying());
                    break;
                case RE::ExtraDataType::kFlags:
                    Field(state, static_cast<const RE::ExtraFlags&>(extra).flags.underlying());
                    break;
                case RE::ExtraDataType::kEnchantment: {
                    const auto& ench = static_cast<const RE::ExtraEnchantment&>(extra);
                    Field(state, reinterpret_cast<std::uintptr_t>(ench.enchantment));
                    Field(state, ench.charge);
                    Field(state, ench.removeOnUnequip);
                    break;
                }
                default:
                    spdlog::warn("UnitInventory: unsupported extra type={} - refresh after resolving this item state.",
                        static_cast<std::uint32_t>(type));
                    return std::nullopt;
                }
            }
            return state;
        }

        std::optional<Core::InventoryGroup> Read(RE::TESBoundObject& a_object)
        {
            auto* player = RE::PlayerCharacter::GetSingleton();
            if (!player) {
                return std::nullopt;
            }
            const auto inventory = player->GetInventory([&](RE::TESBoundObject& a_base) { return &a_base == &a_object; }, true);
            const auto found = inventory.find(&a_object);
            if (found == inventory.end()) {
                // The final gem may remove its inventory entry entirely.
                Core::InventoryGroup empty{ a_object.GetFormID(), 0 };
                empty.baseGold = Value(a_object, nullptr).value_or(0);
                return empty;
            }
            if (found->second.first < 0) {
                return std::nullopt;
            }
            Core::InventoryGroup group{ a_object.GetFormID(), found->second.first };
            group.baseGold = Value(a_object, nullptr).value_or(0);
            auto* entry = found->second.second.get();
            const auto* base = a_object.As<RE::TESEnchantableForm>();
            const bool baseEligible = (!base || !base->formEnchanting) && g_allowed.contains(group.baseId);
            std::int64_t described = 0;
            if (entry && entry->extraLists) {
                for (auto* list : *entry->extraLists) {
                    if (!list) {
                        continue;
                    }
                    const auto count = list->GetCount();
                    const auto state = State(list);
                    const auto* ench = list->GetByType<RE::ExtraEnchantment>();
                    const auto* health = list->GetByType<RE::ExtraHealth>();
                    const auto* rank = list->GetByType<RE::ExtraRank>();
                    const auto* unique = list->GetByType<RE::ExtraUniqueID>();
                    const auto* poison = list->GetByType<RE::ExtraPoison>();
                    const bool splitSafe = a_object.Is(RE::FormType::SoulGem) ||
                        (!list->HasType<RE::ExtraFlags>() && !list->HasType<RE::ExtraSoul>() &&
                         !list->HasType<RE::ExtraHotkey>() && !list->HasType<RE::ExtraOwnership>() &&
                         (!health || (std::isfinite(health->health) && health->health != 1.0f)) &&
                         (!rank || rank->rank != -1) &&
                         (!unique || unique->baseID != 0 || unique->uniqueID != 0) &&
                         (!poison || poison->count != 0));
                    if (count <= 0 || !state || (health && !std::isfinite(health->health))) {
                        return std::nullopt;
                    }
                    group.stacks.push_back({ reinterpret_cast<std::uintptr_t>(list), count,
                        baseEligible && g_allowed.at(group.baseId).contains(reinterpret_cast<std::uintptr_t>(list)) &&
                            (!ench || !ench->enchantment), *state, list->HasType<RE::ExtraCount>(),
                        State(list, true).value_or(""), splitSafe });
                    if (group.stacks.back().eligible && count > 1 && !splitSafe) {
                        spdlog::warn("UnitInventory: item={:#010x} stack={} refused before crafting - native split cannot preserve this supported extra state.",
                            group.baseId, reinterpret_cast<std::uintptr_t>(list));
                        return std::nullopt;
                    }
                    described += count;
                }
            }
            if (described > group.total) {
                spdlog::error("UnitInventory: inconsistent item={:#010x} lists={} total={}.", group.baseId, described, group.total);
                return std::nullopt;
            }
            if (described < group.total) {
                group.stacks.push_back({ 0, static_cast<std::int32_t>(group.total - described),
                    baseEligible && g_allowed.at(group.baseId).contains(0), {} });
            }
            return group;
        }

        RE::ExtraDataList* LiveExtra(RE::TESBoundObject& a_object, std::uint64_t a_key)
        {
            auto* player = RE::PlayerCharacter::GetSingleton();
            auto* changes = player ? player->GetInventoryChanges(true) : nullptr;
            if (changes && changes->entryList) {
                for (auto* entry : *changes->entryList) {
                    if (entry && entry->object == &a_object && entry->extraLists) {
                        for (auto* extra : *entry->extraLists) {
                            if (reinterpret_cast<std::uintptr_t>(extra) == a_key) {
                                return extra;
                            }
                        }
                    }
                }
            }
            return nullptr;
        }

        std::optional<Core::SoulSize> GemSize(RE::TESBoundObject& a_object, RE::ExtraDataList* a_extra)
        {
            auto* gem = a_object.As<RE::TESSoulGem>();
            if (!gem || SoulGemModule::IsReusableSoulGem(*gem)) {
                return std::nullopt;
            }
            auto soul = a_extra ? a_extra->GetSoulLevel() : RE::SOUL_LEVEL::kNone;
            if (soul == RE::SOUL_LEVEL::kNone) {
                soul = gem->GetContainedSoul();
            }
            if (soul < RE::SOUL_LEVEL::kPetty || soul > RE::SOUL_LEVEL::kGrand) {
                return std::nullopt;
            }
            if (soul == RE::SOUL_LEVEL::kGrand && gem->CanHoldNPCSoul()) {
                return Core::SoulSize::BlackSoulGem;
            }
            return static_cast<Core::SoulSize>(static_cast<int>(soul) - 1);
        }
    }

    std::optional<std::int32_t> Value(RE::TESBoundObject& a_object, RE::ExtraDataList* a_extra)
    {
        RE::InventoryEntryData entry{ &a_object, 1 };
        if (a_extra) {
            entry.extraLists = new RE::BSSimpleList<RE::ExtraDataList*>;
            entry.extraLists->push_front(a_extra);
        }
        return entry.GetValue();
    }

    Scan Capture(const std::vector<Core::RawEnchantableItem>& a_menuItems)
    {
        const std::lock_guard lock(g_mutex);
        g_units.Reset();
        g_gems.clear();
        g_allowed.clear();
        g_menu = HotkeyModule::GetOpenEnchantConstructMenu();
        Scan scan;
        if (!g_menu) {
            scan.message = "Open the Arcane Enchanter and refresh.";
            return scan;
        }
        std::map<std::uint32_t, Core::RawEnchantableItem> items;
        for (const auto& item : a_menuItems) {
            items.try_emplace(item.baseId, item);
        }
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player) {
            scan.message = "Player inventory is unavailable.";
            return scan;
        }
        const auto inventory = player->GetInventory([&](RE::TESBoundObject& a_object) {
            return items.contains(a_object.GetFormID()) || a_object.Is(RE::FormType::SoulGem);
        }, true);

        // Menu rows retain borrowed EXDL addresses. Never dereference those
        // addresses: membership and count come from the current inventory.
        std::map<std::uint32_t, std::map<std::uint64_t, std::int32_t>> liveLists;
        for (const auto& [object, data] : inventory) {
            if (data.second && data.second->extraLists) {
                for (auto* extra : *data.second->extraLists) {
                    if (extra) {
                        liveLists[object->GetFormID()].emplace(
                            reinterpret_cast<std::uintptr_t>(extra), extra->GetCount());
                    }
                }
            }
        }
        for (const auto& raw : g_menu->listEntries) {
            using Menu = RE::CraftingSubMenus::EnchantConstructMenu;
            if (!raw || !raw->filterFlag.any(Menu::FilterFlag::EnchantWeapon,
                    Menu::FilterFlag::EnchantArmor, Menu::FilterFlag::SoulGem)) {
                continue;
            }
            const auto* row = skyrim_cast<Menu::ItemChangeEntry*>(raw.get());
            if (!row || !row->data || !row->data->object) {
                continue;
            }
            std::set<std::uint64_t> rowKeys;
            bool explicitList = false;
            bool missing = false;
            if (row->data->extraLists) {
                for (auto* extra : *row->data->extraLists) {
                    if (extra) {
                        explicitList = true;
                        const auto key = reinterpret_cast<std::uintptr_t>(extra);
                        const auto current = liveLists[row->data->object->GetFormID()].find(key);
                        if (current != liveLists[row->data->object->GetFormID()].end()) {
                            rowKeys.insert(key);
                        } else {
                            missing = true;
                        }
                    }
                }
            }
            if (missing) {
                spdlog::warn("UnitInventory: stale menu row item={:#010x}; reopen the Arcane Enchanter.",
                    row->data->object->GetFormID());
                scan.message = "Inventory rows changed. Reopen the Arcane Enchanter.";
                continue;
            }
            auto& allowed = g_allowed[row->data->object->GetFormID()];
            allowed.insert(rowKeys.begin(), rowKeys.end());
            if (!explicitList) {
                allowed.insert(0);
            }
        }
        std::map<Core::SoulSize, std::uint32_t> stock;
        for (const auto& [object, data] : inventory) {
            const auto group = Read(*object);
            if (!group || !g_units.Capture(*group)) {
                scan.message = "Some item states could not be validated. See SoulLedger.log.";
                spdlog::warn("UnitInventory: scan refused item={:#010x}.", object->GetFormID());
                continue;
            }
            const auto ids = g_units.Tokens(object->GetFormID());
            if (object->Is(RE::FormType::SoulGem)) {
                for (const auto id : ids) {
                    const auto unit = g_units.Find(id);
                    const auto size = GemSize(*object, LiveExtra(*object, unit->stackKey));
                    if (size) {
                        g_gems.emplace(id, *size);
                        ++stock[*size];
                    }
                }
            } else if (!ids.empty()) {
                auto item = items.at(object->GetFormID());
                item.count = static_cast<std::uint32_t>(ids.size());
                item.unitIds = ids;
                const auto first = g_units.Find(ids.front());
                auto* extra = LiveExtra(*object, first->stackKey);
                const auto* text = extra ? extra->GetByType<RE::ExtraTextDisplayData>() : nullptr;
                if (text && !text->displayName.empty()) {
                    item.displayName = text->displayName.c_str();
                }
                scan.items.push_back(std::move(item));
            }
        }
        for (const auto& [size, count] : stock) {
            scan.gems.push_back({ size, count, false });
        }
        return scan;
    }

    void Bind(Core::PreviewResult& a_preview)
    {
        const std::lock_guard lock(g_mutex);
        std::set<std::uint64_t> allocated;
        for (auto& row : a_preview.rows) {
            for (const auto& [id, size] : g_gems) {
                if (size == row.gemSize && g_units.Find(id) && allocated.insert(id).second) {
                    row.gemUnitId = id;
                    break;
                }
            }
        }
        std::erase_if(a_preview.rows, [&](const auto& row) {
            if (row.unitId && row.gemUnitId) {
                return false;
            }
            ++a_preview.unallocatedCount;
            return true;
        });
    }

    void Invalidate()
    {
        const std::lock_guard lock(g_mutex);
        g_units.Reset();
        g_gems.clear();
        g_allowed.clear();
        g_menu = nullptr;
    }

    std::optional<Resolved> Resolve(std::uint64_t a_token)
    {
        const std::lock_guard lock(g_mutex);
        const auto saved = g_units.Find(a_token);
        auto* object = saved ? RE::TESForm::LookupByID<RE::TESBoundObject>(saved->baseId) : nullptr;
        const auto group = object ? Read(*object) : std::nullopt;
        if (!g_menu || HotkeyModule::GetOpenEnchantConstructMenu() != g_menu ||
            !saved || !group || !g_units.Resolve(a_token, *group)) {
            spdlog::warn("UnitInventory: unit={} rejected - inventory changed; refresh required.", a_token);
            return std::nullopt;
        }
        auto* extra = LiveExtra(*object, saved->stackKey);
        if (saved->stackKey && !extra) {
            return std::nullopt;
        }
        const auto value = Value(*object, extra);
        const auto* text = extra ? extra->GetByType<RE::ExtraTextDisplayData>() : nullptr;
        const auto* health = extra ? extra->GetByType<RE::ExtraHealth>() : nullptr;
        const char* baseName = object->GetName();
        const std::string base = baseName ? baseName : "";
        const std::optional<Core::TextNameData> metadata = text ? std::optional{ Core::TextNameData{
            text->displayName.c_str(), text->ownerInstance.underlying(), text->customNameLength,
            text->temperFactor, text->displayNameText != nullptr, text->ownerQuest != nullptr } } : std::nullopt;
        const auto name = Core::ResolveNameSeed(base, metadata);
        if (!name) {
            spdlog::warn("UnitInventory: event=name_rejected unit={} reason=invalid_name_metadata {}",
                a_token, NameLog::Metadata(base, metadata));
            return std::nullopt;
        }
        return Resolved{ object, extra, *saved, *group, name->label, value.value_or(0),
            health ? health->health : 1.0f, State(extra, true).value_or(""),
            name->seed, name->canOverride, base, metadata };
    }

    bool Commit(std::uint64_t a_token, bool a_removed, RE::ExtraDataList* a_result)
    {
        const std::lock_guard lock(g_mutex);
        const auto unit = g_units.Find(a_token);
        auto* object = unit ? RE::TESForm::LookupByID<RE::TESBoundObject>(unit->baseId) : nullptr;
        const auto after = object ? Read(*object) : std::nullopt;
        if (!after || !g_units.Commit(a_token, *after, a_removed, reinterpret_cast<std::uintptr_t>(a_result))) {
            spdlog::critical("UnitInventory: postcondition failed unit={} removed={}; stop and inspect inventory.",
                a_token, a_removed);
            return false;
        }
        return true;
    }

    bool GemMatches(std::uint64_t a_token, Core::SoulSize a_size)
    {
        const std::lock_guard lock(g_mutex);
        const auto found = g_gems.find(a_token);
        return found != g_gems.end() && found->second == a_size;
    }

    bool ResultMatches(const Resolved& a_before, RE::ExtraDataList* a_result)
    {
        const std::lock_guard lock(g_mutex);
        auto* found = LiveExtra(*a_before.object, reinterpret_cast<std::uintptr_t>(a_result));
        const auto after = found ? Read(*a_before.object) : std::nullopt;
        return after && g_units.CheckResult(a_before.unit.id, *after, reinterpret_cast<std::uintptr_t>(found));
    }
}
