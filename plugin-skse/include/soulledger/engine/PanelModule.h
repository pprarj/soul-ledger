// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#pragma once

namespace SoulLedger::Engine::PanelModule
{
	// Registers the window via SKSEMenuFramework::AddWindow. Call once, from
	// the SKSE kDataLoaded message (same convention as HotkeyModule).
	// No-op (logs a warning) if SKSEMenuFramework is not installed.
	void OnDataLoaded();



	void Toggle();



	void PauseQueueForSave();
	void ResetForLoad();
	void CompleteLoad();
}
