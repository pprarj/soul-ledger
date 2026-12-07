// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#include "soulledger/engine/PanelModule.h"

#include "soulledger/engine/AppConfig.h"
#include "soulledger/engine/BestEnchantmentLog.h"
#include "soulledger/engine/EnchantExecutor.h"
#include "soulledger/engine/EnchantValue.h"
#include "soulledger/engine/EnchantmentModule.h"
#include "soulledger/engine/HotkeyModule.h"
#include "soulledger/engine/InventoryModule.h"
#include "soulledger/engine/UnitInventory.h"
#include "soulledger/engine/UiStateLog.h"
#include <atomic>
#include "soulledger/engine/Log.h"
#include "soulledger/engine/PanelState.h"
#include "soulledger/engine/SoulGemModule.h"

#include "soulledger/core/Config.h"
#include "soulledger/core/Hotkey.h"
#include "soulledger/core/NameTemplate.h"
#include "soulledger/core/Preview.h"
#include "soulledger/core/Queue.h"

#include <SKSEMenuFramework.h>
#include "soulledger/ui/Workshop.h"

#include <algorithm>
#include <chrono>
#include <format>
#include <future>
#include <string>
#include <vector>

namespace SoulLedger::Engine::PanelModule
{
	namespace
	{
		namespace Workshop = UI::Workshop;
		float g_listHeight = 0;
        bool g_showDetails = false;
        bool g_showHelp = false;
        int g_selectionPane = 0;
        UiStateLog::Tracker g_uiState;
        bool g_captureUiState = false;

        const char* ObserveUiLabel(const char* label)
        {
            if (g_captureUiState) g_uiState.Control(label, ImGuiMCP::GetID(label));
            return label;
        }

        const char* ObserveUiContainer(const char* label, bool table = false)
        {
            if (g_captureUiState) g_uiState.Container(label, ImGuiMCP::GetID(label), table);
            return label;
        }

		SKSEMenuFramework::Model::WindowInterface* g_window = nullptr;
		PanelState g_state;

		struct BestRequest
		{
			BestEnchantmentLog::Request trace;
			RE::CraftingSubMenus::EnchantConstructMenu* menu;
			std::vector<std::uint32_t> targets;
			std::vector<std::uint32_t> enchantments;
			std::uint32_t cap;
			std::future<std::optional<EnchantExecutor::BestSelection>> result;
		};

        struct ScanResult
        {
            UnitInventory::Scan inventory;
            std::vector<Core::EnchantOption> weapons;
            std::vector<Core::EnchantOption> armor;
        };
        struct ScanRequest
        {
            std::uint64_t loadEpoch;
            std::uint64_t panelEpoch;
            RE::GPtr<RE::CraftingMenu> parent;
            RE::GPtr<RE::CraftingSubMenus::EnchantConstructMenu> menu;
            std::future<std::optional<ScanResult>> result;
        };
        std::optional<ScanRequest> g_scan;
        std::string g_scanNotice;
        std::optional<std::future<std::optional<bool>>> g_craft;
        std::atomic_bool g_allowCraft{ false };
        std::atomic_uint64_t g_contextEpoch{ 1 };


        std::atomic_uint64_t g_panelEpoch{ 1 };
        std::atomic_bool g_loading{ false };
        std::uint64_t g_renderEpoch = 1;
        bool QueueBusy();

		std::optional<BestRequest> g_bestRequest;
		std::uint64_t g_nextBestRequestId = 0;

		void LogBestOutcome(const BestEnchantmentLog::Request& a_request, std::string_view a_event,
			std::string_view a_reason)
		{
			if (spdlog::should_log(spdlog::level::debug)) {
				spdlog::debug("{}", BestEnchantmentLog::Outcome(a_request, a_event, a_reason));
			}
		}

		void DiscardBestRequest(std::string_view a_reason)
		{
			if (g_bestRequest) {
				LogBestOutcome(g_bestRequest->trace, "discarded", a_reason);
				g_bestRequest.reset();
			}
		}

        void RequestClose(std::string_view origin)
        {
            if (!g_window || !g_window->IsOpen) return;
            g_allowCraft.store(false);
            const auto panelEpoch = g_panelEpoch.fetch_add(1) + 1;
            DiscardBestRequest("panel_closed");
            g_scan.reset();
            g_scanNotice.clear();
            g_window->IsOpen = false;
            g_captureUiState = false;
            g_uiState.Invalidate();

            try {
                const auto loadEpoch = g_contextEpoch.load();
                if (g_loading.load()) return;
                auto* ui = RE::UI::GetSingleton();
                if (!ui || !ui->IsMenuOpen(RE::CraftingMenu::MENU_NAME)) return;
                const auto menu = ui->GetMenu<RE::CraftingMenu>();
                if (!menu) return;
                RE::GPtr<RE::CraftingSubMenus::EnchantConstructMenu> enchant(
                    skyrim_cast<RE::CraftingSubMenus::EnchantConstructMenu*>(menu->GetCraftingSubMenu()));
                auto* player = RE::PlayerCharacter::GetSingleton();
                if (!enchant || !player) return;
                const auto furniture = player->GetOccupiedFurniture();
                if (!furniture) {
                    spdlog::warn("PanelModule: close - no occupied furniture; native quit not requested.");
                    return;
                }
                const auto tasks = SKSE::GetTaskInterface();
                if (!tasks) {
                    spdlog::error("PanelModule: close - no task interface; exit vanilla manually.");
                    return;
                }
                spdlog::info("PanelModule: close requested ({}) - native exit queued for revalidation.", origin);
                // Retain both refcounted objects; never dereference a saved raw
                // pointer. Equality still is not a native menu-session counter.
                tasks->AddTask([menu, enchant, furniture, panelEpoch, loadEpoch] {
                    try {
                        if (g_loading.load() || loadEpoch != g_contextEpoch.load() || panelEpoch != g_panelEpoch.load()) return;
                        auto* currentUI = RE::UI::GetSingleton();
                        if (!currentUI || !currentUI->IsMenuOpen(RE::CraftingMenu::MENU_NAME)) return;
                        const auto current = currentUI->GetMenu<RE::CraftingMenu>();
                        auto* currentPlayer = RE::PlayerCharacter::GetSingleton();
                        if (!current || current.get() != menu.get() || !currentPlayer ||
                            current->GetCraftingSubMenu() != enchant.get() ||
                            currentPlayer->GetOccupiedFurniture() != furniture) return;
                        if (g_loading.load() || loadEpoch != g_contextEpoch.load() || panelEpoch != g_panelEpoch.load()) return;
                        RE::CraftingMenu::QuitMenu();
                        // QuitMenu queues native UI work; this is not an observed
                        // exit, nor permission to act on a replacement context.
                        spdlog::info("PanelModule: native Arcane Enchanter quit requested.");
                    } catch (const std::exception& error) {
                        spdlog::error("PanelModule: native quit task failed: {}", error.what());
                    } catch (...) {
                        spdlog::error("PanelModule: native quit task failed (unknown exception).");
                    }
                });
            } catch (const std::exception& error) {
                spdlog::error("PanelModule: close scheduling failed: {}. Exit vanilla manually.", error.what());
            } catch (...) {
                spdlog::error("PanelModule: close scheduling failed (unknown exception). Exit vanilla manually.");
            }
        }



		enum class PanelMode
		{
			kMain,
			kSettings
		};
		PanelMode g_mode = PanelMode::kMain;

		// ImGuiMCP::InputText needs a fixed writable buffer. Synced from
		// AppConfig::Get().naming.templateText once (SyncSettingsBuffersOnce)
		// - same one-shot-sync idiom PanelState::nameTemplateBuffer already
		// uses for the per-batch template, kept as a separate buffer on
		// purpose: this one edits the persisted DEFAULT (AppConfig), that
		// one edits the current batch only.
		std::array<char, 256> g_settingsNameTemplateBuffer{};
		bool g_settingsBufferSynced = false;

		void SeedFromConfigOnce()
		{
			if (g_state.hasScanned) {
				return;
			}

			g_state.policy = Core::ToAllocationPolicy(AppConfig::Get().allocation);

			const std::string& templateText = AppConfig::Get().naming.templateText;
			const std::size_t copyLen =
				templateText.size() < g_state.nameTemplateBuffer.size() - 1 ?
					templateText.size() :
					g_state.nameTemplateBuffer.size() - 1;
			g_state.nameTemplateBuffer.fill('\0');
			std::copy_n(templateText.begin(), copyLen, g_state.nameTemplateBuffer.begin());
		}

        void SynchronizeContext()
        {
            const auto epoch = g_contextEpoch.load();
            if (g_renderEpoch == epoch) return;
            g_renderEpoch = epoch;
            DiscardBestRequest("menu_changed");
            g_scan.reset();
            g_scanNotice.clear();
            g_craft.reset();
            g_state.queue = Core::EnchantQueue{};
            g_state.queueActive = false;
            g_state.rawItems.clear();
            g_state.soulGemStock.clear();
            g_state.weaponEnchantments.clear();
            g_state.apparelEnchantments.clear();
            g_state.compatibleEnchantments.clear();
            g_state.ClearTargetSelection();
            g_state.selectedEnchantmentIds.clear();
            g_state.enchantmentFilterDirty = true;
            g_state.hasScanned = false;
        }

        bool ScanContextCurrent(std::uint64_t loadEpoch, std::uint64_t panelEpoch,
            const RE::GPtr<RE::CraftingMenu>& parent,
            const RE::GPtr<RE::CraftingSubMenus::EnchantConstructMenu>& menu)
        {
            if (g_loading.load() || loadEpoch != g_contextEpoch.load() || panelEpoch != g_panelEpoch.load()) return false;
            auto* ui = RE::UI::GetSingleton();
            if (!ui || !ui->IsMenuOpen(RE::CraftingMenu::MENU_NAME)) return false;
            const auto current = ui->GetMenu<RE::CraftingMenu>();
            return current && parent && menu && current.get() == parent.get() &&
                current->GetCraftingSubMenu() == menu.get();
        }

        void Rescan()
        {


            SynchronizeContext();
            if (g_loading.load() || QueueBusy() || g_scan) {
                g_state.lastActionMessage = "Wait for the current operation before refreshing.";
                if (!g_scan) g_scanNotice = g_state.lastActionMessage;
                return;
            }
            DiscardBestRequest("rescan");
            SeedFromConfigOnce();
            g_state.ClearTargetSelection();
            g_state.selectedEnchantmentIds.clear();
            g_state.rawItems.clear();
            g_state.soulGemStock.clear();
            g_state.weaponEnchantments.clear();
            g_state.apparelEnchantments.clear();
            g_state.compatibleEnchantments.clear();
            g_state.enchantmentFilterDirty = true;
            const auto tasks = SKSE::GetTaskInterface();
            if (!tasks) {
                g_state.lastActionMessage = "The UI task service is unavailable.";
                g_scanNotice = g_state.lastActionMessage;
                return;
            }
            auto* ui = RE::UI::GetSingleton();
            const auto parent = ui ? ui->GetMenu<RE::CraftingMenu>() : RE::GPtr<RE::CraftingMenu>{};
            RE::GPtr<RE::CraftingSubMenus::EnchantConstructMenu> menu(parent ?
                skyrim_cast<RE::CraftingSubMenus::EnchantConstructMenu*>(parent->GetCraftingSubMenu()) : nullptr);
            using ScanTask = std::packaged_task<std::optional<ScanResult>()>;
            const auto epoch = g_renderEpoch;
            const auto panelEpoch = g_panelEpoch.load();
            if (!ScanContextCurrent(epoch, panelEpoch, parent, menu)) {
                g_scanNotice = "Arcane Enchanter unavailable. Refresh after opening it.";
                return;
            }
            auto job = std::make_shared<ScanTask>([epoch, panelEpoch, parent, menu]() -> std::optional<ScanResult> {
                if (!ScanContextCurrent(epoch, panelEpoch, parent, menu)) return std::nullopt;
                ScanResult result;
                result.inventory = UnitInventory::Capture(InventoryModule::ScanEnchantableItems());
                result.weapons = EnchantmentModule::ListKnownEnchantments(Core::Category::Weapons);
                result.armor = EnchantmentModule::ListKnownEnchantments(Core::Category::Chest);
                if (!ScanContextCurrent(epoch, panelEpoch, parent, menu)) return std::nullopt;
                return result;
            });
            try {
                g_scan = ScanRequest{epoch, panelEpoch, parent, menu, job->get_future()};
                tasks->AddUITask([job] { (*job)(); });
                g_state.lastActionMessage = "Reading inventory units...";
                g_scanNotice = g_state.lastActionMessage;
            } catch (const std::exception& error) {
                g_scan.reset();
                g_state.lastActionMessage = "Could not schedule the inventory scan.";
                g_scanNotice = g_state.lastActionMessage;
                spdlog::error("PanelModule: scan scheduling failed: {}", error.what());
            }
        }

        void PollScan()
        {
            if (!g_scan) return;
            if (!ScanContextCurrent(g_scan->loadEpoch, g_scan->panelEpoch, g_scan->parent, g_scan->menu)) {
                g_scan.reset();
                g_scanNotice = "Inventory context changed. Refresh to read the current table.";
                return;
            }
            if (g_scan->result.wait_for(std::chrono::seconds{ 0 }) != std::future_status::ready) return;
            try {
                auto completed = g_scan->result.get();
                if (!completed || !ScanContextCurrent(g_scan->loadEpoch, g_scan->panelEpoch, g_scan->parent, g_scan->menu)) {
                    g_scan.reset();
                    g_scanNotice = "Inventory context changed. Refresh to read the current table.";
                    return;
                }
                auto& result = *completed;
                g_state.rawItems = std::move(result.inventory.items);
                g_state.soulGemStock = std::move(result.inventory.gems);
                g_state.weaponEnchantments = std::move(result.weapons);
                g_state.apparelEnchantments = std::move(result.armor);
                g_state.lastActionMessage = std::move(result.inventory.message);
                g_state.hasScanned = true;
                g_state.enchantmentFilterDirty = true;
                g_scanNotice.clear();
                spdlog::info("PanelModule: scan summary - {} enchantable item row(s), {} known weapon enchantment(s), {} known apparel enchantment(s), {} soul gem stock entr(y/ies).",
                    g_state.rawItems.size(), g_state.weaponEnchantments.size(), g_state.apparelEnchantments.size(),
                    g_state.soulGemStock.size());
            } catch (const std::exception& error) {
                g_state.lastActionMessage = "Could not read inventory units.";
                g_scanNotice = g_state.lastActionMessage;
                spdlog::error("PanelModule: inventory snapshot failed: {}", error.what());
            }
            g_scan.reset();
        }

		std::vector<Core::EnchantTarget> GroupedItemsForActiveCategory()
		{
			std::vector<Core::RawEnchantableItem> filtered;
			for (const auto& item : g_state.rawItems) {
				if (item.category == g_state.activeCategory) {
					filtered.push_back(item);
				}
			}
			return Core::GroupByBaseType(filtered);
		}



		void ConsumeOneFromLocalSnapshot(const Core::Pairing& a_pairing)
		{
			for (auto it = g_state.rawItems.begin(); it != g_state.rawItems.end(); ++it) {
				if (it->baseId != a_pairing.targetId) {
					continue;
				}
				std::erase(it->unitIds, a_pairing.unitId);
				if (it->count > 1) {
					--it->count;
				} else {
					g_state.rawItems.erase(it);
					g_state.enchantmentFilterDirty = true;
				}
				return;
			}
		}

		void RenderCategoryTabs()
		{
			if (!ImGuiMCP::BeginTabBar("SoulLedgerCategoryTabs")) {
				return;
			}
			for (std::uint8_t i = 0; i < Core::kCategoryCount; ++i) {
				const auto category = static_cast<Core::Category>(i);
				if (ImGuiMCP::BeginTabItem(ObserveUiLabel(Core::ToString(category)))) {
					g_state.SetCategory(category);
					ImGuiMCP::EndTabItem();
				}
			}
			ImGuiMCP::EndTabBar();
		}

		void RenderItemList(const std::vector<Core::EnchantTarget>& a_grouped, float height)
		{
			const float top = ImGuiMCP::GetCursorPosY();
            ImGuiMCP::TextColored({.67f, .64f, .89f, 1}, "Items (%zu)", a_grouped.size());
            Workshop::ContinueButton("All##SelectAllItems");
			if (ImGuiMCP::Button(ObserveUiLabel("All##SelectAllItems"))) {
				for (const auto& target : a_grouped) {
					if (!g_state.IsSelected(target.id)) {
						g_state.selectedTargetIds.push_back(target.id);
						g_state.enchantmentFilterDirty = true;
					}
				}
			}
			Workshop::ContinueButton("Clear##ClearItemSelection");
            if (ImGuiMCP::Button(ObserveUiLabel("Clear##ClearItemSelection"))) {
				g_state.ClearTargetSelection();
			}

			float content = 0;
            for (const auto& target : a_grouped) {
                const auto label = std::format("{} x{}", target.displayName, target.stackCount);
                content += Workshop::ChoiceHeight(label.c_str(), ImGuiMCP::GetContentRegionAvail().x);
            }
            Workshop::Child list(ObserveUiContainer("SoulLedgerItemList"), Workshop::RowsHeight(content,
                height - (ImGuiMCP::GetCursorPosY() - top)));
			for (const auto& target : a_grouped) {
				bool selected = g_state.IsSelected(target.id);
				const std::string label =
					std::format("{} x{}", target.displayName, target.stackCount);
				const auto id = std::format("##item{}", target.id);
				if (g_captureUiState) {
                    g_uiState.Group(target.id, label, target.stackCount, ImGuiMCP::GetID(id.c_str()), id);
                }
				if (Workshop::Choice(id.c_str(), label.c_str(), &selected)) {
					g_state.ToggleSelected(target.id);
				}
			}
		}

		void RefreshEnchantmentFilter(const std::vector<Core::EnchantTarget>& a_grouped)
		{
			if (!g_state.enchantmentFilterDirty) {
				return;
			}

			std::erase_if(g_state.selectedTargetIds, [&](const auto a_id) {
				return !std::ranges::contains(a_grouped, a_id, &Core::EnchantTarget::id);
			});

			const bool requireAll = !g_state.selectedTargetIds.empty();
			std::vector<std::uint32_t> targetIds = g_state.selectedTargetIds;
			if (!requireAll) {
				targetIds.reserve(a_grouped.size());
				for (const auto& item : a_grouped) {
					targetIds.push_back(item.id);
				}
			}

			g_state.compatibleEnchantments = EnchantmentModule::ListCompatibleEnchantments(
				g_state.KnownEnchantmentsForActiveCategory(), targetIds, requireAll);
			g_state.enchantmentsRemoved = std::erase_if(g_state.selectedEnchantmentIds, [](const auto a_id) {
				return !std::ranges::contains(g_state.compatibleEnchantments, a_id, &Core::EnchantOption::id);
			}) != 0;
			g_state.enchantmentFilterDirty = false;
		}

		std::optional<Core::Pairing> FirstCheckedPairing(const Core::PreviewResult& a_preview)
		{
			if (g_state.selectedTargetIds.empty()) {
				return std::nullopt;
			}
			const auto row = std::ranges::find(a_preview.rows, g_state.selectedTargetIds.front(), &Core::PreviewRow::targetId);
			if (row == a_preview.rows.end() || row->gemFromReusable) {
				return std::nullopt;
			}
			auto pairing = Core::Pairing{ row->targetId, row->gemSize, row->gemFromReusable };
            pairing.unitId = row->unitId;
            pairing.gemUnitId = row->gemUnitId;
            return pairing;
		}

		void ApplyBestEnchantment(const std::optional<Core::Pairing>& a_pairing, std::uint32_t a_cap, bool a_queueBusy)
		{
			if (!g_bestRequest || g_bestRequest->result.wait_for(std::chrono::seconds{ 0 }) != std::future_status::ready) {
				return;
			}
			auto request = std::move(*g_bestRequest);
			g_bestRequest.reset();
			const auto& pairing = request.trace.pairing;
			if (HotkeyModule::GetOpenEnchantConstructMenu() != request.menu) {
				LogBestOutcome(request.trace, "discarded", "menu_changed");
				return;
			}
			if (a_queueBusy || !a_pairing || pairing.targetId != a_pairing->targetId ||
			    pairing.gemSize != a_pairing->gemSize || pairing.unitId != a_pairing->unitId ||
                    pairing.gemUnitId != a_pairing->gemUnitId || request.cap != a_cap ||
			    request.targets != g_state.selectedTargetIds || request.enchantments != g_state.selectedEnchantmentIds) {
				LogBestOutcome(request.trace, "discarded", "selection_changed");
				return;
			}
			try {
				auto best = request.result.get();
				if (!best) {
					LogBestOutcome(request.trace, "error", "quote_unavailable");
					g_state.lastActionMessage = "Could not calculate the gold value for all candidates.";
					return;
				}
				auto message = std::format("Best enchantment selected ({} gold).", best->ranked.gold);
				const bool logApplied = spdlog::should_log(spdlog::level::debug);
				const auto applied = logApplied ? BestEnchantmentLog::Quote(request.trace, "applied",
					best->gemId, best->ranked.ids, best->ranked.gold) : std::string{};
				g_state.selectedEnchantmentIds = std::move(best->ranked.ids);
				g_state.lastActionMessage = std::move(message);
				if (logApplied) {
					spdlog::debug("{}", applied);
				}
			} catch (const std::exception& error) {
				LogBestOutcome(request.trace, "error", "exception");
				spdlog::error("Best Enchantment: request={} {}", request.trace.id, error.what());
				g_state.lastActionMessage = "Could not calculate the best enchantment.";
			}
		}

		void RenderBestEnchantment(const std::optional<Core::Pairing>& a_pairing, std::uint32_t a_cap, bool a_queueBusy)
		{
			using BestTask = std::packaged_task<std::optional<EnchantExecutor::BestSelection>()>;

			const auto tasks = SKSE::GetTaskInterface();
			const bool supported = EnchantValue::IsSupportedRuntime();
			const bool enabled = supported && g_window->IsOpen && tasks && a_pairing && !a_queueBusy && !g_bestRequest &&
			                     !g_state.compatibleEnchantments.empty();
			ImGuiMCP::BeginDisabled(!enabled);
			const bool clicked = ImGuiMCP::Button(ObserveUiLabel("Best Enchantment"));
			ImGuiMCP::EndDisabled();
			if (clicked && enabled) {
				const BestEnchantmentLog::Request trace{ ++g_nextBestRequestId, *a_pairing };
				if (spdlog::should_log(spdlog::level::debug)) {
					spdlog::debug("{}", BestEnchantmentLog::Event(trace, "request"));
				}
				const auto menu = HotkeyModule::GetOpenEnchantConstructMenu();
				if (!menu) {
					LogBestOutcome(trace, "error", "menu_unavailable");
					return;
				}
				try {
					const auto loadEpoch = g_contextEpoch.load();
					const auto panelEpoch = g_panelEpoch.load();
					auto job = std::make_shared<BestTask>(
						[menu, trace, loadEpoch, panelEpoch, options = g_state.compatibleEnchantments]()
							-> std::optional<EnchantExecutor::BestSelection> {
							if (g_loading.load() || loadEpoch != g_contextEpoch.load() ||
                                panelEpoch != g_panelEpoch.load() || HotkeyModule::GetOpenEnchantConstructMenu() != menu) {
								return std::nullopt;
							}
							return EnchantExecutor::SelectBest(trace, options);
						});
					g_bestRequest = BestRequest{ trace, menu, g_state.selectedTargetIds, g_state.selectedEnchantmentIds,
						a_cap, job->get_future() };
					tasks->AddUITask([job] { (*job)(); });
				} catch (const std::exception& error) {
					g_bestRequest.reset();
					LogBestOutcome(trace, "error", "schedule_exception");
					spdlog::error("Best Enchantment: request={} {}", trace.id, error.what());
					g_state.lastActionMessage = "Could not calculate the best enchantment.";
				}
			}
			if (g_bestRequest) {
				ImGuiMCP::TextDisabled("Calculating gold values...");
			} else if (!supported) {
				ImGuiMCP::TextDisabled("Best requires Skyrim 1.6.1170 or 1.7.104.");
			} else if (!a_pairing && !g_state.selectedTargetIds.empty()) {
				ImGuiMCP::TextDisabled("Allocate a soul gem to the first item.");
			}
		}



		void RenderEnchantmentList(const Core::PreviewResult& a_preview, bool a_queueBusy, float height, std::uint32_t cap)
		{
			const float top = ImGuiMCP::GetCursorPosY();
            ImGuiMCP::TextColored({.67f, .64f, .89f, 1}, "%s", g_state.enchantmentsRemoved ? "Effects deselected" : "Enchantments");
            Workshop::ContinueButton("Best Enchantment");
            const auto& options = g_state.compatibleEnchantments;
            RenderBestEnchantment(FirstCheckedPairing(a_preview), cap, a_queueBusy);
			if (cap > 1) {
				ImGuiMCP::TextWrapped("%zu compatible / up to %u", options.size(), cap);
			} else {
				ImGuiMCP::Text("%zu compatible / select one", options.size());
			}


			float content = 0;
            for (const auto& option : options) content += Workshop::ChoiceHeight(option.name.c_str(), ImGuiMCP::GetContentRegionAvail().x);
            Workshop::Child list(ObserveUiContainer("SoulLedgerEnchantList"), Workshop::RowsHeight(content,
                height - (ImGuiMCP::GetCursorPosY() - top)));
			for (const auto& option : options) {
				bool selected = g_state.IsEnchantmentSelected(option.id);
				const std::string label = std::format("##ench{}", option.id);
				if (g_captureUiState) {
                    g_uiState.Enchantment(option.id, option.name, ImGuiMCP::GetID(label.c_str()), label);
                }
				if (Workshop::Choice(label.c_str(), option.name.c_str(), &selected)) {
					g_state.ToggleEnchantment(option.id, cap);
				}
			}
            if (g_captureUiState) {
                g_uiState.Lists(g_state.selectedTargetIds, g_state.selectedEnchantmentIds,
                    cap, g_state.enchantmentsRemoved);
            }
		}

		void RenderSoulSizeCheckboxRow(std::vector<Core::SoulSize>& a_list, const char* a_idSuffix)
		{
            for (std::uint8_t i = 0; i < Core::kSoulSizeCount; ++i) {

				const auto size = static_cast<Core::SoulSize>(i);
				bool included = std::find(a_list.begin(), a_list.end(), size) != a_list.end();
				const std::string label = std::format("{}##{}{}", Core::ToString(size), a_idSuffix, i);
				if (i > 0) Workshop::ContinueRow(ImGuiMCP::GetFrameHeight() + ImGuiMCP::GetStyle()->ItemSpacing.x +
                    ImGuiMCP::CalcTextSize(label.c_str(), nullptr, true).x);
                if (ImGuiMCP::Checkbox(ObserveUiLabel(label.c_str()), &included)) {
					if (included) {
						a_list.push_back(size);
					} else {
						a_list.erase(std::remove(a_list.begin(), a_list.end(), size), a_list.end());
					}
				}
			}

		}



		void RenderAllowedSizesRow(std::vector<Core::SoulSize>& a_excludedSizes)
		{
            for (std::uint8_t i = 0; i < Core::kSoulSizeCount; ++i) {

				const auto size = static_cast<Core::SoulSize>(i);
				bool allowed = std::find(a_excludedSizes.begin(), a_excludedSizes.end(), size) == a_excludedSizes.end();
				const std::string label = std::format("{}##AllowedSize{}", Core::ToString(size), i);
				if (i > 0) Workshop::ContinueRow(ImGuiMCP::GetFrameHeight() + ImGuiMCP::GetStyle()->ItemSpacing.x +
                    ImGuiMCP::CalcTextSize(label.c_str(), nullptr, true).x);
                if (ImGuiMCP::Checkbox(ObserveUiLabel(label.c_str()), &allowed)) {
					if (allowed) {
						a_excludedSizes.erase(std::remove(a_excludedSizes.begin(), a_excludedSizes.end(), size),
							a_excludedSizes.end());
					} else if (std::find(a_excludedSizes.begin(), a_excludedSizes.end(), size) ==
							   a_excludedSizes.end()) {
						a_excludedSizes.push_back(size);
					}
				}
			}

		}

		void RenderPolicyControls()
		{
			ImGuiMCP::SetNextItemWidth(-1);

			static const char* kKindNames[] = { "Smallest Sufficient", "Largest First", "Exact Size", "Custom" };
			int kindIndex = static_cast<int>(g_state.policy.kind);
			if (ImGuiMCP::Combo(ObserveUiLabel("##AllocationPolicyKind"), &kindIndex, kKindNames, 4)) {
				g_state.policy.kind = static_cast<Core::AllocationPolicyKind>(kindIndex);
			}

            // Keep the selected policy's explanation available without spending
            // a permanent line in every operation panel.
			const char* kindDescription = "";
			switch (g_state.policy.kind) {
			case Core::AllocationPolicyKind::SmallestSufficient:
				kindDescription = "For each item, uses the smallest allowed soul size currently in stock.";
				break;
			case Core::AllocationPolicyKind::LargestFirst:
				kindDescription = "For each item, uses the largest allowed soul size currently in stock.";
				break;
			case Core::AllocationPolicyKind::ExactSize:
				kindDescription =
					"Only uses the exact size chosen below - items are left unallocated once that size runs out.";
				break;
			case Core::AllocationPolicyKind::Custom:
				kindDescription = "Tries each allowed size below in the order you checked them, most preferred first.";
				break;
			}


			if (g_state.policy.kind == Core::AllocationPolicyKind::ExactSize) {
				static const char* kSizeNames[] = { "Petty", "Lesser", "Common", "Greater", "Grand", "Black Soul Gem" };
				int sizeIndex = static_cast<int>(g_state.policy.exactSize);
				Workshop::Field("Exact size");
				if (ImGuiMCP::Combo(ObserveUiLabel("##AllocationExactSize"), &sizeIndex, kSizeNames, Core::kSoulSizeCount)) {
					g_state.policy.exactSize = static_cast<Core::SoulSize>(sizeIndex);
				}
			}

			if (g_state.policy.kind == Core::AllocationPolicyKind::Custom) {
				ImGuiMCP::TextWrapped("Custom priority (in check order):");
				RenderSoulSizeCheckboxRow(g_state.policy.customOrder, "CustomOrder");
			}


			ImGuiMCP::TextWrapped("Allowed soul sizes:");
			RenderAllowedSizesRow(g_state.policy.excludedSizes);




			if (ImGuiMCP::CollapsingHeader(ObserveUiLabel("Policy help##PolicyHelp"))) {
                Workshop::Muted(kindDescription);
                Workshop::Muted("Name tokens: {item}, {enchantment}, {soul}, {n}. Empty template uses vanilla naming.");
                Workshop::Muted(
				"Azura's Star / The Black Star are never used by a batch - enchant with either of "
				"them directly through the vanilla menu.");
            }
		}



		std::string JoinedSelectedEnchantmentNames()
		{
			if (g_state.selectedEnchantmentIds.empty()) {
				return "(none)";
			}

			std::string joined;
			for (const std::uint32_t id : g_state.selectedEnchantmentIds) {
				std::string name = "(unknown)";
				for (const auto& option : g_state.compatibleEnchantments) {
					if (option.id == id) {
						name = option.name;
						break;
					}
				}
				if (!joined.empty()) {
					joined += " + ";
				}
				joined += name;
			}
			return joined;
		}



		void LogPairingAndStop(const Core::PreviewResult& a_preview)
		{
			const std::string enchantmentName = JoinedSelectedEnchantmentNames();

			spdlog::info(
				"PanelModule: Start pressed (preview only, no execution) - category={} "
				"enchantment='{}' policy={} reserve_reusable={} - {} item(s) paired, "
				"{} unallocated. Magnitude/charge are not computed at this phase "
				"(Docs/DECISIONS.md D018) - that requires the real vanilla calculation "
				"path, driven only during Fase 5 execution.",
				Core::ToString(g_state.activeCategory), enchantmentName, Core::ToString(g_state.policy.kind),
				g_state.policy.reserveReusable, a_preview.rows.size(), a_preview.unallocatedCount);

			Core::NameTokens tokens;
			tokens.enchantment = enchantmentName;
			int index = 0;
			for (const auto& row : a_preview.rows) {
				++index;
				tokens.item = row.displayName;
				tokens.soul = Core::ToString(row.gemSize);
				tokens.index = index;
				const std::string finalName =
					Core::RenderNameTemplate(std::string(g_state.nameTemplateBuffer.data()), tokens);
				spdlog::info("PanelModule:   [{}] item='{}' gem={} reusable={} -> name='{}'",
					index, row.displayName, Core::ToString(row.gemSize), row.gemFromReusable,
					finalName.empty() ? "(vanilla auto-name)" : finalName);
			}

			g_state.lastActionMessage = std::format(
				"Preview only - nothing was enchanted. 'Enable execution' is OFF in Settings (F1 or the "
				"panel's own Settings button); turn it on there to actually apply this batch. "
				"{} item(s) would be paired, {} left unallocated.",
				a_preview.rows.size(), a_preview.unallocatedCount);



			g_state.ClearTargetSelection();
			g_state.selectedEnchantmentIds.clear();
		}



		void StartRealQueue(const Core::PreviewResult& a_preview)
		{
			g_state.queue = Core::EnchantQueue(AppConfig::Get().queue.delaySeconds);
			g_state.queueActive = true;
			g_state.queueTickInitialized = false;
			g_state.nextSequenceIndex = 1;
			g_state.queueDrainedLogged = false;

			g_state.runningBatch.enchantmentIds = g_state.selectedEnchantmentIds;
			g_state.runningBatch.enchantmentName = JoinedSelectedEnchantmentNames();
			g_state.runningBatch.nameTemplate = std::string(g_state.nameTemplateBuffer.data());

			for (const auto& row : a_preview.rows) {
				Core::Pairing pairing;
				pairing.targetId = row.targetId;
				pairing.gemSize = row.gemSize;
				pairing.gemFromReusable = row.gemFromReusable;
                pairing.unitId = row.unitId;
                pairing.gemUnitId = row.gemUnitId;
                g_state.queue.Enqueue(pairing);
			}

			spdlog::info(
				"PanelModule: Start pressed (features.enable_execution=true) - enqueued {} item(s), "
				"enchantment='{}'. Docs/SPEC.md section 5.5 order (log, validate, apply, consume, XP) runs "
				"per item inside Engine::EnchantExecutor as the queue ticks.",
				a_preview.rows.size(), g_state.runningBatch.enchantmentName);

			g_state.lastActionMessage = std::format(
				"Started: {} item(s) queued for '{}'. Watch the Queue section below for progress "
				"(Pending/Running/Done/Failed).",
				a_preview.rows.size(), g_state.runningBatch.enchantmentName);



			g_state.ClearTargetSelection();
			g_state.selectedEnchantmentIds.clear();
		}

		std::vector<Core::EnchantTarget> SelectedItems(const std::vector<Core::EnchantTarget>& a_grouped)
		{
			std::vector<Core::EnchantTarget> selected;
			for (const auto& target : a_grouped) {
				if (g_state.IsSelected(target.id)) {
					selected.push_back(target);
				}
			}

			return selected;
		}

		bool QueueBusy()
		{
			return std::ranges::any_of(g_state.queue.Items(), [](const auto& a_item) {
				return a_item.state == Core::QueueState::Pending || a_item.state == Core::QueueState::Running;
			});
		}

		void RenderPreview(const Core::PreviewResult& preview, float height)
        {
            if (!ImGuiMCP::CollapsingHeader(ObserveUiLabel("Preview##PreviewDetails"), ImGuiMCP::ImGuiTreeNodeFlags_DefaultOpen)) return;
            const auto* style = ImGuiMCP::GetStyle();
            const float rowWidth = (std::max)(1.f, (ImGuiMCP::GetContentRegionAvail().x -
                2 * style->WindowPadding.x - style->ScrollbarSize) / 3.f - 2 * style->CellPadding.x);
            float content = ImGuiMCP::GetFontSize() + 2 * style->CellPadding.y;
            for (const auto& row : preview.rows) content += ImGuiMCP::CalcTextSize(row.displayName.c_str(), nullptr, false, rowWidth).y + 2 * style->CellPadding.y;
            content += ImGuiMCP::GetFrameHeightWithSpacing();
            Workshop::Child rows(ObserveUiContainer("SoulLedgerPreviewRows"), Workshop::RowsHeight(content,
                height - ImGuiMCP::GetFrameHeightWithSpacing()));
            {
                Workshop::Table table(ObserveUiContainer("SoulLedgerPreviewTable", true), 3, ImGuiMCP::ImGuiTableFlags_Borders, !preview.rows.empty());
                if (preview.rows.empty()) Workshop::Muted("No units allocated.");
                if (table.visible) {
                    ImGuiMCP::TableNextRow();
                    ImGuiMCP::TableNextColumn(); ImGuiMCP::Text("Item");
                    ImGuiMCP::TableNextColumn(); ImGuiMCP::Text("Soul Gem");
                    ImGuiMCP::TableNextColumn(); ImGuiMCP::Text("Reusable");
                    for (const auto& row : preview.rows) {
                        ImGuiMCP::TableNextRow();
                        ImGuiMCP::TableNextColumn(); ImGuiMCP::TextWrapped("%s", row.displayName.c_str());
                        ImGuiMCP::TableNextColumn(); ImGuiMCP::TextWrapped("%s", Core::ToString(row.gemSize));
                        ImGuiMCP::TableNextColumn(); ImGuiMCP::Text("%s", row.gemFromReusable ? "yes" : "no");
                    }
                }
            }
            if (ImGuiMCP::CollapsingHeader(ObserveUiLabel("Remaining soul gems##RemainingStock"))) {
                for (const auto& [size, quantity] : preview.remaining) ImGuiMCP::Text("%s: %zu", Core::ToString(size), quantity);
            }
        }

        const char* StartDisabledReason(const Core::PreviewResult& preview, std::size_t selectedCount, bool queueBusy)
        {
            if (!preview.rows.empty() && !g_state.selectedEnchantmentIds.empty() && !queueBusy && !g_bestRequest) return nullptr;
            return queueBusy ? "Batch running: wait or Cancel Remaining." :
                g_bestRequest ? "Wait for the best enchantment calculation." :
                selectedCount == 0 ? "Select at least one item to start." :
                g_state.selectedEnchantmentIds.empty() ? "Select an enchantment to start." :
                "No usable soul gems. Check policy and allowed sizes.";
        }

        std::string BatchSummary(std::size_t ready, std::size_t unallocated, std::size_t selected)
        {
            return std::format("{} units ready / {} unallocated ({} selected groups).", ready, unallocated, selected);
        }

        float ActionFooterHeight(float width, const std::string& summary, const char* reason)
        {
            const auto* style = ImGuiMCP::GetStyle();
            const float u = Workshop::Unit();
            const float gap = style->ItemSpacing.y;
            float remaining = width - ImGuiMCP::CalcTextSize("Name template").x - style->ItemSpacing.x;
            unsigned rows = 1;
            if (remaining < 15 * u) { ++rows; remaining = width; }
            const float inputWidth = (std::max)(1.f, remaining - 6 * u - 2 * style->ItemSpacing.x);
            if (remaining - inputWidth - style->ItemSpacing.x < 6 * u) ++rows;
            const auto wrapped = [width](const char* text) {
                return ImGuiMCP::CalcTextSize(text, nullptr, false, (std::max)(1.f, width)).y;
            };
            return std::ceil(2 * gap + rows * ImGuiMCP::GetFrameHeightWithSpacing() + wrapped(summary.c_str()) + gap +
                (reason ? wrapped(reason) + gap : 0));
        }

        float ActionFooterReserve(float width)
        {
            std::size_t units = 0;
            for (const auto& item : g_state.rawItems) units += item.count;
            const auto summary = BatchSummary(units, units, g_state.rawItems.size());
            float height = 0;
            // A click in a list can add a disabled reason this frame. Budget
            // its largest wrapped caption, then anchor using the current reason.
            for (const auto* reason : {"Batch running: wait or Cancel Remaining.",
                     "Wait for the best enchantment calculation.", "Select at least one item to start.",
                     "Select an enchantment to start.", "No usable soul gems. Check policy and allowed sizes."})
                height = (std::max)(height, ActionFooterHeight(width, summary, reason));
            return height;
        }

        float QueueFooterReserve(float width)
        {
            if (!g_state.queueActive) return 0;
            const auto* style = ImGuiMCP::GetStyle();
            const float u = Workshop::Unit();
            const float frame = ImGuiMCP::GetFrameHeightWithSpacing();
            const float gap = style->ItemSpacing.y;
            const auto button = [style](const char* label) {
                return ImGuiMCP::CalcTextSize(label).x + 2 * style->FramePadding.x;
            };
            float used = (std::max)(button("Cancel Remaining"), button("Dismiss"));
            unsigned rows = 1;
            if (width - used - style->ItemSpacing.x < button("Resume")) { ++rows; used = button("Resume"); }
            else used += style->ItemSpacing.x + button("Resume");
            float textWidth = width - used - style->ItemSpacing.x;
            if (textWidth < 15 * u) { ++rows; textWidth = width; }
            std::size_t inventoryUnits = 0;
            for (const auto& item : g_state.rawItems) inventoryUnits += item.count;
            // A completed visible batch may be replaced by Start this frame.
            const auto total = (std::max)(g_state.queue.Items().size(), inventoryUnits);
            const auto status = std::format("{} pending / {} running / {} done / {} failed / {} cancelled", total, total, total, total, total);
            const float statusHeight = ImGuiMCP::CalcTextSize(status.c_str(), nullptr, false, (std::max)(1.f, textWidth)).y;
            const float pauseHeight = ImGuiMCP::CalcTextSize("Paused: Arcane Enchanter closed or save in progress.",
                nullptr, false, (std::max)(1.f, width)).y;
            // Only a REAL queue gets this bounded paused/Resume reserve. It also
            // covers a pause introduced by Tick/save after the anchor calculation.
            return std::ceil(2 * gap + (rows - 1) * frame +
                (std::max)(ImGuiMCP::GetFrameHeight(), statusHeight + 2 * style->FramePadding.y) + gap + .18f * u + gap + pauseHeight + gap);
        }

        void RenderBatchAction(const Core::PreviewResult& preview, std::size_t a_selectedCount, bool a_queueBusy)
        {
            ImGuiMCP::Separator();
            ImGuiMCP::AlignTextToFramePadding();
            ImGuiMCP::Text("Name template");
            Workshop::ContinueRow(15 * Workshop::Unit());
            ImGuiMCP::SetNextItemWidth((std::max)(1.f, ImGuiMCP::GetContentRegionAvail().x -
                6 * Workshop::Unit() - 2 * ImGuiMCP::GetStyle()->ItemSpacing.x));
            ImGuiMCP::InputText(ObserveUiLabel("##NameTemplate"), g_state.nameTemplateBuffer.data(), g_state.nameTemplateBuffer.size());
            Workshop::ContinueRow(6 * Workshop::Unit());
            const char* reason = StartDisabledReason(preview, a_selectedCount, a_queueBusy);
            const bool canStart = reason == nullptr;
			ImGuiMCP::BeginDisabled(!canStart);
			const bool startClicked = ImGuiMCP::Button(ObserveUiLabel("Start"), {6 * Workshop::Unit(), 0});
			ImGuiMCP::EndDisabled();
			if (startClicked && canStart) {
				if (AppConfig::Get().features.enableExecution) {
					StartRealQueue(preview);
				} else {
					LogPairingAndStop(preview);
				}
			}

            ImGuiMCP::TextWrapped("%s", BatchSummary(preview.rows.size(), preview.unallocatedCount, a_selectedCount).c_str());
            if (reason) Workshop::Muted(reason);
        }



		void TickQueueIfActive()
		{
			if (!g_state.queueActive || g_state.queue.IsEmpty()) {
				return;
			}

			const auto now = std::chrono::steady_clock::now();
			double delta = 0.0;
			if (g_state.queueTickInitialized) {
				delta = std::chrono::duration<double>(now - g_state.lastQueueTick).count();
			}
			g_state.lastQueueTick = now;
			g_state.queueTickInitialized = true;

			if (!HotkeyModule::IsArcaneEnchanterOpen() && AppConfig::Get().queue.pauseOnMenuExit) {
                g_allowCraft.store(false);
				if (!g_state.queue.IsPaused()) {
					spdlog::warn("PanelModule: Arcane Enchanter closed while the queue was running - pausing "
								 "(Docs/SPEC.md section 6.5, [queue] pause_on_menu_exit).");
					g_state.queue.Pause();
				}
				return;
			}

            g_allowCraft.store(!g_state.queue.IsPaused() && g_window && g_window->IsOpen);
            auto applyFn = [](const Core::Pairing& pairing) -> std::optional<bool> {
                if (!g_craft) {
                    if (g_state.queue.IsPaused()) {
                        return std::nullopt;
                    }
                    const auto tasks = SKSE::GetTaskInterface();
                    if (!tasks) {
                        return false;
                    }
                    const auto batch = g_state.runningBatch;
                    const auto sequence = g_state.nextSequenceIndex++;
                    auto* menu = HotkeyModule::GetOpenEnchantConstructMenu();
                    using CraftTask = std::packaged_task<std::optional<bool>()>;
                    const auto epoch = g_contextEpoch.load();
                    const auto panelEpoch = g_panelEpoch.load();
                    auto job = std::make_shared<CraftTask>([pairing, batch, sequence, menu, epoch, panelEpoch]() -> std::optional<bool> {
                        // A close/reopen defers this unit; it is not a failed
                        // enchantment and must not trigger CancelRemaining().
                        if (panelEpoch != g_panelEpoch.load()) return std::nullopt;
                        if (g_loading.load() || epoch != g_contextEpoch.load() ||
                            HotkeyModule::GetOpenEnchantConstructMenu() != menu) {
                            return false;
                        }
                        if (!g_allowCraft.load()) {
                            return std::nullopt;
                        }
                        return EnchantExecutor::Apply(pairing, batch, sequence);
                    });
                    try {
                        g_craft = job->get_future();
                        tasks->AddUITask([job] { (*job)(); });
                    } catch (const std::exception& error) {
                        g_craft.reset();
                        spdlog::error("PanelModule: craft scheduling failed: {}", error.what());
                        return false;
                    }
                    return std::nullopt;
                }
                if (g_craft->wait_for(std::chrono::seconds{ 0 }) != std::future_status::ready) {
                    return std::nullopt;
                }
                std::optional<bool> result = false;
                try {
                    result = g_craft->get();
                } catch (const std::exception& error) {
                    spdlog::critical("PanelModule: crafting task failed: {}. Inspect inventory before continuing.", error.what());
                }
                g_craft.reset();
                if (!result) {
                    return std::nullopt;
                }
                const bool applied = *result;
                if (applied) {
                    ConsumeOneFromLocalSnapshot(pairing);
                } else {
                    g_state.queue.CancelRemaining();
                }
                g_state.lastActionMessage = applied ? "Item enchanted." : "Item state changed or crafting failed. Refresh before continuing.";
                return applied;
            };
            const auto outcome = g_state.queue.TickAsync(delta, applyFn);



			if (outcome.queueDrained && !g_state.queueDrainedLogged) {
				g_state.queueDrainedLogged = true;

				std::size_t doneCount = 0;
				std::size_t failedCount = 0;
				for (const auto& item : g_state.queue.Items()) {
					if (item.state == Core::QueueState::Done) {
						++doneCount;
					} else if (item.state == Core::QueueState::Failed) {
						++failedCount;
					}
				}

				spdlog::info("PanelModule: queue drained - batch finished ({} done, {} failed).", doneCount,
					failedCount);



				const std::string summary = failedCount > 0 ?
					std::format("Soul Ledger: {} item(s) enchanted, {} failed.", doneCount, failedCount) :
					std::format("Soul Ledger: {} item(s) enchanted.", doneCount);
				RE::SendHUDMessage::ShowHUDMessage(summary.c_str());



				g_state.lastActionMessage = std::format(
					"Batch finished: {} enchanted, {} failed. The Soul Ledger list above is already up to "
					"date, but the vanilla Arcane Enchanter's own list will keep showing enchanted items "
					"until you leave the table. Close leaves the Arcane Enchanter; reopen it to refresh the vanilla list.",
					doneCount, failedCount);
			}
		}

		void RenderQueueProgress()
		{
			if (!g_state.queueActive) {
				return;
			}

			ImGuiMCP::Separator();


			std::size_t pending = 0;
			std::size_t running = 0;
			std::size_t done = 0;
			std::size_t failed = 0;
			std::size_t cancelled = 0;
			for (const auto& item : g_state.queue.Items()) {
				switch (item.state) {
				case Core::QueueState::Pending:
					++pending;
					break;
				case Core::QueueState::Running:
					++running;
					break;
				case Core::QueueState::Done:
					++done;
					break;
				case Core::QueueState::Failed:
					++failed;
					break;
				case Core::QueueState::Cancelled:
					++cancelled;
					break;
				}
			}



			if (pending > 0 || running > 0) {
				if (ImGuiMCP::Button(ObserveUiLabel("Cancel Remaining##CancelQueue"))) {
					g_state.queue.CancelRemaining();
				}
			} else if (ImGuiMCP::Button(ObserveUiLabel("Dismiss##DismissQueue"))) {
				g_state.queueActive = false;
			}


			if (g_state.queue.IsPaused()) {
				Workshop::ContinueButton("Resume##ResumeQueue");
				if (ImGuiMCP::Button(ObserveUiLabel("Resume##ResumeQueue")) && HotkeyModule::IsArcaneEnchanterOpen()) {
					g_state.queue.Resume();
				}
			}
            Workshop::ContinueRow(15 * Workshop::Unit());
            ImGuiMCP::AlignTextToFramePadding();
            ImGuiMCP::TextWrapped("%zu pending / %zu running / %zu done / %zu failed / %zu cancelled",
                pending, running, done, failed, cancelled);
            const auto total = g_state.queue.Items().size();
            ImGuiMCP::ProgressBar(total ? static_cast<float>(done + failed + cancelled) / static_cast<float>(total) : 0,
                {-1, .18f * Workshop::Unit()}, "");


            if (g_state.queue.IsPaused()) Workshop::Muted("Paused: Arcane Enchanter closed or save in progress.");
        }

		void SyncSettingsBuffersOnce()
		{
			if (g_settingsBufferSynced) {
				return;
			}

			const std::string& templateText = AppConfig::Get().naming.templateText;
			const std::size_t copyLen =
				templateText.size() < g_settingsNameTemplateBuffer.size() - 1 ?
					templateText.size() :
					g_settingsNameTemplateBuffer.size() - 1;
			g_settingsNameTemplateBuffer.fill('\0');
			std::copy_n(templateText.begin(), copyLen, g_settingsNameTemplateBuffer.begin());
			g_settingsBufferSynced = true;
		}



		void RenderOpenPanelHotkeyRow(const Core::Config& a_config)
		{
			if (HotkeyModule::IsCapturingHotkey()) {
				ImGuiMCP::TextWrapped("Open panel hotkey: hold Shift/Ctrl/Alt (optional), then press the key...");
				if (ImGuiMCP::Button(ObserveUiLabel("Cancel##OpenPanelHotkeyCapture"))) {
					HotkeyModule::CancelHotkeyCapture();
				}
			} else {
				const char* name = Core::ScanCodeName(a_config.hotkeys.openPanel);
				ImGuiMCP::TextWrapped("Open panel hotkey: %s%s",
					Core::ModifierPrefix(a_config.hotkeys.openPanelModifiers).c_str(),
					name ? name : "(unrecognized key)");
				if (ImGuiMCP::Button(ObserveUiLabel("Rebind##OpenPanelHotkeyCapture"))) {
					HotkeyModule::BeginHotkeyCapture();
				}
			}
		}



		void __stdcall RenderSettingsSection()
		{
			Workshop::Theme theme;
			Workshop::Child settings(ObserveUiContainer("SoulLedgerSettingsContent"), g_listHeight > 0 ?
                (std::min)(g_listHeight, ImGuiMCP::GetContentRegionAvail().y) : 0);
			auto& config = AppConfig::GetMutable();
			SyncSettingsBuffersOnce();
			bool changed = false;

			if (ImGuiMCP::Button(ObserveUiLabel("Save##SoulLedgerSettingsSave"))) {
				if (AppConfig::SaveToFile()) {
					spdlog::info("PanelModule: settings saved to Data/SKSE/Plugins/SoulLedger.toml.");
				} else {
					spdlog::error("PanelModule: failed to save settings - see previous log line for the reason.");
				}
			}
			ImGuiMCP::TextWrapped("Unsaved changes apply immediately but are lost on restart until you Save.");
			ImGuiMCP::Separator();

			ImGuiMCP::Text("Hotkey");
			RenderOpenPanelHotkeyRow(config);
			ImGuiMCP::Separator();

			ImGuiMCP::Text("Naming");
			Workshop::Field("Default name template");
			if (ImGuiMCP::InputText(ObserveUiLabel("##SettingsNameTemplate"),
					g_settingsNameTemplateBuffer.data(), g_settingsNameTemplateBuffer.size())) {
				config.naming.templateText = std::string(g_settingsNameTemplateBuffer.data());
				changed = true;
			}
			ImGuiMCP::Separator();

			ImGuiMCP::Text("Queue");
			Workshop::Field("Seconds between items");
			changed |= ImGuiMCP::InputDouble(ObserveUiLabel("##SettingsQueueDelay"), &config.queue.delaySeconds);
			changed |= Workshop::Choice(ObserveUiLabel("##SettingsPauseOnSave"), "Pause on save", &config.queue.pauseOnSave);
			changed |= Workshop::Choice(ObserveUiLabel("##SettingsPauseOnMenuExit"), "Pause when Arcane Enchanter closes", &config.queue.pauseOnMenuExit);
			ImGuiMCP::Separator();

			ImGuiMCP::Text("Features");
			changed |= Workshop::Choice(ObserveUiLabel("##SettingsReuseDynamic"), "Reuse dynamic enchantment (experimental)", &config.features.reuseDynamicEnchantment);
			ImGuiMCP::TextWrapped(
				"Enable execution really applies enchantments and consumes real soul gems and items "
				"- there is no undo. Make sure you have a save backup before turning this on.");
			changed |= Workshop::Choice(ObserveUiLabel("##SettingsEnableExecution"), "Enable execution", &config.features.enableExecution);
			ImGuiMCP::Separator();

			ImGuiMCP::Text("Logging: %s", config.logging.level.c_str());
			if (ImGuiMCP::Button(ObserveUiLabel("trace##SettingsLogLevel"))) {
				config.logging.level = "trace";
				changed = true;
			}
			if (ImGuiMCP::Button(ObserveUiLabel("debug##SettingsLogLevel"))) {
				config.logging.level = "debug";
				changed = true;
			}
			if (ImGuiMCP::Button(ObserveUiLabel("info##SettingsLogLevel"))) {
				config.logging.level = "info";
				changed = true;
			}

			if (changed) {
				Core::ClampToSafeRanges(config);
				Log::ApplyConfiguredLevel(config.logging.level);
			}
		}

		void __stdcall RenderWindow()
		{
            SynchronizeContext();



			if (!g_window || !g_window->IsOpen) {
                g_captureUiState = false;
                g_uiState.Invalidate();
				return;
			}

            g_captureUiState = spdlog::should_log(spdlog::level::debug);
            if (g_captureUiState) g_uiState.Begin();
            else g_uiState.Invalidate();
            unsigned renderedColumns = 0;
            Workshop::Theme theme;
            const auto viewport = ImGuiMCP::GetMainViewport();
            auto display = viewport->WorkSize;
            if (display.x <= 0 || display.y <= 0) display = ImGuiMCP::GetIO()->DisplaySize;
            const float u = Workshop::Unit();
            ImGuiMCP::SetNextWindowSize({(std::min)(92 * u, display.x * .92f),
                (std::min)(55 * u, display.y * .90f)}, ImGuiMCP::ImGuiCond_FirstUseEver);
            ImGuiMCP::SetNextWindowSizeConstraints({(std::min)(28 * u, display.x * .9f),
                (std::min)(40 * u, display.y * .9f)}, {display.x, display.y});
            ImGuiMCP::SetNextWindowPos({viewport->WorkPos.x + display.x * .04f,
                viewport->WorkPos.y + display.y * .04f}, ImGuiMCP::ImGuiCond_FirstUseEver);
            Workshop::Window window;

            if (ImGuiMCP::Button(ObserveUiLabel("Close"))) {
                RequestClose("button");
                return;
            }
            if (g_mode == PanelMode::kSettings) {
                Workshop::ContinueButton("Back");
                if (ImGuiMCP::Button(ObserveUiLabel("Back"))) g_mode = PanelMode::kMain;
            } else {
                Workshop::ContinueButton("Settings");
                if (ImGuiMCP::Button(ObserveUiLabel("Settings"))) g_mode = PanelMode::kSettings;
                Workshop::ContinueButton("Refresh");
                if (ImGuiMCP::Button(ObserveUiLabel("Refresh"))) Rescan();
            }
            Workshop::ContinueButton("Help##WorkshopHelp");
            if (ImGuiMCP::Button(ObserveUiLabel("Help##WorkshopHelp"))) g_showHelp = !g_showHelp;
            if (g_state.queueActive || !g_state.lastActionMessage.empty()) {
                Workshop::ContinueButton("Details##BatchDetails");
                if (ImGuiMCP::Button(ObserveUiLabel("Details##BatchDetails"))) g_showDetails = !g_showDetails;
            }
            Workshop::ContinueRow(10 * u);
            ImGuiMCP::AlignTextToFramePadding();
            ImGuiMCP::TextDisabled("%s", g_mode == PanelMode::kSettings ? "Settings" : "Arcane Enchanter");
            if (g_showHelp) Workshop::Muted("Select items, choose compatible enchantments (two with Extra Effect), set soul gems, then Start. Preview scrolls independently; the action bar stays outside it.");
            if (g_mode == PanelMode::kMain) {
                PollScan();
                if (!g_scanNotice.empty()) Workshop::Muted(g_scanNotice.c_str());
            }
            ImGuiMCP::Separator();
            const auto available = ImGuiMCP::GetContentRegionAvail();
            const auto* style = ImGuiMCP::GetStyle();
            const float bottom = ImGuiMCP::GetCursorPosY() + available.y;
            const float actionHeight = g_mode == PanelMode::kMain ? ActionFooterReserve(available.x) : 0;
            const bool queueWasVisible = g_state.queueActive;
            const float queueHeight = QueueFooterReserve(available.x);
            const float footer = UI::CompactLayout::FooterHeight(actionHeight, queueHeight);
            g_listHeight = (std::max)(1.f, available.y - footer);
            if (g_mode == PanelMode::kSettings) {
                Workshop::Child settings(ObserveUiContainer("SoulLedgerSettingsArea"), g_listHeight);
                if (g_showDetails && !g_state.lastActionMessage.empty()) {
                    ImGuiMCP::TextWrapped("%s", g_state.lastActionMessage.c_str());
                    ImGuiMCP::Separator();
                }
                RenderSettingsSection();
            } else {
                RenderCategoryTabs();
                const auto area = ImGuiMCP::GetContentRegionAvail();
                g_listHeight = (std::max)(1.f, area.y - footer - 2 * style->CellPadding.y - style->ItemSpacing.y);
                const float itemsMin = (std::max)(14 * u, ImGuiMCP::CalcTextSize("Select All Clear Selection").x + 2 * style->WindowPadding.x);
                const float enchantMin = (std::max)(14 * u, ImGuiMCP::CalcTextSize("Best Enchantment").x + 2 * style->FramePadding.x + 2 * style->WindowPadding.x);
                const float operationMin = (std::max)(20 * u, ImGuiMCP::CalcTextSize("Smallest Sufficient").x + 3 * u + 2 * style->WindowPadding.x);
                const float stackedMin = (std::max)(16 * u, (std::max)(itemsMin, enchantMin));
                renderedColumns = UI::CompactLayout::Columns(area.x, itemsMin, enchantMin, operationMin, style->CellPadding.x, stackedMin);
                const auto grouped = GroupedItemsForActiveCategory();
                std::vector<Core::EnchantTarget> selected;
                Core::PreviewResult preview;
                const bool queueBusy = QueueBusy();
                if (renderedColumns > 1) {
                    Workshop::Table columns(ObserveUiContainer("SoulLedgerWorkspaceColumns", true), renderedColumns,
                        ImGuiMCP::ImGuiTableFlags_SizingStretchProp | ImGuiMCP::ImGuiTableFlags_NoSavedSettings);
                    if (columns.visible) {
                        ImGuiMCP::TableSetupColumn("Items", ImGuiMCP::ImGuiTableColumnFlags_WidthStretch, renderedColumns == 3 ? itemsMin : stackedMin);
                        if (renderedColumns == 3) ImGuiMCP::TableSetupColumn("Enchantments", ImGuiMCP::ImGuiTableColumnFlags_WidthStretch, enchantMin);
                        ImGuiMCP::TableSetupColumn("Operation", ImGuiMCP::ImGuiTableColumnFlags_WidthStretch, operationMin);
                        ImGuiMCP::TableNextRow();
                        ImGuiMCP::TableSetColumnIndex(0);
                        const float leftTop = ImGuiMCP::GetCursorPosY();
                        if (renderedColumns == 2 && ImGuiMCP::BeginTabBar("SoulLedgerSelectionTabs")) {
                            if (ImGuiMCP::BeginTabItem("Items##SelectionItems")) { g_selectionPane = 0; ImGuiMCP::EndTabItem(); }
                            if (ImGuiMCP::BeginTabItem("Enchantments##SelectionEnchantments")) { g_selectionPane = 1; ImGuiMCP::EndTabItem(); }
                            ImGuiMCP::EndTabBar();
                        }
                        const auto leftResume = ImGuiMCP::GetCursorPos();
                        if (renderedColumns == 3 || g_selectionPane == 0) RenderItemList(grouped,
                            g_listHeight - (leftResume.y - leftTop));
                        RefreshEnchantmentFilter(grouped);
                        selected = SelectedItems(grouped);
                        ImGuiMCP::TableSetColumnIndex(renderedColumns - 1);
                        const float operationTop = ImGuiMCP::GetCursorPosY();
                        ImGuiMCP::TextColored({.67f, .64f, .89f, 1}, "Operation");
                        const float preferred = 4 * ImGuiMCP::GetFrameHeightWithSpacing() + u + 2 * style->WindowPadding.y +
                            (g_state.policy.kind == Core::AllocationPolicyKind::Custom ? 3 * ImGuiMCP::GetFrameHeightWithSpacing() :
                             g_state.policy.kind == Core::AllocationPolicyKind::ExactSize ? 2 * ImGuiMCP::GetFrameHeightWithSpacing() : 0);
                        const float previewReserve = ImGuiMCP::GetFrameHeightWithSpacing() +
                            UI::ListViewportHeight(style->WindowPadding.y, ImGuiMCP::GetFrameHeightWithSpacing(), 0) + 2 * style->ItemSpacing.y;
                        {
                            Workshop::Child fields(ObserveUiContainer("SoulLedgerOperationFields"), Workshop::RowsHeight(
                                preferred - 2 * style->WindowPadding.y,
                                g_listHeight - (ImGuiMCP::GetCursorPosY() - operationTop) - previewReserve));
                            if (g_showDetails && !g_state.lastActionMessage.empty()) {
                                ImGuiMCP::TextWrapped("%s", g_state.lastActionMessage.c_str());
                                ImGuiMCP::Separator();
                            }
                            RenderPolicyControls();
                        }
                        // Allocate once, after current item/policy inputs. Best and Start
                        // consume this same bound preview; no previous-frame action data.
                        preview = Core::BuildPreview(selected, g_state.soulGemStock, g_state.policy);
                        UnitInventory::Bind(preview);
                        const auto cap = EnchantmentModule::MaxEnchantmentsAllowed();
                        ApplyBestEnchantment(FirstCheckedPairing(preview), cap, queueBusy);
                        RenderPreview(preview, g_listHeight - (ImGuiMCP::GetCursorPosY() - operationTop));
                        if (renderedColumns == 3 || g_selectionPane == 1) {
                            ImGuiMCP::TableSetColumnIndex(renderedColumns == 3 ? 1 : 0);
                            if (renderedColumns == 2) ImGuiMCP::SetCursorPos(leftResume);
                            RenderEnchantmentList(preview, queueBusy, g_listHeight - (leftResume.y - leftTop), cap);
                        }
                    }
                } else {
                    // Only a genuinely narrow window gets a scrolling body. Its action
                    // bar remains outside this child, as in the normal multi-column path.
                    Workshop::Child narrow(ObserveUiContainer("SoulLedgerNarrowBody"), g_listHeight);
                    RenderItemList(grouped, 6 * ImGuiMCP::GetFrameHeightWithSpacing());
                    RefreshEnchantmentFilter(grouped);
                    selected = SelectedItems(grouped);
                    if (g_showDetails && !g_state.lastActionMessage.empty()) ImGuiMCP::TextWrapped("%s", g_state.lastActionMessage.c_str());
                    if (ImGuiMCP::CollapsingHeader(ObserveUiLabel("Soul gem policy##NarrowPolicy"))) RenderPolicyControls();
                    preview = Core::BuildPreview(selected, g_state.soulGemStock, g_state.policy);
                    UnitInventory::Bind(preview);
                    const auto cap = EnchantmentModule::MaxEnchantmentsAllowed();
                        ApplyBestEnchantment(FirstCheckedPairing(preview), cap, queueBusy);
                    RenderEnchantmentList(preview, queueBusy, 7 * ImGuiMCP::GetFrameHeightWithSpacing(), cap);
                    RenderPreview(preview, 5 * ImGuiMCP::GetFrameHeightWithSpacing());
                }
                const float currentActions = ActionFooterHeight(available.x,
                    BatchSummary(preview.rows.size(), preview.unallocatedCount, selected.size()),
                    StartDisabledReason(preview, selected.size(), queueBusy));
                ImGuiMCP::SetCursorPosY(UI::CompactLayout::FooterTop(ImGuiMCP::GetCursorPosY(), bottom,
                    UI::CompactLayout::FooterHeight(currentActions, queueHeight)));
                RenderBatchAction(preview, selected.size(), queueBusy);
            }
            if (g_mode == PanelMode::kSettings && queueWasVisible)
                ImGuiMCP::SetCursorPosY(UI::CompactLayout::FooterTop(ImGuiMCP::GetCursorPosY(), bottom, footer));
            TickQueueIfActive();
            // Start still creates/ticks the queue now. Show its newly created
            // footer next frame, when it has a real budget, without covering Start.
            if (queueWasVisible) {
                RenderQueueProgress();
            }


            if (g_captureUiState && spdlog::should_log(spdlog::level::debug)) {
                const auto size = ImGuiMCP::GetWindowSize();
                UiStateLog::Frame frame;
                frame.epoch = g_renderEpoch;
                frame.category = static_cast<std::uint8_t>(g_state.activeCategory);
                frame.main = g_mode == PanelMode::kMain;
                frame.open = g_window->IsOpen;
                frame.layout = {size.x, size.y, available.x, available.y, u, g_listHeight, display.x, display.y};
                frame.columns = renderedColumns;
                frame.queue.active = g_state.queueActive;
                frame.queue.paused = g_state.queue.IsPaused();
                for (const auto& item : g_state.queue.Items()) {
                    ++frame.queue.counts[static_cast<std::size_t>(item.state)];
                }
                if (auto event = g_uiState.Finish(frame, g_state.lastActionMessage)) {
                    spdlog::debug("{}", *event);
                }
            } else {
                g_uiState.Invalidate();
            }
            g_captureUiState = false;


        }
	}

	void OnDataLoaded()
	{
		if (!SKSEMenuFramework::IsInstalled()) {
			spdlog::warn("PanelModule: SKSE Menu Framework not installed - the panel will not be "
						 "available this session (Docs/VERIFY.md V001).");
			return;
		}

		g_window = SKSEMenuFramework::AddWindow(&RenderWindow);



		SKSEMenuFramework::SetSection("Soul Ledger");
		SKSEMenuFramework::AddSectionItem("Settings", &RenderSettingsSection);

		spdlog::info("PanelModule: window registered, F1 Mod Control Panel entry added.");
	}

	void Toggle()
	{
		if (!g_window) {
			return;
		}

        if (g_window->IsOpen) {
            RequestClose("hotkey");
            return;
        }
        SynchronizeContext();
        g_panelEpoch.fetch_add(1);
        g_scan.reset();
        Rescan();
        g_window->IsOpen = true;
	}

	void PauseQueueForSave()
	{
        g_allowCraft.store(false);
		if (g_state.queueActive && !g_state.queue.IsPaused()) {
			spdlog::info("PanelModule: pausing the queue for SaveGame (Docs/SPEC.md section 6.5).");
			g_state.queue.Pause();
		}
	}
    void ResetForLoad()
    {
        g_loading.store(true);
        g_allowCraft.store(false);
        g_contextEpoch.fetch_add(1);
        UnitInventory::Invalidate();
    }

    void CompleteLoad()
    {
        g_loading.store(false);
    }

}
