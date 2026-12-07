// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
#pragma once

#include <SKSEMenuFramework.h>
#include <algorithm>
#include "soulledger/ui/ListViewport.h"
#include "soulledger/ui/CompactLayout.h"

namespace SoulLedger::UI::Workshop
{
    namespace Im = ImGuiMCP;

    inline float Unit() { return (std::max)(1.f, Im::GetFontSize()); }

    inline float RowsHeight(float content, float budget)
    {
        return CompactLayout::ListHeight(content, Im::GetStyle()->WindowPadding.y,
            Im::GetFrameHeightWithSpacing(), budget);
    }

    inline void ContinueRow(float width)
    {
        Im::SameLine();
        if (Im::GetContentRegionAvail().x < width) Im::NewLine();
    }

    inline void ContinueButton(const char* label)
    {
        ContinueRow(Im::CalcTextSize(label, nullptr, true).x + 2 * Im::GetStyle()->FramePadding.x);
    }

    inline float ChoiceHeight(const char* text, float width)
    {
        const auto* style = Im::GetStyle();
        const float textWidth = (std::max)(1.f, width - 2 * style->WindowPadding.x -
            style->ScrollbarSize - Im::GetFrameHeight() - style->ItemSpacing.x);
        return (std::max)(Im::GetFrameHeight(),
            Im::CalcTextSize(text, nullptr, false, textWidth).y + style->FramePadding.y) + style->ItemSpacing.y;
    }



    class Theme final
    {
    public:
        Theme()
        {
            const Im::ImVec4 background(21 / 255.f, 26 / 255.f, 42 / 255.f, 1);
            const Im::ImVec4 surface(28 / 255.f, 36 / 255.f, 56 / 255.f, 1);
            const Im::ImVec4 inset(17 / 255.f, 23 / 255.f, 37 / 255.f, 1);
            const Im::ImVec4 border(52 / 255.f, 61 / 255.f, 89 / 255.f, 1);
            const Im::ImVec4 accent(171 / 255.f, 164 / 255.f, 227 / 255.f, 1);
            const Im::ImVec4 hover(.30f, .32f, .49f, 1);
            Color(Im::ImGuiCol_WindowBg, background);
            Color(Im::ImGuiCol_ChildBg, surface);
            Color(Im::ImGuiCol_PopupBg, surface);
            Color(Im::ImGuiCol_Text, {233 / 255.f, 237 / 255.f, 247 / 255.f, 1});
            Color(Im::ImGuiCol_TextDisabled, {174 / 255.f, 185 / 255.f, 207 / 255.f, 1});
            Color(Im::ImGuiCol_Border, border);
            Color(Im::ImGuiCol_Separator, border);
            Color(Im::ImGuiCol_FrameBg, inset);
            Color(Im::ImGuiCol_FrameBgHovered, hover);
            Color(Im::ImGuiCol_FrameBgActive, border);
            Color(Im::ImGuiCol_Button, border);
            Color(Im::ImGuiCol_ButtonHovered, hover);
            Color(Im::ImGuiCol_ButtonActive, {.39f, .37f, .58f, 1});
            Color(Im::ImGuiCol_Header, border);
            Color(Im::ImGuiCol_HeaderHovered, hover);
            Color(Im::ImGuiCol_HeaderActive, hover);
            Color(Im::ImGuiCol_CheckMark, accent);
            Color(Im::ImGuiCol_Tab, inset);
            Color(Im::ImGuiCol_TabHovered, hover);
            Color(Im::ImGuiCol_TabActive, border);
            Color(Im::ImGuiCol_TableHeaderBg, inset);
            Color(Im::ImGuiCol_TableBorderStrong, border);
            Color(Im::ImGuiCol_TableBorderLight, border);
            Color(Im::ImGuiCol_TitleBg, inset);
            Color(Im::ImGuiCol_TitleBgActive, background);
            const float u = Unit();
            Im::PushStyleVar(Im::ImGuiStyleVar_WindowPadding, {.65f * u, .5f * u});
            Im::PushStyleVar(Im::ImGuiStyleVar_FramePadding, {.5f * u, .25f * u});
            Im::PushStyleVar(Im::ImGuiStyleVar_ItemSpacing, {.5f * u, .3f * u});
            Im::PushStyleVar(Im::ImGuiStyleVar_CellPadding, {.4f * u, .2f * u});
            Im::PushStyleVar(Im::ImGuiStyleVar_WindowRounding, .5f * u);
            Im::PushStyleVar(Im::ImGuiStyleVar_ChildRounding, .4f * u);
            Im::PushStyleVar(Im::ImGuiStyleVar_FrameRounding, .3f * u);
        }
        ~Theme() { Im::PopStyleVar(7); Im::PopStyleColor(colors_); }
        Theme(const Theme&) = delete;
        Theme& operator=(const Theme&) = delete;
    private:
        void Color(Im::ImGuiCol slot, Im::ImVec4 value) { Im::PushStyleColor(slot, value); ++colors_; }
        int colors_ = 0;
    };

    class Child final
    {
    public:
        Child(const char* id, float height)
        {
            Im::BeginChild(id, {0, height},
                Im::ImGuiChildFlags_Border | Im::ImGuiChildFlags_AlwaysUseWindowPadding);
            Im::PushTextWrapPos(0);
        }
        ~Child() { Im::PopTextWrapPos(); Im::EndChild(); }
        Child(const Child&) = delete;
        Child& operator=(const Child&) = delete;
    };

    class Table final
    {
    public:
        Table(const char* id, int columns, Im::ImGuiTableFlags flags = 0, bool enabled = true)
            : visible(enabled && Im::BeginTable(id, columns, flags)) {}
        ~Table() { if (visible) Im::EndTable(); }
        Table(const Table&) = delete;
        Table& operator=(const Table&) = delete;
        bool visible;
    };

    class Window final
    {
    public:
        Window() { visible = Im::Begin("Soul Ledger##SoulLedgerPanel", nullptr); }
        ~Window() { Im::End(); }
        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;
        bool visible = false;
    };

    // Hidden IDs keep long/localized labels out of the checkbox's unwrapped text.
    inline bool Choice(const char* id, const char* text, bool* selected)
    {
        Im::BeginGroup();
        bool changed = Im::Checkbox(id, selected);
        Im::SameLine();
        Im::TextWrapped("%s", text);
        if (Im::IsItemClicked()) {
            *selected = !*selected;
            changed = true;
        }
        Im::EndGroup();
        return changed;
    }

    inline void Muted(const char* text)
    {
        Im::PushStyleColor(Im::ImGuiCol_Text, {174 / 255.f, 185 / 255.f, 207 / 255.f, 1});
        Im::TextWrapped("%s", text);
        Im::PopStyleColor();
    }

    inline void Heading(const char* text)
    {
        Im::TextColored({171 / 255.f, 164 / 255.f, 227 / 255.f, 1}, "%s", text);
        Im::Separator();
    }

    inline void Field(const char* text) { Im::TextWrapped("%s", text); Im::SetNextItemWidth(-1); }
}
