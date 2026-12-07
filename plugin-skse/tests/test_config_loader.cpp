// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#include "TestFramework.h"
#include "soulledger/core/ConfigLoader.h"

using namespace SoulLedger::Core;

SL_TEST(ConfigLoader_EmptyText_ProducesDefaultsWithNoWarnings)
{
	const ConfigLoadResult result = LoadConfigFromToml("");

	SL_CHECK(result.warnings.empty());
	SL_CHECK(result.config.allocation.policy == AllocationPolicyKind::SmallestSufficient);
	SL_CHECK(result.config.allocation.reserveReusable == true);


	SL_CHECK_EQ(result.config.allocation.excludedSizes.size(), std::size_t{ 1 });
	SL_CHECK(result.config.allocation.excludedSizes[0] == SoulSize::BlackSoulGem);
	SL_CHECK_NEAR(result.config.queue.delaySeconds, 0.35, 1e-9);
	SL_CHECK(result.config.logging.level == "info");
	SL_CHECK(result.config.features.reuseDynamicEnchantment == false);


	SL_CHECK(result.config.features.enableExecution == true);
}

SL_TEST(ConfigLoader_FullValidFile_ReadsEveryField)
{
	const std::string text =
		"[hotkeys]\n"
		"open_panel = 35\n"
		"open_panel_modifiers = 3\n"
		"confirm = 28\n"
		"cancel = 1\n"
		"[allocation]\n"
		"policy = \"largest_first\"\n"
		"excluded_sizes = [\"petty\"]\n"
		"exact_size = \"grand\"\n"
		"custom_order = [\"grand\", \"petty\"]\n"
		"reserve_reusable = false\n"
		"[naming]\n"
		"template = \"{item} [{soul}]\"\n"
		"[queue]\n"
		"delay_seconds = 0.5\n"
		"pause_on_save = false\n"
		"pause_on_menu_exit = false\n"
		"[ui]\n"
		"initial_category = \"shield\"\n"
		"group_by_type = false\n"
		"show_preview = false\n"
		"[features]\n"
		"reuse_dynamic_enchantment = true\n"
		"enable_execution = true\n"
		"[logging]\n"
		"level = \"trace\"\n";

	const ConfigLoadResult result = LoadConfigFromToml(text);

	SL_CHECK(result.warnings.empty());
	SL_CHECK_EQ(result.config.hotkeys.openPanel, std::uint32_t{ 35 });
	SL_CHECK_EQ(result.config.hotkeys.openPanelModifiers, std::uint32_t{ 3 });
	SL_CHECK(result.config.allocation.policy == AllocationPolicyKind::LargestFirst);
	SL_CHECK_EQ(result.config.allocation.excludedSizes.size(), std::size_t{ 1 });
	SL_CHECK(result.config.allocation.excludedSizes[0] == SoulSize::Petty);
	SL_CHECK(result.config.allocation.exactSize == SoulSize::Grand);
	SL_CHECK_EQ(result.config.allocation.customOrder.size(), std::size_t{ 2 });
	SL_CHECK(result.config.allocation.reserveReusable == false);
	SL_CHECK(result.config.naming.templateText == "{item} [{soul}]");
	SL_CHECK_NEAR(result.config.queue.delaySeconds, 0.5, 1e-9);
	SL_CHECK(result.config.queue.pauseOnSave == false);
	SL_CHECK(result.config.ui.initialCategory == Category::Shield);
	SL_CHECK(result.config.ui.groupByType == false);
	SL_CHECK(result.config.features.reuseDynamicEnchantment == true);
	SL_CHECK(result.config.features.enableExecution == true);
	SL_CHECK(result.config.logging.level == "trace");
}

SL_TEST(ConfigLoader_MissingKeys_FallBackToDefaultsSilently)
{
	const ConfigLoadResult result = LoadConfigFromToml("[logging]\nlevel = \"debug\"\n");

	SL_CHECK(result.warnings.empty());
	SL_CHECK(result.config.logging.level == "debug");
	SL_CHECK(result.config.allocation.policy == AllocationPolicyKind::SmallestSufficient);
}

SL_TEST(ConfigLoader_WrongTypeForKey_WarnsAndUsesDefault)
{
	// delay_seconds given as a bool instead of a number.
	const ConfigLoadResult result = LoadConfigFromToml("[queue]\ndelay_seconds = true\n");

	SL_CHECK(result.warnings.size() >= 1);
	SL_CHECK_NEAR(result.config.queue.delaySeconds, 0.35, 1e-9);
}

SL_TEST(ConfigLoader_UnknownEnumValue_WarnsAndUsesDefault)
{
	const ConfigLoadResult result = LoadConfigFromToml("[allocation]\npolicy = \"not_a_real_policy\"\n");

	SL_CHECK(result.warnings.size() >= 1);
	SL_CHECK(result.config.allocation.policy == AllocationPolicyKind::SmallestSufficient);
}

SL_TEST(ConfigLoader_CorruptedText_NeverCrashesAndFallsBackToDefaults)
{
	const std::string garbage = "this is not }}}} valid [[[ toml at all\n=== \n[[[broken";

	const ConfigLoadResult result = LoadConfigFromToml(garbage);

	SL_CHECK(result.warnings.empty() == false);
	SL_CHECK(result.config.allocation.policy == AllocationPolicyKind::SmallestSufficient);
	SL_CHECK_NEAR(result.config.queue.delaySeconds, 0.35, 1e-9);
}

SL_TEST(ConfigLoader_NegativeDelaySeconds_ClampedToMinimum)
{
	const ConfigLoadResult result = LoadConfigFromToml("[queue]\ndelay_seconds = -5.0\n");

	SL_CHECK(result.config.queue.delaySeconds >= 0.001);
}



SL_TEST(ConfigLoader_SerializeThenParse_DefaultConfig_RoundTrips)
{
	const Config original;

	const std::string text = SerializeConfigToToml(original);
	const ConfigLoadResult result = LoadConfigFromToml(text);

	SL_CHECK(result.warnings.empty());
	SL_CHECK_EQ(result.config.hotkeys.openPanel, original.hotkeys.openPanel);
	SL_CHECK_EQ(result.config.hotkeys.openPanelModifiers, original.hotkeys.openPanelModifiers);
	SL_CHECK_EQ(result.config.hotkeys.confirm, original.hotkeys.confirm);
	SL_CHECK_EQ(result.config.hotkeys.cancel, original.hotkeys.cancel);
	SL_CHECK(result.config.allocation.policy == original.allocation.policy);
	SL_CHECK(result.config.allocation.reserveReusable == original.allocation.reserveReusable);


	SL_CHECK_EQ(result.config.allocation.excludedSizes.size(), original.allocation.excludedSizes.size());
	SL_CHECK(result.config.allocation.excludedSizes == original.allocation.excludedSizes);
	SL_CHECK(result.config.naming.templateText == original.naming.templateText);
	SL_CHECK_NEAR(result.config.queue.delaySeconds, original.queue.delaySeconds, 1e-9);
	SL_CHECK(result.config.queue.pauseOnSave == original.queue.pauseOnSave);
	SL_CHECK(result.config.ui.initialCategory == original.ui.initialCategory);
	SL_CHECK(result.config.features.reuseDynamicEnchantment == original.features.reuseDynamicEnchantment);
	SL_CHECK(result.config.features.enableExecution == original.features.enableExecution);
	SL_CHECK(result.config.logging.level == original.logging.level);
}

SL_TEST(ConfigLoader_SerializeThenParse_NonDefaultValues_RoundTrip)
{
	Config original;
	original.hotkeys.openPanel = 0x26;
	original.hotkeys.openPanelModifiers = HotkeyModifier::kShift | HotkeyModifier::kAlt;
	original.allocation.policy = AllocationPolicyKind::Custom;
	original.allocation.excludedSizes = { SoulSize::Petty, SoulSize::Grand, SoulSize::BlackSoulGem };
	original.allocation.customOrder = { SoulSize::Grand, SoulSize::Common };
	original.allocation.reserveReusable = false;
	original.naming.templateText = "{item} \"quoted\" [{soul}]";
	original.queue.delaySeconds = 1.25;
	original.features.enableExecution = true;
	original.logging.level = "trace";

	const std::string text = SerializeConfigToToml(original);
	const ConfigLoadResult result = LoadConfigFromToml(text);

	SL_CHECK(result.warnings.empty());
	SL_CHECK_EQ(result.config.hotkeys.openPanel, original.hotkeys.openPanel);
	SL_CHECK_EQ(result.config.hotkeys.openPanelModifiers, original.hotkeys.openPanelModifiers);
	SL_CHECK(result.config.allocation.policy == AllocationPolicyKind::Custom);
	SL_CHECK_EQ(result.config.allocation.excludedSizes.size(), std::size_t{ 3 });
	SL_CHECK(result.config.allocation.excludedSizes == original.allocation.excludedSizes);
	SL_CHECK_EQ(result.config.allocation.customOrder.size(), std::size_t{ 2 });
	SL_CHECK(result.config.allocation.reserveReusable == false);
	SL_CHECK(result.config.naming.templateText == original.naming.templateText);
	SL_CHECK_NEAR(result.config.queue.delaySeconds, 1.25, 1e-9);
	SL_CHECK(result.config.features.enableExecution == true);
	SL_CHECK(result.config.logging.level == "trace");
}




namespace
{
	bool Contains(const std::string& a_haystack, const std::string& a_needle)
	{
		return a_haystack.find(a_needle) != std::string::npos;
	}

	std::size_t CountOf(const std::string& a_haystack, const std::string& a_needle)
	{
		std::size_t count = 0;
		std::size_t at = a_haystack.find(a_needle);
		while (at != std::string::npos) {
			++count;
			at = a_haystack.find(a_needle, at + a_needle.size());
		}
		return count;
	}
}

SL_TEST(Preserve_KeepsCommentsAndOnlyChangesTheValue)
{
	const std::string existing =
		"# SoulLedger.toml\n"
		"# Hand written header nobody should lose.\n"
		"\n"
		"[hotkeys]\n"
		"# DirectInput scan codes. L = open panel.\n"
		"open_panel = 38\n"
		"confirm = 28\n";

	Config config;
	config.hotkeys.openPanel = 31;

	const std::string out = SerializeConfigPreservingComments(config, existing);

	SL_CHECK(Contains(out, "# Hand written header nobody should lose."));
	SL_CHECK(Contains(out, "# DirectInput scan codes. L = open panel."));
	SL_CHECK(Contains(out, "open_panel = 31"));
	SL_CHECK(!Contains(out, "open_panel = 38"));
	// The blank line between header and section survives too.
	SL_CHECK(Contains(out, "lose.\n\n[hotkeys]"));
}

SL_TEST(Preserve_KeepsUnknownKeysAndPlayerComments)
{
	const std::string existing =
		"[hotkeys]\n"
		"open_panel = 38  # my favourite key\n"
		"some_future_key = 7\n"
		"# a comment the player wrote\n";

	Config config;
	config.hotkeys.openPanel = 50;

	const std::string out = SerializeConfigPreservingComments(config, existing);

	SL_CHECK(Contains(out, "open_panel = 50"));
	SL_CHECK(Contains(out, "# my favourite key"));
	SL_CHECK(Contains(out, "some_future_key = 7"));
	SL_CHECK(Contains(out, "# a comment the player wrote"));
}

SL_TEST(Preserve_MissingKeyIsAppendedInsideItsOwnSection)
{
	// [hotkeys] has no "cancel" line, and [logging] comes after it. The
	// appended key must land in [hotkeys], never after [logging].
	const std::string existing =
		"[hotkeys]\n"
		"open_panel = 38\n"
		"\n"
		"[logging]\n"
		"level = \"info\"\n";

	Config config;
	config.hotkeys.cancel = 1;

	const std::string out = SerializeConfigPreservingComments(config, existing);

	const std::size_t cancelAt = out.find("cancel = 1");
	const std::size_t loggingAt = out.find("[logging]");
	SL_CHECK(cancelAt != std::string::npos);
	SL_CHECK(loggingAt != std::string::npos);
	SL_CHECK(cancelAt < loggingAt);

	// And it must parse back to the same value.
	const ConfigLoadResult reread = LoadConfigFromToml(out);
	SL_CHECK_EQ(reread.config.hotkeys.cancel, std::uint32_t{ 1 });
}

SL_TEST(Preserve_MissingSectionIsAppendedWithItsHeader)
{
	const std::string existing =
		"[hotkeys]\n"
		"open_panel = 38\n";

	Config config;
	config.logging.level = "debug";

	const std::string out = SerializeConfigPreservingComments(config, existing);

	SL_CHECK(Contains(out, "[logging]"));
	SL_CHECK(Contains(out, "level = \"debug\""));
	SL_CHECK_EQ(CountOf(out, "[logging]"), std::size_t{ 1 });

	const ConfigLoadResult reread = LoadConfigFromToml(out);
	SL_CHECK(reread.config.logging.level == "debug");
}

SL_TEST(Preserve_EmptyExistingFileFallsBackToFullTemplate)
{
	Config config;
	const std::string out = SerializeConfigPreservingComments(config, "");

	SL_CHECK(out == SerializeConfigToToml(config));
	SL_CHECK(Contains(out, "[hotkeys]"));
	SL_CHECK(Contains(out, "[logging]"));
}

SL_TEST(Preserve_CrlfFileStaysCrlf)
{
	const std::string existing =
		"[hotkeys]\r\n"
		"open_panel = 38\r\n";

	Config config;
	config.hotkeys.openPanel = 42;

	const std::string out = SerializeConfigPreservingComments(config, existing);

	SL_CHECK(Contains(out, "open_panel = 42\r\n"));
	// No bare LF introduced anywhere.
	SL_CHECK_EQ(CountOf(out, "\n"), CountOf(out, "\r\n"));
}

SL_TEST(Preserve_RoundTripsEveryFieldThroughAnExistingFile)
{
	Config original;
	original.hotkeys.openPanel = 31;
	original.hotkeys.openPanelModifiers = 2;
	original.allocation.policy = AllocationPolicyKind::Custom;
	original.allocation.excludedSizes = { SoulSize::Petty, SoulSize::Grand };
	original.allocation.customOrder = { SoulSize::Grand, SoulSize::Common };
	original.allocation.reserveReusable = false;
	original.naming.templateText = "{item} \"quoted\" [{soul}]";
	original.queue.delaySeconds = 1.25;
	original.ui.groupByType = false;
	original.features.enableExecution = false;
	original.logging.level = "trace";

	// Start from the shipped template, so every key already exists.
	const std::string existing = SerializeConfigToToml(Config{});
	const std::string out = SerializeConfigPreservingComments(original, existing);

	const ConfigLoadResult result = LoadConfigFromToml(out);
	SL_CHECK(result.warnings.empty());
	SL_CHECK_EQ(result.config.hotkeys.openPanel, original.hotkeys.openPanel);
	SL_CHECK_EQ(result.config.hotkeys.openPanelModifiers, original.hotkeys.openPanelModifiers);
	SL_CHECK(result.config.allocation.policy == AllocationPolicyKind::Custom);
	SL_CHECK(result.config.allocation.excludedSizes == original.allocation.excludedSizes);
	SL_CHECK(result.config.allocation.customOrder == original.allocation.customOrder);
	SL_CHECK(result.config.allocation.reserveReusable == false);
	SL_CHECK(result.config.naming.templateText == original.naming.templateText);
	SL_CHECK_NEAR(result.config.queue.delaySeconds, 1.25, 1e-9);
	SL_CHECK(result.config.ui.groupByType == false);
	SL_CHECK(result.config.features.enableExecution == false);
	SL_CHECK(result.config.logging.level == "trace");
}

SL_TEST(Preserve_AgreesWithSerializeConfigToToml_NoSilentDivergence)
{
	// The two writers render the same values from two separate code paths.
	// If they ever disagree, the file written by Save stops matching the
	// shipped template and nobody notices - this is the guard for that.
	Config config;
	config.hotkeys.openPanel = 38;
	config.allocation.excludedSizes = { SoulSize::BlackSoulGem };
	config.naming.templateText = "{item} of {enchantment}";
	config.queue.delaySeconds = 0.35;

	const std::string fromTemplate = SerializeConfigToToml(config);
	const std::string fromPreserve = SerializeConfigPreservingComments(config, fromTemplate);

	// Feeding the template through the preserving writer must be a no-op:
	// same values, same comments, same bytes.
	SL_CHECK(fromPreserve == fromTemplate);
}
