// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
#include "soulledger/core/InventoryUnits.h"

#include <algorithm>
#include <set>

namespace SoulLedger::Core
{
    namespace
    {
        bool Valid(const InventoryGroup& a_group)
        {
            std::int64_t count = 0;
            std::set<std::uint64_t> keys;
            for (const auto& stack : a_group.stacks) {
                if (stack.count <= 0 || !keys.insert(stack.key).second ||
                    (stack.eligible && stack.count > 1 && !stack.canSplit)) {
                    return false;
                }
                count += stack.count;
            }
            return a_group.total >= 0 && count == a_group.total;
        }

        std::int64_t Eligible(const InventoryGroup& a_group)
        {
            std::int64_t count = 0;
            for (const auto& stack : a_group.stacks) {
                if (stack.eligible) {
                    count += stack.count;
                }
            }
            return count;
        }
    }

    void InventoryUnits::Reset()
    {
        m_groups.clear();
        m_units.clear();
    }

    bool InventoryUnits::Capture(InventoryGroup a_group)
    {
        if (!Valid(a_group) || m_groups.contains(a_group.baseId)) {
            return false;
        }
        for (const auto& stack : a_group.stacks) {
            if (stack.eligible) {
                for (std::int32_t i = 0; i < stack.count; ++i) {
                    const auto id = m_nextId++;
                    m_units.emplace(id, InventoryUnit{ id, a_group.baseId, stack.key });
                }
            }
        }
        m_groups.emplace(a_group.baseId, std::move(a_group));
        return true;
    }

    std::vector<std::uint64_t> InventoryUnits::Tokens(std::uint32_t a_baseId) const
    {
        std::vector<std::uint64_t> ids;
        for (const auto& [id, unit] : m_units) {
            if (unit.baseId == a_baseId && !unit.consumed) {
                ids.push_back(id);
            }
        }
        return ids;
    }

    const InventoryGroup* InventoryUnits::Expected(std::uint32_t a_baseId) const
    {
        const auto found = m_groups.find(a_baseId);
        return found == m_groups.end() ? nullptr : &found->second;
    }

    std::optional<InventoryUnit> InventoryUnits::Find(std::uint64_t a_id) const
    {
        const auto found = m_units.find(a_id);
        return found == m_units.end() || found->second.consumed ?
            std::nullopt : std::optional{ found->second };
    }

    std::optional<InventoryUnit> InventoryUnits::Resolve(std::uint64_t a_id, const InventoryGroup& a_live) const
    {
        const auto found = m_units.find(a_id);
        if (found == m_units.end() || found->second.consumed || found->second.baseId != a_live.baseId) {
            return std::nullopt;
        }
        const auto* expected = Expected(a_live.baseId);
        if (!expected || *expected != a_live) {
            return std::nullopt;
        }
        return found->second;
    }

    bool InventoryUnits::Transition(std::uint64_t a_id, const InventoryGroup& a_after, bool a_removed,
        std::uint64_t a_resultKey) const
    {
        const auto unit = m_units.find(a_id);
        const auto* before = Expected(a_after.baseId);
        if (unit == m_units.end() || unit->second.consumed || !before ||
            unit->second.baseId != a_after.baseId || !Valid(a_after) ||
            a_after.baseGold != before->baseGold ||
            a_after.total != before->total - static_cast<int>(a_removed) ||
            Eligible(a_after) != Eligible(*before) - 1) {
            return false;
        }
        const auto source = std::ranges::find(before->stacks, unit->second.stackKey, &InventoryStack::key);
        if (!a_removed) {
            const auto result = std::ranges::find(a_after.stacks, a_resultKey, &InventoryStack::key);
            const bool reuse = source->key != 0 && source->count == 1;
            if (a_resultKey == 0 || result == a_after.stacks.end() || result->eligible || result->count != 1 ||
                source->preservedState != result->preservedState ||
                (reuse && a_resultKey != source->key) ||
                (!reuse && std::ranges::find(before->stacks, a_resultKey, &InventoryStack::key) != before->stacks.end())) {
                return false;
            }
        }
        for (const auto& stack : before->stacks) {
            if (stack.key != unit->second.stackKey) {
                const auto same = std::ranges::find(a_after.stacks, stack.key, &InventoryStack::key);
                if (same == a_after.stacks.end() || *same != stack) {
                    return false;
                }
            }
        }
        // Every other unit must still refer to the same unchanged stack state.
        for (const auto& [id, pending] : m_units) {
            if (id == a_id || pending.consumed || pending.baseId != a_after.baseId) {
                continue;
            }
            const auto prior = std::ranges::find(before->stacks, pending.stackKey, &InventoryStack::key);
            const auto next = std::ranges::find(a_after.stacks, pending.stackKey, &InventoryStack::key);
            const auto remaining = std::ranges::count_if(m_units, [&](const auto& entry) {
                return entry.first != a_id && !entry.second.consumed &&
                       entry.second.baseId == pending.baseId && entry.second.stackKey == pending.stackKey;
            });
            if (next == a_after.stacks.end() || !next->eligible || prior->state != next->state || next->count < remaining) {
                return false;
            }
        }
        return true;
    }

    bool InventoryUnits::CheckResult(std::uint64_t a_id, const InventoryGroup& a_after, std::uint64_t a_resultKey) const
    {
        return Transition(a_id, a_after, false, a_resultKey);
    }

    bool InventoryUnits::Commit(std::uint64_t a_id, InventoryGroup a_after, bool a_removed, std::uint64_t a_resultKey)
    {
        if (!Transition(a_id, a_after, a_removed, a_resultKey)) {
            return false;
        }
        m_units.at(a_id).consumed = true;
        m_groups[a_after.baseId] = std::move(a_after);
        return true;
    }
}
