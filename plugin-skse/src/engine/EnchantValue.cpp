// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
#include "soulledger/engine/EnchantValue.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>

// Win32 definitions from the PCH conflict with the STL and the engine API.
#undef min
#undef max
#undef GetObject

namespace SoulLedger::Engine::EnchantValue
{
	namespace
	{
		using CastingType = RE::MagicSystem::CastingType;

		// Both images use the same IDs, with the installed Address Library
		// resolving their RVAs from v2 (1.6.1170) or v5 (1.7.104).
		constexpr REL::Version kRuntime1170{ 1, 6, 1170, 0 };
		constexpr REL::Version kRuntime170104{ 1, 7, 104, 0 };
		constexpr REL::ID kSoulPoints{ 18166 };
		constexpr REL::ID kEffectsDiffer{ 11004 };
		constexpr REL::ID kChargedItemValue{ 26465 };
		constexpr std::uint32_t kExcludeEffectFromCost = 0x01000000;
		constexpr std::size_t kMaxCreatedEffects = 255;

		struct DestroyEffect
		{
			void operator()(RE::Effect* a_effect) const
			{
				// Use the engine's CTDA cleanup for owned condition parameters
				// such as strings. The CommonLib list destructor frees nodes.
				const RE::TESCondition empty;
				a_effect->conditions.Copy(&empty);
				delete a_effect;
			}
		};

		using EffectPtr = std::unique_ptr<RE::Effect, DestroyEffect>;
		using Effects = std::span<const RE::Effect* const>;

		EffectPtr CopyEffect(const RE::Effect& a_source)
		{
			EffectPtr effect{ new RE::Effect };
			effect->Copy(&a_source);
			return effect;
		}

		struct Candidate
		{
			std::vector<EffectPtr> effects;
			std::uint16_t charge = 0;
		};

		struct Cost
		{
			float amount = 0.0f;
			CastingType casting = CastingType::kConstantEffect;
			bool cacheHit = false;
		};

		void SumEffectCost(Cost& a_cost, const RE::Effect& a_effect)
		{
			if ((a_effect.baseEffect->data.flags.underlying() & kExcludeEffectFromCost) == 0) {
				a_cost.amount += std::max(a_effect.cost, 0.0f);
			}
		}

		Cost CostWithCache(RE::BGSCreatedObjectManager& a_manager, bool a_weapon, Effects a_effects,
			const RE::EnchantmentItem* a_template, const std::vector<EffectPtr>& a_templateEffects)
		{
			{
				const RE::BSSpinLockGuard guard(a_manager.lock);
				const auto& cache = a_weapon ? a_manager.weaponEnchantments : a_manager.armorEnchantments;
				static REL::Relocation<bool (*)(const RE::Effect*, const RE::Effect*)> differs{ kEffectsDiffer };
				for (const auto& cached : cache) {
					const auto* enchantment = cached.magicItem ? cached.magicItem->As<RE::EnchantmentItem>() : nullptr;
					if (enchantment && enchantment->effects.size() == a_effects.size() &&
					    std::ranges::equal(a_effects, enchantment->effects, [&](const auto* a_candidate, const auto* a_existing) {
						    return a_existing && !differs(a_candidate, a_existing);
					    })) {
						return { enchantment->CalculateTotalGoldValue(nullptr), enchantment->GetCastingType(), true };
					}
				}
			}

			// The interner checks the entire ordered list on lookup. For a
			// new ENCH the engine keeps up to 255 effects. On both runtimes the
			// copy into an occupied template slot and the new-slot path
			// recalculate the EFIT cost with the incoming effect's MGEF.
			Cost cost;
			cost.casting = a_template ? a_template->GetCastingType() :
			                           (a_weapon ? CastingType::kFireAndForget : CastingType::kConstantEffect);
			if (a_template && a_template->data.flags.any(RE::EnchantmentItem::EnchantmentFlag::kCostOverride)) {
				cost.amount = a_template->CalculateTotalGoldValue(nullptr);
				return cost;
			}
			const auto incoming = std::min(a_effects.size(), kMaxCreatedEffects);
			for (const auto* effect : a_effects.first(incoming)) {
				SumEffectCost(cost, *effect);
			}
			// The engine cleanup advances its index after each swap-remove.
			// A populated template can retain the tail in reverse order.
			if (a_templateEffects.size() > incoming) {
				const auto remaining = (a_templateEffects.size() - incoming) / 2;
				for (std::size_t i = 0; i < remaining; ++i) {
					SumEffectCost(cost, *a_templateEffects[a_templateEffects.size() - 1 - i]);
				}
			}
			return cost;
		}

		std::optional<std::int32_t> Gold(std::int32_t a_baseGold, Cost a_cost, std::uint16_t a_charge)
		{
			if (a_baseGold <= 0) {
				return a_baseGold;
			}
			double result;
			if (a_cost.casting == CastingType::kConstantEffect) {
				result = static_cast<double>(a_baseGold) + std::round(static_cast<double>(a_cost.amount));
			} else {
				static REL::Relocation<float (*)(float, float, float)> chargedValue{ kChargedItemValue };
				result = std::trunc(chargedValue(static_cast<float>(a_baseGold), static_cast<float>(a_charge), a_cost.amount));
			}
			if (!std::isfinite(result) || result < 0 || result > std::numeric_limits<std::int32_t>::max()) {
				return std::nullopt;
			}
			return static_cast<std::int32_t>(result);
		}
	}

	bool IsSupportedRuntime()
	{
		const auto runtime = REL::Module::get().version();
		return runtime == kRuntime1170 || runtime == kRuntime170104;
	}

	std::optional<std::uint16_t> CalculateCharge(RE::TESBoundObject& a_item,
		RE::SOUL_LEVEL a_soul, RE::EnchantmentItem& a_firstEnchantment)
	{
		// The vanilla preview takes the gem's points and applies this entry
		// point once with the first selected ENCH and the base item.
		if (!IsSupportedRuntime() || a_soul == RE::SOUL_LEVEL::kNone) {
			return std::nullopt;
		}
		const auto player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return std::nullopt;
		}
		static REL::Relocation<std::uint32_t (*)(RE::SOUL_LEVEL)> pointsForSoul{ kSoulPoints };
		float points = static_cast<float>(pointsForSoul(a_soul));
		RE::BGSEntryPoint::HandleEntryPoint(RE::BGSEntryPoint::ENTRY_POINT::kModSoulGemEnchanting,
			player, &a_firstEnchantment, &a_item, &points);
		if (!std::isfinite(points)) {
			return std::nullopt;
		}
		return static_cast<std::uint16_t>(
			std::clamp(points, 0.0f, static_cast<float>(std::numeric_limits<std::uint16_t>::max())));
	}

	std::optional<Core::RankedEnchantment> SelectBest(
		RE::TESBoundObject& a_item, RE::SOUL_LEVEL a_soul,
		std::span<const Core::EnchantOption> a_options, std::span<RE::EnchantmentItem* const> a_enchantments,
		std::uint32_t a_cap, const BestEnchantmentLog::Request& a_request, std::uint32_t a_gemId,
		std::int32_t a_baseGold)
	{
		if (!IsSupportedRuntime() || a_options.size() != a_enchantments.size()) {
			return std::nullopt;
		}
		auto* manager = RE::BGSCreatedObjectManager::GetSingleton();
		const auto* defaults = RE::BGSDefaultObjectManager::GetSingleton();
		if (!manager || !defaults) {
			return std::nullopt;
		}

		const bool weapon = a_item.Is(RE::FormType::Weapon);
		const auto* defaultForm = defaults->GetObject<RE::EnchantmentItem>(weapon ?
			RE::BGSDefaultObjectManager::DefaultObject::kBaseWeaponEnchantment :
			RE::BGSDefaultObjectManager::DefaultObject::kBaseArmorEnchantment);
		const auto* enchantable = a_item.As<RE::TESEnchantableForm>();
		const auto baseCharge = enchantable ? enchantable->amountofEnchantment : std::uint16_t{ 0 };
		// GetValue of exactly the revalidated, unenchanted unit, with its
		// own extras. Native valuation applies temper before enchantment.
		const auto baseGold = a_baseGold;

		std::vector<EffectPtr> templateEffects;
		if (defaultForm && !defaultForm->data.flags.any(RE::EnchantmentItem::EnchantmentFlag::kCostOverride)) {
			templateEffects.reserve(defaultForm->effects.size());
			for (const auto* effect : defaultForm->effects) {
				if (!effect || !effect->baseEffect) {
					return std::nullopt;
				}
				templateEffects.push_back(CopyEffect(*effect));
			}
		}

		std::vector<Candidate> candidates;
		candidates.reserve(a_enchantments.size());
		for (auto* enchantment : a_enchantments) {
			if (!enchantment || enchantment->effects.empty()) {
				return std::nullopt;
			}
			auto& candidate = candidates.emplace_back();
			// The executing queue leaves costliestEffect null, so
			// its functor only copy-constructs effects in source order.
			candidate.effects.reserve(enchantment->effects.size());
			for (const auto* source : enchantment->effects) {
				if (!source || !source->baseEffect) {
					return std::nullopt;
				}
				candidate.effects.push_back(CopyEffect(*source));
			}
			const auto charge = CalculateCharge(a_item, a_soul, *enchantment);
			if (!charge) {
				return std::nullopt;
			}
			candidate.charge = *charge;
		}

		std::vector<const RE::Effect*> effects;
		std::vector<std::uint32_t> candidateIds;
		return Core::RankEnchantments(a_options, a_cap, [&](std::span<const std::size_t> a_order) {
			effects.clear();
			candidateIds.clear();
			std::string names;
			const bool logQuote = spdlog::should_log(spdlog::level::debug);
			for (const auto index : a_order) {
				for (const auto& effect : candidates[index].effects) {
					effects.push_back(effect.get());
				}
				if (logQuote) {
					candidateIds.push_back(a_options[index].id);
					if (!names.empty()) {
						names += " + ";
					}
					names += a_options[index].name;
				}
			}
			const auto cost = CostWithCache(*manager, weapon, effects, defaultForm, templateEffects);
			const auto charge = baseCharge != 0 ? baseCharge : candidates[a_order.front()].charge;
			const auto gold = Gold(baseGold, cost, charge);
			if (logQuote) {
				spdlog::debug("{}", BestEnchantmentLog::Candidate(a_request, a_gemId, candidateIds,
					gold, charge, cost.amount, cost.cacheHit, std::move(names)));
			}
			return gold;
		});
	}
}
