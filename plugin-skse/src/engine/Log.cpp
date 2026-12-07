// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// Log.cpp
// Soul Ledger - Engine layer

#include "soulledger/engine/Log.h"

#include "Version.h"

#include <spdlog/sinks/basic_file_sink.h>

#include <format>

namespace SoulLedger::Engine::Log
{
    bool Init()
    {
        auto path = SKSE::log::log_directory();
        if (!path) {
            // No log directory - nothing to write to, and no way to report it.
            return false;
        }

        *path /= std::format("{}.log", Version::kProjectName);

        auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true);
        auto log = std::make_shared<spdlog::logger>("global log", std::move(sink));



#ifndef NDEBUG
        log->set_level(spdlog::level::trace);
        log->flush_on(spdlog::level::trace);
#else
        log->set_level(spdlog::level::info);
        log->flush_on(spdlog::level::info);
#endif

        spdlog::set_default_logger(std::move(log));
        spdlog::set_pattern("[%H:%M:%S.%e] [%l] %v");

        return true;
    }

    void ApplyConfiguredLevel(const std::string& a_level)
    {
#ifndef NDEBUG
        // Debug builds always stay at trace - see Init(). Config cannot
        // downgrade the one build that most needs verbose logging.
        return;
#else
        auto level = spdlog::level::info;
        if (a_level == "trace") {
            level = spdlog::level::trace;
        } else if (a_level == "debug") {
            level = spdlog::level::debug;
        }

        if (auto logger = spdlog::default_logger()) {
            logger->set_level(level);
            logger->flush_on(level);
        }
#endif
    }
}
