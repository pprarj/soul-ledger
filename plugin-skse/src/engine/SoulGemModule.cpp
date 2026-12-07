// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// SoulGemModule.cpp
// Soul Ledger - Engine layer

#include "soulledger/engine/SoulGemModule.h"

#include "soulledger/engine/PlayerInventory.h"

#include <optional>

namespace SoulLedger::Engine::SoulGemModule
{
    namespace
    {


        RE::BGSKeyword* GetReusableSoulGemKeyword()
        {
            static RE::BGSKeyword* const cached = []() -> RE::BGSKeyword* {
                // Preferred: by EditorID. A mod-added reusable gem that
                // reuses the vanilla keyword resolves to the same object no
                // matter which plugin ends up as its winner.
                if (auto* byEditorId = RE::TESForm::LookupByEditorID<RE::BGSKeyword>("ReusableSoulGem")) {
                    spdlog::info(
                        "SoulGemModule: 'ReusableSoulGem' keyword resolved by EditorID ({:#08x}) - reusable soul "
                        "gems (Azura's Star / The Black Star) will be kept out of batches.",
                        byEditorId->GetFormID());
                    return byEditorId;
                }

                // Fallback: the vanilla record. NOT a raw hardcoded FormID -
                // LookupForm() maps the local id through Skyrim.esm's real
                // index in the live load order.
                if (auto* handler = RE::TESDataHandler::GetSingleton()) {
                    if (auto* byRecord = handler->LookupForm<RE::BGSKeyword>(0x0ED2F1, "Skyrim.esm")) {
                        spdlog::info(
                            "SoulGemModule: 'ReusableSoulGem' keyword resolved from Skyrim.esm ({:#08x}) - EditorID "
                            "lookup was unavailable.",
                            byRecord->GetFormID());
                        return byRecord;
                    }
                }

                spdlog::error(
                    "SoulGemModule: could NOT resolve the 'ReusableSoulGem' keyword by EditorID or from Skyrim.esm. "
                    "Falling back to a per-gem EditorID string test; if that also fails, Azura's Star / The Black "
                    "Star may be treated as ordinary stock (Docs/DECISIONS.md D047, Docs/VERIFY.md V025).");
                return nullptr;
            }();

            return cached;
        }

        // RE::SOUL_LEVEL, RE/S/SoulLevels.h: kNone=0, kPetty=1, kLesser=2,
        // kCommon=3, kGreater=4, kGrand=5. Core::SoulSize is the same five
        // named sizes shifted down by one (no "None" member) - kNone maps
        // to nullopt (an empty gem has nothing to allocate).
        std::optional<Core::SoulSize> ToSoulSize(RE::SOUL_LEVEL a_level)
        {
            switch (a_level) {
            case RE::SOUL_LEVEL::kPetty:
                return Core::SoulSize::Petty;
            case RE::SOUL_LEVEL::kLesser:
                return Core::SoulSize::Lesser;
            case RE::SOUL_LEVEL::kCommon:
                return Core::SoulSize::Common;
            case RE::SOUL_LEVEL::kGreater:
                return Core::SoulSize::Greater;
            case RE::SOUL_LEVEL::kGrand:
                return Core::SoulSize::Grand;
            default:
                return std::nullopt;
            }
        }



        void PushIfUsable(
            std::vector<Core::SoulGemStock>& a_result, RE::SOUL_LEVEL a_soul, std::int32_t a_quantity, bool a_canHoldNpcSoul)
        {
            const auto size = ToSoulSize(a_soul);
            if (!size) {
                return;
            }

            Core::SoulGemStock stock;
            stock.size = a_canHoldNpcSoul ? Core::SoulSize::BlackSoulGem : *size;
            // Not std::max: windows.h (pulled in transitively via PCH.h)
            // #defines max as a function-like macro unless NOMINMAX is set
            // ahead of it, which mangles std::max(...) at the preprocessor
            // level.
            stock.quantity = static_cast<std::uint32_t>(a_quantity > 0 ? a_quantity : 0);
            stock.reusable = false;

            // A finite entry with zero usable quantity contributes nothing
            // (Core::AllocateGems sums quantity, so this would be a no-op
            // anyway, but skip the noise).
            if (stock.quantity == 0) {
                return;
            }

            a_result.push_back(stock);
        }
    }

    std::vector<Core::SoulGemStock> ScanSoulGemStock()
    {
        std::vector<Core::SoulGemStock> result;



        (void)GetReusableSoulGemKeyword();

        PlayerInventory::ForEachEntry([&result](RE::InventoryEntryData& a_entry) {
            // a_entry.object (public member), not a_entry.GetObject() - see
            // the matching comment in InventoryModule.cpp (Win32 wingdi.h
            // macro collision on the bare name "GetObject").
            auto* object = a_entry.object;
            if (!object || !object->Is(RE::FormType::SoulGem)) {
                return;
            }

            auto* gem = object->As<RE::TESSoulGem>();
            if (!gem) {
                return;
            }



            if (IsReusableSoulGem(*gem)) {
                return;
            }

            const bool canHoldNpcSoul = gem->CanHoldNPCSoul();

            bool anyExtraSoul = false;
            if (a_entry.extraLists) {
                // RE::ExtraDataList::GetSoulLevel() (RE/E/ExtraDataList.h:
                // 208) and ::GetCount() (RE/E/ExtraDataList.h:201) give the
                // soul and count for each individual physical stack - a
                // single base gem form (e.g. "Grand Soul Gem") can have
                // several stacks in inventory holding different soul
                // sizes, so this cannot be read once from the entry as a
                // whole (RE::InventoryEntryData has no per-stack count of
                // its own, only the entry-wide countDelta).
                for (auto* xList : *a_entry.extraLists) {
                    if (!xList) {
                        continue;
                    }
                    const RE::SOUL_LEVEL soul = xList->GetSoulLevel();
                    if (soul == RE::SOUL_LEVEL::kNone) {
                        continue;
                    }
                    anyExtraSoul = true;
                    PushIfUsable(result, soul, xList->GetCount(), canHoldNpcSoul);
                }
            }

            if (!anyExtraSoul) {


                PushIfUsable(result, gem->GetContainedSoul(), a_entry.countDelta, canHoldNpcSoul);
            }
        });

        spdlog::info("SoulGemModule: {} soul gem stock entr(y/ies) found.", result.size());

        for (const auto& entry : result) {
            spdlog::info("SoulGemModule:   size={} quantity={} reusable={}", Core::ToString(entry.size),
                entry.quantity, entry.reusable);
        }

        return result;
    }

    bool IsReusableSoulGem(const RE::TESSoulGem& a_gem)
    {
        if (auto* keyword = GetReusableSoulGemKeyword()) {
            return a_gem.HasKeyword(keyword);
        }

        // Last resort only - GetReusableSoulGemKeyword() already logged an
        // error if it got here. Compares the keyword's own EditorID string,
        // which needs runtime EditorIDs to be present.
        return a_gem.HasKeywordString("ReusableSoulGem");
    }
}
