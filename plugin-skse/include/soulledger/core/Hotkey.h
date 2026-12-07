// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#pragma once

#include <cstdint>
#include <string>

namespace SoulLedger::Core::HotkeyModifier
{
	constexpr std::uint32_t kNone = 0;
	constexpr std::uint32_t kShift = 1u << 0;
	constexpr std::uint32_t kCtrl = 1u << 1;
	constexpr std::uint32_t kAlt = 1u << 2;
	constexpr std::uint32_t kAll = kShift | kCtrl | kAlt;
}

namespace SoulLedger::Core
{
	// kNone if a_code is not one of the Shift/Ctrl/Alt scan codes (either
	// side). Left/Right variants of the same modifier share one bit.
	std::uint32_t ModifierBitForScanCode(std::uint32_t a_code);

	bool IsModifierScanCode(std::uint32_t a_code);

	// a_requiredMask == kNone always matches, regardless of a_heldMask -
	// this is what keeps every hotkey that has never been rebound with a
	// modifier working exactly as before this feature existed. When a
	// modifier IS configured, only that/those bit(s) are checked; a
	// modifier not in a_requiredMask is not checked either way (so a
	// Ctrl-only bind still fires even if Shift also happens to be held).
	bool ModifiersSatisfied(std::uint32_t a_requiredMask, std::uint32_t a_heldMask);

	// "Ctrl+Shift+" (fixed Ctrl/Alt/Shift order regardless of capture
	// order, so the same combo always displays identically). Empty string
	// for kNone.
	std::string ModifierPrefix(std::uint32_t a_mask);

	// Human-readable label for a DirectInput scan code (set 1 / DIK_*), so
	// the settings page never forces the player to memorize hex. nullptr
	// for anything not in the table (caller falls back to showing the hex
	// value itself).
	const char* ScanCodeName(std::uint32_t a_code);
}
