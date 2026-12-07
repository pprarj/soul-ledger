// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// test_hotkey.cpp
// Soul Ledger - Core layer unit tests.
//
// Scan codes below (0x1D/0x9D Ctrl, 0x2A/0x36 Shift, 0x38/0xB8 Alt, 0x26 L)
// match plugin-skse/extern/commonlibsse-ng/include/REX/W32/DINPUT.h's DIK_*
// enum (confirmed this session, see src/core/Hotkey.cpp's header comment).

#include "TestFramework.h"
#include "soulledger/core/Hotkey.h"

using namespace SoulLedger::Core;

SL_TEST(Hotkey_ModifierBitForScanCode_RecognizesBothSides)
{
	SL_CHECK(ModifierBitForScanCode(0x1D) == HotkeyModifier::kCtrl);
	SL_CHECK(ModifierBitForScanCode(0x9D) == HotkeyModifier::kCtrl);
	SL_CHECK(ModifierBitForScanCode(0x2A) == HotkeyModifier::kShift);
	SL_CHECK(ModifierBitForScanCode(0x36) == HotkeyModifier::kShift);
	SL_CHECK(ModifierBitForScanCode(0x38) == HotkeyModifier::kAlt);
	SL_CHECK(ModifierBitForScanCode(0xB8) == HotkeyModifier::kAlt);
	SL_CHECK(ModifierBitForScanCode(0x26) == HotkeyModifier::kNone);  // "L" is not a modifier
}

SL_TEST(Hotkey_IsModifierScanCode_MatchesModifierBit)
{
	SL_CHECK(IsModifierScanCode(0x1D) == true);
	SL_CHECK(IsModifierScanCode(0x26) == false);
}

SL_TEST(Hotkey_ModifiersSatisfied_NoneRequiredAlwaysMatches)
{
	SL_CHECK(ModifiersSatisfied(HotkeyModifier::kNone, HotkeyModifier::kNone) == true);
	SL_CHECK(ModifiersSatisfied(HotkeyModifier::kNone, HotkeyModifier::kShift | HotkeyModifier::kCtrl) == true);
}

SL_TEST(Hotkey_ModifiersSatisfied_RequiredBitsMustAllBeHeld)
{
	const auto required = HotkeyModifier::kShift | HotkeyModifier::kCtrl;
	SL_CHECK(ModifiersSatisfied(required, HotkeyModifier::kShift | HotkeyModifier::kCtrl) == true);
	SL_CHECK(ModifiersSatisfied(required, HotkeyModifier::kShift) == false);
	// An extra held modifier not part of the required mask does not break the match.
	SL_CHECK(ModifiersSatisfied(required, HotkeyModifier::kShift | HotkeyModifier::kCtrl | HotkeyModifier::kAlt) == true);
}

SL_TEST(Hotkey_ModifierPrefix_FixedOrderRegardlessOfInputOrder)
{
	SL_CHECK(ModifierPrefix(HotkeyModifier::kNone) == "");
	SL_CHECK(ModifierPrefix(HotkeyModifier::kShift) == "Shift+");
	SL_CHECK(ModifierPrefix(HotkeyModifier::kShift | HotkeyModifier::kCtrl | HotkeyModifier::kAlt) == "Ctrl+Alt+Shift+");
}

SL_TEST(Hotkey_ScanCodeName_KnownAndUnknownCodes)
{
	const char* nameL = ScanCodeName(0x26);
	SL_CHECK(nameL != nullptr);
	SL_CHECK(std::string(nameL) == "L");

	SL_CHECK(ScanCodeName(0xFF) == nullptr);
}
