// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#pragma once

namespace RE::CraftingSubMenus
{
    class EnchantConstructMenu;
}

namespace SoulLedger::Engine::HotkeyModule
{


    void OnDataLoaded();



    RE::CraftingSubMenus::EnchantConstructMenu* GetOpenEnchantConstructMenu();



    bool IsArcaneEnchanterOpen();



    void BeginHotkeyCapture();
    void CancelHotkeyCapture();
    bool IsCapturingHotkey();
}
