// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
#include "TestFramework.h"
#include "soulledger/core/InventoryUnits.h"
#include "soulledger/core/NameSeed.h"
#include "soulledger/core/NameTemplate.h"
#include "soulledger/engine/NameLog.h"

#include <limits>

using namespace SoulLedger::Core;
namespace NameLog = SoulLedger::Engine::NameLog;

SL_TEST(NameSeed_AutomaticCacheKeepsLabelButUsesBaseForTheTemplate)
{
    const std::optional<TextNameData> cached{ { "Iron Sword (Epic)", -1, 0, 1.5f } };
    const auto name = ResolveNameSeed("Iron Sword", cached);
    SL_CHECK(name.has_value());
    SL_CHECK_EQ(name->label, std::string{ "Iron Sword (Epic)" });
    SL_CHECK_EQ(name->seed, std::string{ "Iron Sword" });
    SL_CHECK_EQ(RenderNameTemplate("{item} of {enchantment}", { name->seed, "Fire Damage" }),
        std::string{ "Iron Sword of Fire Damage" });
}

SL_TEST(NameSeed_BeforeAndAfterMenuCacheHaveTheSameSeed)
{
    const auto absent = ResolveNameSeed("Iron Sword", std::nullopt);
    const auto empty = ResolveNameSeed("Iron Sword", TextNameData{});
    const auto warm = ResolveNameSeed("Iron Sword", TextNameData{ "Iron Sword (Epic)", -1, 0, 1.5f });
    SL_CHECK(absent.has_value() && empty.has_value() && warm.has_value());
    SL_CHECK_EQ(absent->seed, empty->seed);
    SL_CHECK_EQ(absent->seed, warm->seed);
    SL_CHECK(absent->canOverride && warm->canOverride);
}

SL_TEST(NameSeed_CustomPrefixPreservesAnIntentionalQualityWord)
{
    const std::string custom = "My (Epic) Blade";
    const TextNameData data{ custom + " (Epic)", -2, static_cast<std::uint16_t>(custom.size()), 1.5f };
    const auto name = ResolveNameSeed("Iron Sword", data);
    SL_CHECK(name.has_value());
    SL_CHECK_EQ(name->seed, custom);
    SL_CHECK_EQ(name->label, data.displayName);
    SL_CHECK_EQ(RenderNameTemplate("{item} (Epic) #{n}", { name->seed, "", "", 2 }),
        std::string{ "My (Epic) Blade (Epic) #2" });
}

SL_TEST(NameSeed_CustomLengthIsBytesAndNeverCutsAMultibyteCharacter)
{
    const std::string custom = "L\xC3\xA2mina \xF0\x9F\x94\xA5";
    TextNameData data{ custom + " (Legendary)", -2, static_cast<std::uint16_t>(custom.size()), 1.5f };
    const auto name = ResolveNameSeed("Espada", data);
    SL_CHECK(name.has_value());
    SL_CHECK_EQ(name->seed, custom);
    data.customNameLength = 2;  // Inside the two-byte character.
    SL_CHECK(!ResolveNameSeed("Espada", data));
    data.customNameLength = static_cast<std::uint16_t>(custom.size() - 1);
    SL_CHECK(!ResolveNameSeed("Espada", data));
}

SL_TEST(NameSeed_LocalizedAutomaticDecorationIsNotParsed)
{
    const std::string base = "Espada de a\xC3\xA7o";
    const auto name = ResolveNameSeed(base, TextNameData{ base + " (\xC3\x89pica)", -1, 0, 1.5f });
    SL_CHECK(name.has_value());
    SL_CHECK_EQ(name->seed, base);
}

SL_TEST(NameSeed_InvalidCustomMetadataIsRefusedWithoutFallback)
{
    TextNameData data{ "Blade", -2, 6, 1.5f };
    SL_CHECK(!ResolveNameSeed("Iron Sword", data));
    data.displayName = std::string(kMaxCustomNameBytes + 1, 'x');
    data.customNameLength = static_cast<std::uint16_t>(data.displayName.size());
    SL_CHECK(!ResolveNameSeed("Iron Sword", data));
    data = { "Blade", -2, 5, std::numeric_limits<float>::quiet_NaN() };
    SL_CHECK(!ResolveNameSeed("Iron Sword", data));
}

SL_TEST(NameSeed_MessageAndQuestKeepTheirGuardAndIgnoreUndefinedPrefixMetadata)
{
    for (const bool message : { false, true }) {
        const std::optional<TextNameData> data{ { "Owned name (Epic)", -2, 60000, 1.5f, message, !message } };
        const auto before = data;
        const auto name = ResolveNameSeed("Iron Sword", data);
        SL_CHECK(name.has_value());
        SL_CHECK(!name->canOverride);
        SL_CHECK(name->seed.empty());
        SL_CHECK_EQ(name->label, data->displayName);
        SL_CHECK(data == before);
    }
}

SL_TEST(NameSeed_EmptyRepeatedAndCustomTemplatesRetainTheirMeaning)
{
    const auto name = ResolveNameSeed("Iron Sword", std::nullopt);
    NameTokens tokens{ name->seed, "Fire Damage", "petty", 3 };
    SL_CHECK(RenderNameTemplate("", tokens).empty());
    SL_CHECK_EQ(RenderNameTemplate("{item}/{item} [{soul}] #{n}", tokens),
        std::string{ "Iron Sword/Iron Sword [petty] #3" });
    SL_CHECK_EQ(RenderNameTemplate("Epic {foo}", tokens), std::string{ "Epic {foo}" });
}

SL_TEST(NameSeed_ResolutionIsIdempotentAndDoesNotChangeInventoryRevalidation)
{
    const std::optional<TextNameData> text{ { "Blade (Epic)", -2, 5, 1.5f } };
    const auto before = text;
    const auto first = ResolveNameSeed("Iron Sword", text);
    const auto second = ResolveNameSeed("Iron Sword", text);
    SL_CHECK(first == second);
    SL_CHECK(text == before);
    InventoryUnits units;
    const InventoryGroup group{ 100, 1, { { 20, 1, true, "health1.5;name=Blade (Epic);custom5;temper1.5", false, "health1.5" } } };
    SL_CHECK(units.Capture(group));
    const auto id = units.Tokens(100).front();
    SL_CHECK(units.Resolve(id, group).has_value());
    auto changed = group;
    changed.stacks[0].state = "health1.5;name=Blade;custom5;temper1.0";
    SL_CHECK(!units.Resolve(id, changed));
}

SL_TEST(NameSeed_OverrideLimitRefusesRatherThanTruncates)
{
    const std::string boundary(kMaxCustomNameBytes, 'x');
    SL_CHECK(ValidOverrideName(boundary));
    SL_CHECK(!ValidOverrideName(boundary + 'x'));
    const std::string multi = std::string(kMaxCustomNameBytes - 2, 'x') + "\xC3\xA9";
    SL_CHECK(ValidOverrideName(multi));
    SL_CHECK(!ValidOverrideName(multi + 'x'));
    SL_CHECK(!ValidOverrideName(std::string{ "A\0B", 3 }));
    const auto custom = ResolveNameSeed("base", TextNameData{ boundary + " (Epic)", -2, 259, 1.5f });
    SL_CHECK(custom.has_value());
    SL_CHECK_EQ(custom->seed, boundary);
}

SL_TEST(NameSeed_RejectsOverlongSurrogateAndOutOfRangeUtf8)
{
    for (const std::string bad : { "\xC0\xAF", "\xED\xA0\x80", "\xF4\x90\x80\x80", "\x80", "\xE2\x82" }) {
        SL_CHECK(!ValidNameText(bad));
    }
    SL_CHECK(ValidNameText("\xE2\x82\xAC\xF4\x8F\xBF\xBF"));
}

SL_TEST(NameLog_CopiesAllMetadataAndEscapesMultilineFields)
{
    const std::optional<TextNameData> text{ { "Blade \"x\"\n(Epic)", -2, 9, 1.5f } };
    const auto line = NameLog::Input(7, 8, 1.5f, text->displayName, "Blade", true,
        "{item}\\{n}\n", "Blade\\1\n", "Iron Sword", text);
    for (const auto part : { "event=name_input unit=7 gem_unit=8 health=1.5", "seed=\"Blade\"",
            "ownerInstance=-2 customNameLength=9 temperFactor=1.5", "displayName=", "can_override=true", "message=false quest=false" }) {
        SL_CHECK(line.find(part) != std::string::npos);
    }
    SL_CHECK(line.find('\n') == std::string::npos);
    SL_CHECK(line.find("\\u000a") != std::string::npos);
    SL_CHECK(line.find("\\\"x\\\"") != std::string::npos);
    SL_CHECK(line.find("\\\\") != std::string::npos);
}

SL_TEST(NameLog_AbsentTextHasNullFieldsAndProtectedNameHasNoRenderedOverride)
{
    const auto absent = NameLog::Metadata("base", std::nullopt);
    SL_CHECK(absent.find("text_present=false ownerInstance=null customNameLength=null temperFactor=null displayName=null message=null quest=null") != std::string::npos);
    const auto line = NameLog::Input(1, 2, 1.5f, "Quest name", "", false, "{item}", "",
        "base", TextNameData{ "Quest name", -2, 0, 1.5f, false, true });
    SL_CHECK(line.find("rendered=\"\" can_override=false") != std::string::npos);
    SL_CHECK(line.find("message=false quest=true") != std::string::npos);
    SL_CHECK_EQ(NameLog::Quote(std::string{ "\xFF", 1 }), std::string{ "\"\\u00ff\"" });
}
