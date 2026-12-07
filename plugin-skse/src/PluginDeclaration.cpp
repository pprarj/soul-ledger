// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#include "REL/Relocation.h"
#include "SKSE/SKSE.h"

#include "Version.h"

namespace
{
    inline constexpr auto kStructCompatibility = static_cast<SKSE::StructCompatibility>(
        static_cast<std::uint32_t>(SKSE::StructCompatibility::Independent) |
        static_cast<std::uint32_t>(SKSE::PluginVersionData::kVersionIndependentEx_AddressLibraryV5));
}

// The version numbers come from Version.h so that project(... VERSION ...) in
// CMakeLists.txt stays the single source of truth.
SKSEPluginInfo(
    .Version = REL::Version{
        SoulLedger::Version::kMajor,
        SoulLedger::Version::kMinor,
        SoulLedger::Version::kPatch,
        0 },
    .Name = SoulLedger::Version::kProjectName,
    .Author = "Awrawra"sv,
    .SupportEmail = ""sv,
    .StructCompatibility = kStructCompatibility,
    .RuntimeCompatibility = SKSE::VersionIndependence::AddressLibrary,
    .MinimumSKSEVersion = REL::Version{ 0, 0, 0, 0 })
