// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace SoulLedger::Core
{
    struct InventoryStack
    {
        std::uint64_t key = 0;
        std::int32_t count = 0;
        bool eligible = false;
        std::string state;
        bool countExtra = false;
        std::string preservedState;
        bool canSplit = true;
        bool operator==(const InventoryStack&) const = default;
    };

    struct InventoryGroup
    {
        std::uint32_t baseId = 0;
        std::int32_t total = 0;
        std::vector<InventoryStack> stacks;
        std::int32_t baseGold = 0;
        bool operator==(const InventoryGroup&) const = default;
    };

    struct InventoryUnit
    {
        std::uint64_t id = 0;
        std::uint32_t baseId = 0;
        std::uint64_t stackKey = 0;
        bool consumed = false;
    };

    // Value-only snapshots. A key is opaque and is never dereferenced here.
    class InventoryUnits
    {
    public:
        void Reset();
        bool Capture(InventoryGroup a_group);
        std::vector<std::uint64_t> Tokens(std::uint32_t a_baseId) const;
        std::optional<InventoryUnit> Resolve(std::uint64_t a_id, const InventoryGroup& a_live) const;
        bool CheckResult(std::uint64_t a_id, const InventoryGroup& a_after, std::uint64_t a_resultKey) const;
        bool Commit(std::uint64_t a_id, InventoryGroup a_after, bool a_removed, std::uint64_t a_resultKey = 0);
        const InventoryGroup* Expected(std::uint32_t a_baseId) const;
        std::optional<InventoryUnit> Find(std::uint64_t a_id) const;

    private:
        bool Transition(std::uint64_t a_id, const InventoryGroup& a_after, bool a_removed,
            std::uint64_t a_resultKey) const;
        std::uint64_t m_nextId = 1;
        std::map<std::uint32_t, InventoryGroup> m_groups;
        std::map<std::uint64_t, InventoryUnit> m_units;
    };
}
