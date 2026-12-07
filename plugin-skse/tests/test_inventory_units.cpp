// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
#include "TestFramework.h"
#include "soulledger/core/InventoryUnits.h"
#include "soulledger/core/Grouping.h"
#include "soulledger/core/Preview.h"
#include "soulledger/core/Queue.h"

using namespace SoulLedger::Core;

namespace
{
    InventoryGroup Mixed()
    {
        return { 100, 4, {
            { 20, 2, true, "health=1.5;owner=7", true, "health=1.5;owner=7" },
            { 30, 1, false, "enchanted" },
            { 0, 1, true, "" },
        } };
    }
}

SL_TEST(Units_MixedVariantsKeepConcreteIdentityAndExcludeAlreadyEnchanted)
{
    InventoryUnits units;
    const auto group = Mixed();
    SL_CHECK(units.Capture(group));
    const auto ids = units.Tokens(100);
    SL_CHECK_EQ(ids.size(), std::size_t{ 3 });
    SL_CHECK_EQ(units.Resolve(ids[0], group)->stackKey, std::uint64_t{ 20 });
    SL_CHECK_EQ(units.Resolve(ids[1], group)->stackKey, std::uint64_t{ 20 });
    SL_CHECK_EQ(units.Resolve(ids[2], group)->stackKey, std::uint64_t{ 0 });
}

SL_TEST(Units_ExternalQuantityStateOrTopologyChangeRejectsWithoutConsumption)
{
    InventoryUnits units;
    const auto group = Mixed();
    SL_CHECK(units.Capture(group));
    const auto id = units.Tokens(100).front();
    auto changed = group;
    changed.stacks[0].state = "health=1.0;owner=7";
    SL_CHECK(!units.Resolve(id, changed));
    changed = group;
    changed.stacks[0].key = 40;
    SL_CHECK(!units.Resolve(id, changed));
    changed = group;
    --changed.total;
    SL_CHECK(!units.Resolve(id, changed));
    changed = group;
    changed.stacks[0].countExtra = false;
    SL_CHECK(!units.Resolve(id, changed));
    SL_CHECK(units.Resolve(id, group).has_value());
}

SL_TEST(Units_TwoJobsSplitTheSameTemperedStackThenReuseItsRemainder)
{
    InventoryUnits units;
    auto group = Mixed();
    SL_CHECK(units.Capture(group));
    const auto ids = units.Tokens(100);
    auto afterFirst = group;
    afterFirst.stacks[0].count = 1;
    afterFirst.stacks[0].countExtra = false;
    afterFirst.stacks.insert(afterFirst.stacks.begin(), { 40, 1, false, "health=1.5;enchanted", false, "health=1.5;owner=7" });
    SL_CHECK(units.Commit(ids[0], afterFirst, false, 40));
    SL_CHECK(!units.Resolve(ids[0], afterFirst));
    SL_CHECK(units.Resolve(ids[1], afterFirst).has_value());
    SL_CHECK(units.Resolve(ids[2], afterFirst).has_value());
    auto afterSecond = afterFirst;
    afterSecond.stacks[1].eligible = false;
    afterSecond.stacks[1].state = "health=1.5;enchanted";
    SL_CHECK(units.Commit(ids[1], afterSecond, false, 20));
    SL_CHECK(!units.Resolve(ids[1], afterSecond));
    SL_CHECK_EQ(units.Tokens(100).size(), std::size_t{ 1 });
    SL_CHECK_EQ(afterSecond.total, group.total);
}

SL_TEST(Units_TwoPlainUnitsAcquireSeparateExtrasWithoutChangingTotal)
{
    InventoryUnits units;
    InventoryGroup group{ 100, 2, { { 0, 2, true, "" } } };
    SL_CHECK(units.Capture(group));
    const auto ids = units.Tokens(100);
    InventoryGroup first{ 100, 2, { { 20, 1, false, "enchanted" }, { 0, 1, true, "" } } };
    SL_CHECK(units.Commit(ids[0], first, false, 20));
    SL_CHECK_EQ(units.Resolve(ids[1], first)->stackKey, std::uint64_t{ 0 });
    InventoryGroup second{ 100, 2, { { 30, 1, false, "enchanted" }, { 20, 1, false, "enchanted" } } };
    SL_CHECK(units.Commit(ids[1], second, false, 30));
    SL_CHECK(units.Tokens(100).empty());
}

SL_TEST(Units_InconsistentListsAndWrongOwnMutationNeverAdvanceLedger)
{
    InventoryUnits units;
    SL_CHECK(!units.Capture({ 100, 1, { { 20, 1, true, "" }, { 30, 1, true, "" } } }));
    SL_CHECK(!units.Capture({ 100, 2, { { 20, 1, true, "" }, { 20, 1, true, "" } } }));
    SL_CHECK(!units.Capture({ 100, 1, { { 20, -1, true, "" } } }));
    const auto group = Mixed();
    SL_CHECK(units.Capture(group));
    const auto id = units.Tokens(100).front();
    auto wrong = group;
    --wrong.total;
    SL_CHECK(!units.Commit(id, wrong, false));
    SL_CHECK(units.Resolve(id, group).has_value());
    auto wrongVariant = group;
    wrongVariant.stacks[0].count = 1;
    wrongVariant.stacks[0].state = "health=1.0;owner=7";
    wrongVariant.stacks.push_back({ 40, 1, false, "enchanted" });
    SL_CHECK(!units.Commit(id, wrongVariant, false));
    SL_CHECK(units.Resolve(id, group).has_value());
}

SL_TEST(Units_GemReservationsSurviveOwnRemovalAndCannotBeReused)
{
    InventoryUnits units;
    InventoryGroup gems{ 200, 2, { { 25, 2, true, "soul=petty", true } } };
    SL_CHECK(units.Capture(gems));
    const auto ids = units.Tokens(200);
    InventoryGroup first{ 200, 1, { { 25, 1, true, "soul=petty", false } } };
    SL_CHECK(units.Commit(ids[0], first, true));
    SL_CHECK(!units.Resolve(ids[0], first));
    SL_CHECK(units.Resolve(ids[1], first).has_value());
    SL_CHECK(units.Commit(ids[1], { 200, 0, {} }, true));
}

SL_TEST(Units_SingleTemperedResultMustPreserveItsOwnAttributesAndListIdentity)
{
    InventoryUnits units;
    InventoryGroup input{ 100, 1, { { 20, 1, true, "Epic", false, "health=1.5;owner=7;poison=9" } } };
    SL_CHECK(units.Capture(input));
    const auto token = units.Tokens(100).front();
    InventoryGroup lostHealth{ 100, 1, { { 20, 1, false, "Epic of Fire", false, "owner=7;poison=9" } } };
    SL_CHECK(!units.CheckResult(token, lostHealth, 20));
    SL_CHECK(!units.Commit(token, lostHealth, false, 20));
    auto lostOwner = lostHealth;
    lostOwner.stacks[0].preservedState = "health=1.5;poison=9";
    SL_CHECK(!units.CheckResult(token, lostOwner, 20));
    auto result = input;
    result.stacks[0].eligible = false;
    result.stacks[0].state = "custom-name;enchanted;charge=250";
    SL_CHECK(!units.CheckResult(token, result, 30));
    SL_CHECK(units.CheckResult(token, result, 20));
    SL_CHECK(units.Commit(token, result, false, 20));
}

SL_TEST(Units_SplitResultCannotBeAnOlderEnchantedStack)
{
    InventoryUnits units;
    const auto input = Mixed();
    SL_CHECK(units.Capture(input));
    const auto token = units.Tokens(100).front();
    auto wrong = input;
    wrong.stacks[0].count = 1;
    wrong.stacks.push_back({ 40, 1, false, "enchanted", false, "health=1.5;owner=7" });
    SL_CHECK(!units.CheckResult(token, wrong, 30));
    SL_CHECK(units.CheckResult(token, wrong, 40));
}

SL_TEST(Units_BaseValueChangeInvalidatesAQuoteEvenWhenExtrasMatch)
{
    InventoryUnits units;
    auto group = Mixed();
    group.baseGold = 25;
    SL_CHECK(units.Capture(group));
    const auto token = units.Tokens(100).front();
    group.baseGold = 30;
    SL_CHECK(!units.Resolve(token, group));
}

SL_TEST(Units_UnsafeNativeSplitIsRejectedBeforeIssuingAnyToken)
{
    InventoryUnits units;
    InventoryGroup stack{ 100, 2, { { 20, 2, true, "unsupported split state", true, "flags", false } } };
    SL_CHECK(!units.Capture(stack));
    SL_CHECK(units.Tokens(100).empty());
    stack.total = 1;
    stack.stacks[0].count = 1;
    SL_CHECK(units.Capture(stack));
    SL_CHECK_EQ(units.Tokens(100).size(), std::size_t{ 1 });
}

SL_TEST(Units_RefreshInvalidatesTokensEvenWhenAddressAndStateMatch)
{
    InventoryUnits units;
    const auto group = Mixed();
    SL_CHECK(units.Capture(group));
    const auto old = units.Tokens(100).front();
    units.Reset();
    SL_CHECK(units.Capture(group));
    SL_CHECK(!units.Resolve(old, group));
    SL_CHECK(units.Tokens(100).front() != old);
}

SL_TEST(Units_GroupedPreviewPreservesTheUnitOrderForBestAndQueue)
{
    const std::vector<RawEnchantableItem> items{
        { 100, Category::Weapons, "Epic", 2, { 10, 11 } },
        { 100, Category::Weapons, "Plain", 1, { 12 } },
    };
    const auto grouped = GroupByBaseType(items);
    AllocationPolicy policy;
    const auto preview = BuildPreview(grouped, { { SoulSize::Petty, 3, false } }, policy);
    SL_CHECK_EQ(preview.rows.size(), std::size_t{ 3 });
    SL_CHECK_EQ(preview.rows[0].unitId, std::uint64_t{ 10 });
    SL_CHECK_EQ(preview.rows[1].unitId, std::uint64_t{ 11 });
    SL_CHECK_EQ(preview.rows[2].unitId, std::uint64_t{ 12 });
}

SL_TEST(Units_AsyncQueueWaitsForOneTaskAndCompletesBothJobsInOrder)
{
    EnchantQueue queue(0.1);
    Pairing first{ 100, SoulSize::Petty };
    first.unitId = 10;
    Pairing second = first;
    second.unitId = 11;
    queue.Enqueue(first);
    queue.Enqueue(second);
    bool ready = false;
    std::vector<std::uint64_t> completed;
    const auto apply = [&](const Pairing& unit) -> std::optional<bool> {
        if (!ready) {
            return std::nullopt;
        }
        completed.push_back(unit.unitId);
        ready = false;
        return true;
    };
    SL_CHECK(!queue.TickAsync(0.1, apply).itemProcessed);
    SL_CHECK(queue.Items()[0].state == QueueState::Running);
    SL_CHECK(!queue.Cancel(queue.Items()[0].id));
    SL_CHECK(!queue.TickAsync(1.0, apply).itemProcessed);
    ready = true;
    SL_CHECK(queue.TickAsync(0.0, apply).itemProcessed);
    SL_CHECK(!queue.TickAsync(0.1, apply).itemProcessed);
    ready = true;
    SL_CHECK(queue.TickAsync(0.0, apply).queueDrained);
    SL_CHECK_EQ(completed.size(), std::size_t{ 2 });
    SL_CHECK_EQ(completed[0], std::uint64_t{ 10 });
    SL_CHECK_EQ(completed[1], std::uint64_t{ 11 });
}

SL_TEST(Units_AsyncPauseKeepsTheUnfinishedUnitUntilResume)
{
    EnchantQueue queue(0.1);
    queue.Enqueue({ 100, SoulSize::Petty });
    bool ready = false;
    const auto apply = [&](const Pairing&) -> std::optional<bool> {
        return ready ? std::optional{ true } : std::nullopt;
    };
    SL_CHECK(!queue.TickAsync(0.1, apply).itemProcessed);
    queue.Pause();
    SL_CHECK(!queue.TickAsync(1.0, apply).itemProcessed);
    SL_CHECK(queue.Items().front().state == QueueState::Running);
    queue.Resume();
    ready = true;
    SL_CHECK(queue.TickAsync(0.0, apply).itemProcessed);
    SL_CHECK(queue.Items().front().state == QueueState::Done);
}

SL_TEST(Units_AsyncBatchRevalidatesBothJobsOfOneTemperedStackAndGemPool)
{
    InventoryUnits units;
    InventoryGroup items{ 100, 2, { { 20, 2, true, "health=1.5", true, "health=1.5" } } };
    InventoryGroup gems{ 200, 2, { { 0, 2, true, "" } } };
    SL_CHECK(units.Capture(items));
    SL_CHECK(units.Capture(gems));
    const auto itemIds = units.Tokens(100);
    const auto gemIds = units.Tokens(200);
    EnchantQueue queue(0.1);
    for (std::size_t i = 0; i < 2; ++i) {
        Pairing pair{ 100, SoulSize::Petty };
        pair.unitId = itemIds[i];
        pair.gemUnitId = gemIds[i];
        queue.Enqueue(pair);
    }
    int applied = 0;
    const auto apply = [&](const Pairing& pair) -> std::optional<bool> {
        SL_CHECK(units.Resolve(pair.unitId, items).has_value());
        SL_CHECK(units.Resolve(pair.gemUnitId, gems).has_value());
        const std::uint64_t resultKey = applied == 0 ? 40 : 20;
        if (applied == 0) {
            items.stacks[0].count = 1;
            items.stacks[0].countExtra = false;
            items.stacks.push_back({ 40, 1, false, "enchanted", false, "health=1.5" });
        } else {
            items.stacks[0].eligible = false;
            items.stacks[0].state = "enchanted";
        }
        SL_CHECK(units.CheckResult(pair.unitId, items, resultKey));
        SL_CHECK(units.Commit(pair.unitId, items, false, resultKey));
        --gems.total;
        if (gems.total) {
            gems.stacks[0].count = gems.total;
        } else {
            gems.stacks.clear();
        }
        SL_CHECK(units.Commit(pair.gemUnitId, gems, true));
        ++applied;
        return true;
    };
    SL_CHECK(queue.TickAsync(0.1, apply).itemProcessed);
    SL_CHECK(queue.TickAsync(0.1, apply).queueDrained);
    SL_CHECK_EQ(applied, 2);
    SL_CHECK_EQ(items.total, 2);
    SL_CHECK_EQ(gems.total, 0);
    SL_CHECK(units.Tokens(100).empty());
    SL_CHECK(units.Tokens(200).empty());
}
