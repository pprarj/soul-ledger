# Changelog

## [1.3] - 2026-12-06

### New

- Best Enchantment chooses the known effect or Extra Effect pair that gives the
  highest resulting item gold value for the allocated soul gem, including charge.
  Quotes and crafting use the same selected unit and allocated gem.
- Compact blue-violet workshop with responsive columns, bounded lists and a
  bottom action bar. Name template and Start stay outside the scrolling preview.
  Inventory reads stay bound to the current table on first opening and reopening;
  pending reads are shown separately from completed empty results.

### Changed

- Close and the closing hotkey also leave the Arcane Enchanter, so returning to
  the vanilla menu rebuilds its item list.

### Fixed

- Tempered items keep their own tempering and unit attributes through the queue.
  The queue checks the unit again before each application.
- Generated names keep custom names and templates without repeating the item's
  cached tempering suffix.

### Compatibility

- Manually tested and approved on Skyrim 1.6.1170 and 1.7.104. Perks granting more
  than two effects and runtime 1.5.97 remain unverified.

## [1.2.2]

### Fixed

- The mod now loads on Skyrim 1.7.104 with SKSE 2.3.1. That SKSE refused the plugin ("must be
  recompiled for new address library") because the plugin did not declare the Address Library
  format 5 flag. The declaration is now written by hand to include it. Older SKSE versions ignore
  the flag, so the same DLL still loads on 1.6.x. The DLL also now reports its real version (1.2.2)
  to SKSE instead of 0.1.0.

## [1.2.1]

### Fixed

- Filled Black Soul Gems are now found and used. They were never offered as usable stock, so
  a batch could not consume one even with a full stack in your inventory. Reported by
  `VeryMelon84` on the Nexus page. Cause: filling a Black Soul Gem with an NPC soul swaps the
  item to a separate base object (`SoulGemBlackFilled`) that keeps its soul in the record
  instead of attaching per-stack soul data, and the code path that reads that had been turned
  off. Empty Black Soul Gems are still correctly ignored - confirmed in-game with five empty
  and ten filled ones in the same inventory.
- Azura's Star and The Black Star are now actually kept out of batches. They were meant to be
  excluded since 1.0, but the test used to identify them (the record's linked-soul-gem field)
  is not set on either artifact in the vanilla records - it is set on the ordinary empty Grand
  and Black Soul Gems instead, so the exclusion never fired and could consume the artifact.
  The mod now uses the vanilla `ReusableSoulGem` keyword, which Bethesda puts on both
  artifacts and on no ordinary gem. A mod-added reusable gem carrying that keyword is
  recognized too.

### Changed

- The "Extra Effect" enchantment limit now follows whatever your perks actually grant. It was
  capped at 2 because no higher value had been observed; a user reported a perk granting 3,
  and only the last two selections were applied. Reported by `VeryMelon84`.
- `SoulLedger.log` now records whether the reusable-soul-gem keyword resolved, and by which
  lookup, every time the panel scans. If that ever fails, it is now visible in the log
  instead of silently disabling the protection.
- The log is no longer overwritten at startup by CommonLibSSE-NG's own logger, which used to
  truncate the file, replace this mod's log format and drop `trace` to `info` in release
  builds. `SoulLedger.log` now keeps the format and detail level `Log::Init()` configures.

### Verification

- Confirmed in-game before release: a mixed batch drawing one gem of each available size
  (petty, common, black, black - 4 of 4, no failures), a full batch on Black Soul Gems with
  skill XP granted per item, empty gems correctly ignored, and a filled The Black Star in the
  inventory that the batch did not offer or consume.
- **Not verified:** the "Extra Effect" limit above two. No mod installed here grants three or
  more, so the change ships untested. It is a one-line removal of a cap and the rest of the
  chain was already written for any count, but that is an argument, not a measurement.

## [1.2.0]

### Added

- Support for Skyrim SE runtime 1.7.99 and later. The plugin is rebuilt against
  CommonLibSSE-NG v6.7.1, which reads the format 5 Address Library that those runtimes
  ship. Version 1.1.0 was built against v6.0.0, which accepts only formats 1 and 2 - on an
  updated game it resolved no addresses at all, so the mod did not work. Confirmed in-game
  on 1.7.104, end to end: disenchanted, learned the enchantment, and enchanted through the
  mod's own panel.

### Changed

- Nothing else. No behavior, no interface, and no configuration key changed - the only
  difference from 1.1.0 is the library the DLL links against. Runtime 1.6.1170 remains
  confirmed working; it was retested before this release.
- Your existing `SoulLedger.toml` can be kept as it is. The one in this package is
  identical to the one in 1.1.0, so overwriting it is optional and only resets the file to
  its documented defaults.
- The archive no longer wraps its contents in a `Soul Ledger\` folder - `SKSE\Plugins\` now
  sits at the root, so a mod manager installs it without asking you to point at the data
  directory.

## [1.1.0]

### Added

- Accessories category, covering rings, amulets, and standalone circlets.
- Other category, covering any enchantable armor slot that does not match one of the other
  seven categories - including custom slots third-party mods use for things like earrings.
  Anything the game itself already confirms as enchantable armor falls here if it is not one
  of the other seven.

## [1.0.1]

### Fixed

- Enchanting skill XP was never granted when enchanting through this mod's
  panel - items were enchanted correctly, but the native skill experience
  the vanilla Arcane Enchanter grants was never called. Reported on Nexus.
  Now granted per item, the same amount as hand enchanting.

## [1.0.0]

Feature-complete, in-game confirmed end to end across many real batches. Real execution
ships enabled by default - see "Known limitations" below.

### Added

- Combine up to two known enchantments onto the same item when the player
  has the "Extra Effect" perk (vanilla or Requiem, both grant the same
  underlying menu field) - the enchantment list becomes a checkbox
  (capped at what the perk currently allows) instead of a single-select
  radio button when the perk is active.
- Batch summary notification in the HUD ("Soul Ledger: N item(s)
  enchanted.") when a real batch finishes, in addition to the native
  per-item pickup notification.
- Black Soul Gem tracked as its own soul-gem size, independent from Grand
  Soul Gem, excluded from batches by default. Azura's Star / The Black Star
  are never used by a batch at all - enchant with either directly through
  the vanilla menu.
- Panel over the vanilla Arcane Enchanter, opened by a configurable hotkey
  (default `L`, any key, optional Shift/Ctrl/Alt modifier), built on SKSE
  Menu Framework. Does not close the vanilla menu.
- F1 Mod Control Panel entry ("Soul Ledger" > "Settings"), mirrored by a
  "Settings" button inside the panel itself: rebind the hotkey by pressing
  it (no more editing scan codes by hand), edit the default naming
  template/queue delay/pause flags/feature flags/log level live, and
  persist changes to `SoulLedger.toml` with a "Save" button.
- Six categories: Weapons, Chest, Hands, Feet, Head, Shield.
- Multi-selection of enchantable, not-yet-enchanted items from the player
  inventory, grouped by base type with a running count per stack.
- List of enchantments known by the player, filtered by the active category.
- Soul gem allocation policies: `SmallestSufficient` (default), `LargestFirst`,
  `ExactSize`, `Custom` (ordered preference list), with size exclusions and a
  toggle to reserve reusable gems (Azura's Star / The Black Star) from batch use.
- Pairing preview before running the batch: item, allocated gem, and a leftover
  summary when the gem stock falls short.
- Configurable item naming template with `{item}`, `{enchantment}`, `{soul}`,
  `{n}` tokens; empty template falls back to the vanilla automatic name.
- Sequential enchanting queue with per-item state (Pending/Running/Done/
  Failed/Cancelled), configurable delay between items, pause on save, pause
  when the Arcane Enchanter closes, resume, and cancel-remaining.
- Enchantment application via the live Arcane Enchanter menu's own effect
  calculation - not a recalculation, so perks and Fortify Enchanting apply
  exactly as they would by hand. Confirmed in-game across mixed batches of
  different weapon types with matching magnitude to a manual vanilla
  enchant. Native "item added" notification and custom naming both
  confirmed working.
- Full TOML configuration (`SoulLedger.toml`) with commented defaults for
  hotkeys, allocation, naming, queue behavior, UI, feature flags and log level.
- Generous spdlog logging to `SoulLedger.log`, including a log line before every
  destructive operation (which item, which gem, which enchantment).

### Known limitations

- `[features] enable_execution` defaults to `true` - confirmed working
  in-game across many real batches. Consumes real soul gems and items with
  no undo; the Settings page warns about this in colored text.
- The Arcane Enchanter's own item list does not refresh after a real batch
  runs - close and reopen the Arcane Enchanter between batches for the
  vanilla menu's own list to catch up. The Soul Ledger panel's own item
  list does not have this problem; a safety check also prevents
  reprocessing an already-enchanted item either way.
- `[features] reuse_dynamic_enchantment` defaults to `false` and is not
  implemented for v1.0 - each enchanted item gets its own dynamic enchantment
  form, matching vanilla behavior exactly.
- No plugin (`.esl`/`.esp`) ships with this mod - none was needed.
- Pulling items from nearby containers, disenchanting, and per-item custom
  names for identical stacks are out of scope for v1.0.

## [0.x] - Development phases (not independently released)

- Fase 0 - Discovery spike: confirmed the enchantment application path.
- Fase 1 - Pure core logic (allocation, grouping, queue state machine, TOML
  parser, name template), 47 unit tests.
- Fase 2 - SKSE plugin skeleton: CMake, logging, config loading, hotkey,
  Arcane Enchanter detection.
- Fase 3 - Inventory scan, enchantment/soul-gem classification.
- Fase 4 - UI panel (SKSE Menu Framework), preview without execution.
- Fase 5 - Real execution: `EnchantExecutor`, atomic apply/consume/XP via
  `Accept()`, queue tick, save/menu-exit pause.
- Fase 6 - Release packaging: this changelog, `README.md`, the Nexus page,
  a consolidated in-game test plan, and a final development report.


## Interno1.3.2 - etapa visual1.3.0 - 2026-12-04

- Oficina azul-violeta nativa SMF: painel completo, padding, colunas responsivas,
  fila separada e Settings local. Sem alteracao da logica de encantamento.
- Candidata somente bancada, nao publicacao; validacao nativa ainda pendente.


## Interno1.3.3 - diagnostico1.3.0 - 2026-12-04

- Snapshot debug ui_state por mudanca do estado usado pelo render; nao altera
  visual, selecao, calculos ou configuracoes. Candidata somente bancada.
