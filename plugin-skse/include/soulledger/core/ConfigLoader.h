// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#pragma once

#include "Config.h"

#include <string>
#include <vector>

namespace SoulLedger::Core
{
	struct ConfigLoadResult
	{
		Config config;
		std::vector<std::string> warnings;
	};

	// Never throws, never partially-constructs an invalid Config - on any
	// parse/validation failure the affected field falls back to its default
	// and a warning is appended. Safe to call with an empty string (missing
	// file case): returns Config{} defaults with no warnings.
	ConfigLoadResult LoadConfigFromToml(const std::string& a_tomlText);



	std::string SerializeConfigToToml(const Config& a_config);



	std::string SerializeConfigPreservingComments(const Config& a_config,
		const std::string& a_existingToml);
}
