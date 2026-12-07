// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// OFFLINE fixtures. No Skyrim/ImGui instance is created or read here.
#include "soulledger/engine/UiStateLog.h"

#include <cstdlib>
#include <iostream>
#include <limits>
#include <new>

namespace Log = SoulLedger::Engine::UiStateLog;
static std::size_t allocations = 0;
void* operator new(std::size_t size)
{
    ++allocations;
    if (auto ptr = std::malloc(size ? size : 1)) return ptr;
    throw std::bad_alloc();
}
void operator delete(void* ptr) noexcept { std::free(ptr); }
void operator delete(void* ptr, std::size_t) noexcept { std::free(ptr); }

static unsigned checks = 0;
static void Check(bool condition, const char* reason)
{
    ++checks;
    if (!condition) { std::cerr << "FAILED: " << reason << '\n'; std::exit(1); }
}
static void Example(const std::optional<std::string>& event)
{
    Check(event.has_value(), "changed fixture emits");
    Check(event->find('\n') == std::string::npos, "single physical log line");
    std::cout << "OFFLINE_FIXTURE " << *event << '\n';
}
static void Lists(Log::Tracker& tracker, bool reversed = false, std::uint32_t count = 2,
    std::uint32_t widgetId = 1001)
{
    tracker.Container("OFFLINE Child", 9001, false);
    tracker.Container("OFFLINE Table", 9002, true);
    tracker.Group(101, "OFFLINE Iron \"Sword\"\\\n x2", count, widgetId, "##item101");
    tracker.Group(102, "OFFLINE Sentinel x1", 1, 1002, "##item102");
    tracker.Enchantment(201, "OFFLINE Fire Damage", 2001, "##ench201");
    tracker.Enchantment(202, "OFFLINE Absorb Health", 2002, "##ench202");
    tracker.Control("Select All##SelectAllItems", 3001);
    const std::array<std::uint32_t, 1> marked{101};
    const std::array<std::uint32_t, 2> ab{201, 202};
    const std::array<std::uint32_t, 2> ba{202, 201};
    tracker.Lists(marked, reversed ? ba : ab, 2, true);
}

int main()
{
    Log::Tracker tracker;
    Log::Frame frame;
    frame.epoch = 1;
    frame.layout = {1280, 720, 1180, 550, 18, 460, 1280, 720};
    frame.columns = 1;
    tracker.Begin(); Lists(tracker); Example(tracker.Finish(frame, "OFFLINE initial"));

    const auto before = allocations;
    bool quiet = true;
    for (unsigned i = 0; i < 1000; ++i) {
        tracker.Begin(); Lists(tracker);
        if (tracker.Finish(frame, "OFFLINE initial")) quiet = false;
    }
    const auto after = allocations;
    Check(quiet, "1000 unchanged frames emit nothing");
    Check(before == after, "1000 unchanged frames allocate nothing");

    tracker.Begin(); Lists(tracker, true);
    auto reverse = tracker.Finish(frame, "OFFLINE initial"); Example(reverse);
    Check(reverse->find("\"selected_ordered\":[202,201]") != std::string::npos, "Extra Effect order retained");

    tracker.Begin(); Lists(tracker, true, 1); Example(tracker.Finish(frame, "OFFLINE initial"));
    tracker.Begin(); Lists(tracker, true, 1, 9999); Example(tracker.Finish(frame, "OFFLINE initial"));

    tracker.Begin();
    tracker.Group(102, "OFFLINE Sentinel x1", 1, 1002, "##item102");
    tracker.Group(101, "OFFLINE Iron \"Sword\"\\\n x2", 1, 9999, "##item101");
    tracker.Enchantment(202, "OFFLINE Absorb Health", 2002, "##ench202");
    tracker.Enchantment(201, "OFFLINE Fire Damage", 2001, "##ench201");
    const std::array<std::uint32_t, 1> selected{202};
    tracker.Lists({}, selected, 1, false);
    Example(tracker.Finish(frame, "OFFLINE removal"));

    tracker.Begin(); Lists(tracker, true, 1, 9999);
    tracker.Container("OFFLINE ChangedChild", 9101, false);
    auto container = tracker.Finish(frame, "OFFLINE containers"); Example(container);
    Check(container->find("\"imgui_id\":9101,\"kind\":\"child\"") != std::string::npos,
        "container ID/path context retained");

    tracker.Begin(); tracker.Lists({}, {}, 1, false);
    auto empty = tracker.Finish(frame, "OFFLINE empty"); Example(empty);
    Check(empty->find("\"groups\":[],\"marked\":[],\"compatible\":[],\"selected_ordered\":[]") != std::string::npos,
        "empty lists contain no stale entries");

    frame.main = false; frame.columns = 0;
    tracker.Begin(); auto settings = tracker.Finish(frame, "OFFLINE settings"); Example(settings);
    Check(settings->find("\"lists_sampled\":false") != std::string::npos &&
        settings->find("\"cap\":null,\"incompatibleSelectionNotice\":null") != std::string::npos,
        "Settings does not pretend to sample lists or cap");
    tracker.Begin(); Check(!tracker.Finish(frame, "OFFLINE settings"), "Settings stable dedup");

    frame.queue.active = true; frame.queue.paused = true; frame.queue.counts = {1, 0, 1, 0, 0};
    tracker.Begin(); Example(tracker.Finish(frame, "OFFLINE queue"));
    frame.queue.counts = {0, 0, 1, 0, 1};
    tracker.Begin(); Example(tracker.Finish(frame, "OFFLINE cancelled"));
    frame.main = true; frame.category = 6; frame.columns = 3; frame.layout[0] = 1920;
    tracker.Begin(); Lists(tracker); Example(tracker.Finish(frame, "OFFLINE resize"));

    frame.layout[0] = std::numeric_limits<float>::quiet_NaN();
    tracker.Begin(); Lists(tracker); Example(tracker.Finish(frame, "OFFLINE nonfinite"));
    tracker.Begin(); Lists(tracker);
    Check(!tracker.Finish(frame, "OFFLINE nonfinite"), "unchanged NaN does not flood");

    tracker.Invalidate(); tracker.Begin(); Lists(tracker);
    Example(tracker.Finish(frame, "OFFLINE nonfinite"));
    tracker.Begin(); Lists(tracker);
    Check(!tracker.Finish(frame, "OFFLINE nonfinite"), "re-enabled observer emits once");

    tracker.Begin();
    tracker.Group(500, std::string("OFFLINE bad\xff\0\n", 15), 1, 1500, "##item500");
    tracker.Lists({}, {}, 1, false); Example(tracker.Finish(frame, "OFFLINE escaped\nmessage"));
    std::cout << "OFFLINE host checks=" << checks << "; stable_frames=1000; stable_allocations=" << after - before << '\n';
    return 0;
}
