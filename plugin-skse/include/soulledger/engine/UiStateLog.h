// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
#pragma once

#include "soulledger/engine/NameLog.h"
#include "soulledger/core/EnchantTarget.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace SoulLedger::Engine::UiStateLog
{
    struct Row
    {
        std::uint32_t id = 0;
        std::string label;
        std::uint32_t count = 0;
        std::uint32_t widgetId = 0;
        std::string widgetLabel;
        bool operator==(const Row&) const = default;
    };

    struct Queue
    {
        bool active = false;
        bool paused = false;
        std::array<std::size_t, 5> counts{};  // Pending, Running, Done, Failed, Cancelled.
        bool operator==(const Queue&) const = default;
    };

    struct Frame
    {
        std::uint64_t epoch = 0;
        std::uint8_t category = 0;
        bool main = true;
        bool open = true;
        // Window width/height, available width/height before tabs, font size,
        // reserved workspace height, viewport work width/height. Render inputs, not pixels.
        std::array<float, 8> layout{};
        unsigned columns = 0;
        Queue queue;

        bool operator==(const Frame& other) const
        {
            return epoch == other.epoch && category == other.category && main == other.main &&
                open == other.open && columns == other.columns && queue == other.queue &&
                std::equal(layout.begin(), layout.end(), other.layout.begin(), [](float a, float b) {
                    return a == b || (std::isnan(a) && std::isnan(b));
                });
        }
    };



    class Tracker
    {
    public:
        void Invalidate() { forceNext_ = true; }

        void Begin()
        {
            groupCursor_ = 0;
            enchantCursor_ = 0;
            controlCursor_ = 0;
            containerCursor_ = 0;
            listsSampled_ = false;
        }

        void Control(std::string_view label, std::uint32_t widgetId)
        {
            Observe(controls_, controlCursor_++, 0, label, 0, widgetId, {});
        }

        void Container(std::string_view label, std::uint32_t widgetId, bool table)
        {
            Observe(containers_, containerCursor_++, 0, label, table ? 1 : 0, widgetId, {});
        }

        void Group(std::uint32_t id, std::string_view label, std::uint32_t count,
            std::uint32_t widgetId, std::string_view widgetLabel)
        {
            Observe(groups_, groupCursor_++, id, label, count, widgetId, widgetLabel);
        }

        void Enchantment(std::uint32_t id, std::string_view label,
            std::uint32_t widgetId, std::string_view widgetLabel)
        {
            Observe(enchantments_, enchantCursor_++, id, label, 0, widgetId, widgetLabel);
        }

        // Called after enchantment inputs, before policy/Start/tick. Selection
        // order is deliberately retained; no sorting or independently read checkboxes.
        void Lists(std::span<const std::uint32_t> marked, std::span<const std::uint32_t> selected,
            std::uint32_t cap, bool notice)
        {
            listsSampled_ = true;
            Assign(marked_, marked);
            Assign(selected_, selected);
            Assign(cap_, cap);
            Assign(notice_, notice);
        }

        std::optional<std::string> Finish(const Frame& frame, std::string_view message)
        {
            Trim(groups_, groupCursor_);
            Trim(enchantments_, enchantCursor_);
            Trim(controls_, controlCursor_);
            Trim(containers_, containerCursor_);
            Assign(listsAvailable_, listsSampled_);
            if (!listsSampled_) {
                // Settings does not render/filter the lists or query the perk cap.
                Assign(marked_, std::span<const std::uint32_t>{});
                Assign(selected_, std::span<const std::uint32_t>{});
                Assign(cap_, std::uint32_t{});
                Assign(notice_, false);
            }
            Assign(frame_, frame);
            if (message_ != message) { message_ = message; changed_ = true; }
            if (!forceNext_ && !changed_) return std::nullopt;
            auto event = Serialize();
            forceNext_ = false;
            changed_ = false;
            return event;
        }

    private:
        template <class T>
        void Assign(T& previous, const T& value)
        {
            if (previous != value) { previous = value; changed_ = true; }
        }

        void Assign(std::vector<std::uint32_t>& previous, std::span<const std::uint32_t> value)
        {
            if (!std::equal(previous.begin(), previous.end(), value.begin(), value.end())) {
                previous.assign(value.begin(), value.end());
                changed_ = true;
            }
        }

        void Observe(std::vector<Row>& rows, std::size_t index, std::uint32_t id,
            std::string_view label, std::uint32_t count, std::uint32_t widgetId, std::string_view widgetLabel)
        {
            if (index == rows.size()) {
                rows.push_back({id, std::string(label), count, widgetId, std::string(widgetLabel)});
                changed_ = true;
            } else {
                auto& row = rows[index];
                if (row.id != id || row.label != label || row.count != count ||
                    row.widgetId != widgetId || row.widgetLabel != widgetLabel) {
                    row = {id, std::string(label), count, widgetId, std::string(widgetLabel)};
                    changed_ = true;
                }
            }
        }

        void Trim(std::vector<Row>& rows, std::size_t count)
        {
            if (rows.size() != count) { rows.resize(count); changed_ = true; }
        }

        static std::string Rows(const std::vector<Row>& rows)
        {
            std::string out = "[";
            for (const auto& row : rows) {
                if (out.size() > 1) out += ',';
                out += std::format("{{\"id\":{},\"label\":{},\"count\":{},\"imgui_id\":{},\"widget_label\":{}}}",
                    row.id, NameLog::Quote(row.label), row.count, row.widgetId, NameLog::Quote(row.widgetLabel));
            }
            return out + ']';
        }

        static std::string IDs(const std::vector<std::uint32_t>& ids)
        {
            std::string out = "[";
            for (auto id : ids) {
                if (out.size() > 1) out += ',';
                out += std::to_string(id);
            }
            return out + ']';
        }

        static std::string Targets(const std::vector<Row>& rows, bool containers)
        {
            std::string out = "[";
            for (const auto& row : rows) {
                if (out.size() > 1) out += ',';
                out += std::format("{{\"label\":{},\"imgui_id\":{}", NameLog::Quote(row.label), row.widgetId);
                if (containers) out += std::format(",\"kind\":\"{}\"", row.count ? "table" : "child");
                out += '}';
            }
            return out + ']';
        }

        std::string Serialize()
        {
            std::string layout = "[";
            for (float value : frame_.layout) {
                if (layout.size() > 1) layout += ',';
                layout += std::isfinite(value) ? std::format("{}", value) : "null";
            }
            layout += ']';
            return std::format(
                "PanelModule: event=ui_state seq={} origin=product_render_state "
                "state={{\"schema\":1,\"epoch\":{},\"window_label_declared\":\"Soul Ledger##SoulLedgerPanel\","
                "\"window_name_read\":false,\"mode\":\"{}\",\"panel_open\":{},\"category_index\":{},\"category\":{},"
                "\"lists_sampled\":{},\"list_phase\":\"after_enchantment_inputs_before_policy_start_tick\","
                "\"groups\":{},\"marked\":{},\"compatible\":{},\"selected_ordered\":{},"
                "\"cap\":{},\"incompatibleSelectionNotice\":{},\"controls\":{},\"containers\":{},\"layout\":{},\"columns\":{},"
                "\"queue_phase\":\"after_tick_and_queue_controls\",\"queue\":{{\"active\":{},\"paused\":{},"
                "\"pending\":{},\"running\":{},\"done\":{},\"failed\":{},\"cancelled\":{}}},\"message\":{}}}",
                ++sequence_, frame_.epoch, frame_.main ? "main" : "settings", frame_.open, frame_.category,
                NameLog::Quote(Core::ToString(static_cast<Core::Category>(frame_.category))),
                listsAvailable_, Rows(groups_), IDs(marked_), Rows(enchantments_), IDs(selected_),
                listsAvailable_ ? std::to_string(cap_) : "null",
                listsAvailable_ ? (notice_ ? "true" : "false") : "null",
                Targets(controls_, false), Targets(containers_, true), layout, frame_.columns,
                frame_.queue.active, frame_.queue.paused, frame_.queue.counts[0], frame_.queue.counts[1],
                frame_.queue.counts[2], frame_.queue.counts[3], frame_.queue.counts[4], NameLog::Quote(message_));
        }

        std::vector<Row> groups_;
        std::vector<Row> enchantments_;
        std::vector<Row> controls_;
        std::vector<Row> containers_;
        std::vector<std::uint32_t> marked_;
        std::vector<std::uint32_t> selected_;
        Frame frame_;
        std::string message_;
        std::uint32_t cap_ = 0;
        bool notice_ = false;
        bool listsAvailable_ = false;
        bool listsSampled_ = false;
        bool forceNext_ = true;
        bool changed_ = false;
        std::size_t groupCursor_ = 0;
        std::size_t enchantCursor_ = 0;
        std::size_t controlCursor_ = 0;
        std::size_t containerCursor_ = 0;
        std::uint64_t sequence_ = 0;
    };
}
