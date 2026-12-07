// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// HotkeyModule.cpp
// Soul Ledger - Engine layer

#include "soulledger/engine/HotkeyModule.h"

#include "soulledger/core/Hotkey.h"
#include "soulledger/engine/AppConfig.h"
#include "soulledger/engine/PanelModule.h"

#include <SKSEMenuFramework.h>

namespace SoulLedger::Engine::HotkeyModule
{
    namespace
    {
        SKSEMenuFramework::Model::InputEvent* g_hotkeyListener = nullptr;



        std::uint32_t g_heldModifiers = Core::HotkeyModifier::kNone;



        bool g_capturingHotkey = false;

        bool __stdcall OnInput(RE::InputEvent* a_event)
        {
            if (!a_event) {
                return false;
            }
            if (a_event->GetDevice() != RE::INPUT_DEVICE::kKeyboard) {
                return false;
            }

            auto* button = a_event->AsButtonEvent();
            if (!button) {
                return false;
            }



            if (const auto modBit = Core::ModifierBitForScanCode(button->GetIDCode());
                modBit != Core::HotkeyModifier::kNone) {
                if (button->IsUp()) {
                    g_heldModifiers &= ~modBit;
                } else if (button->IsPressed()) {
                    g_heldModifiers |= modBit;
                }
            }



            auto* ui = RE::UI::GetSingleton();
            if (ui && ui->IsMenuOpen(RE::Console::MENU_NAME)) {
                return false;
            }

            if (!button->IsDown()) {
                return false;
            }



            if (g_capturingHotkey) {
                const auto code = button->GetIDCode();
                if (code == 0x01) {
                    spdlog::info("HotkeyModule: hotkey rebind cancelled (Esc pressed).");
                    g_capturingHotkey = false;
                } else if (Core::IsModifierScanCode(code)) {
                    // Still waiting for the real key - do not finalize yet.
                } else {
                    auto& config = AppConfig::GetMutable();
                    config.hotkeys.openPanel = code;
                    config.hotkeys.openPanelModifiers = g_heldModifiers;
                    spdlog::info(
                        "HotkeyModule: panel hotkey rebound to scan code {:#04x} (modifiers {:#03x}).",
                        code, g_heldModifiers);
                    g_capturingHotkey = false;
                }
                return true;  // consume - this keypress was for the rebind UI, not gameplay
            }

            if (button->GetIDCode() != AppConfig::Get().hotkeys.openPanel ||
                !Core::ModifiersSatisfied(AppConfig::Get().hotkeys.openPanelModifiers, g_heldModifiers)) {
                return false;
            }

            const bool arcaneEnchanterOpen = IsArcaneEnchanterOpen();
            spdlog::info("HotkeyModule: hotkey_open_panel pressed - Arcane Enchanter open: {}",
                arcaneEnchanterOpen);



            if (arcaneEnchanterOpen) {
                PanelModule::Toggle();
            }

            return true;  // consume the key so it doesn't also act in-game
        }
    }

    RE::CraftingSubMenus::EnchantConstructMenu* GetOpenEnchantConstructMenu()
    {
        auto* ui = RE::UI::GetSingleton();
        if (!ui || !ui->IsMenuOpen(RE::CraftingMenu::MENU_NAME)) {
            return nullptr;
        }

        const auto menu = ui->GetMenu<RE::CraftingMenu>();
        if (!menu) {
            return nullptr;
        }

        auto* subMenu = menu->GetCraftingSubMenu();
        if (!subMenu) {
            return nullptr;
        }



        return skyrim_cast<RE::CraftingSubMenus::EnchantConstructMenu*>(subMenu);
    }

    bool IsArcaneEnchanterOpen()
    {
        return GetOpenEnchantConstructMenu() != nullptr;
    }

    void OnDataLoaded()
    {
        if (!SKSEMenuFramework::IsInstalled()) {
            spdlog::warn("HotkeyModule: SKSE Menu Framework not installed - hotkey will not be available "
                         "this session (Docs/VERIFY.md V001).");
            return;
        }

        g_hotkeyListener = SKSEMenuFramework::AddInputEvent(&OnInput);
        spdlog::info("HotkeyModule: hotkey listener registered (scan code {:#04x}).",
            AppConfig::Get().hotkeys.openPanel);
    }

    void BeginHotkeyCapture() { g_capturingHotkey = true; }

    void CancelHotkeyCapture() { g_capturingHotkey = false; }

    bool IsCapturingHotkey() { return g_capturingHotkey; }
}
