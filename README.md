# Soul Ledger

Batch enchanting for Skyrim Special Edition and Anniversary Edition.
SKSE plugin by Awrawra; no ESP/ESL or plugin slot.

Select items at an Arcane Enchanter, choose known enchantments and a soul gem
policy, then run the batch. Best Enchantment chooses the combination with the
highest resulting item gold value for the allocated soul gem, including weapon
charge and Extra Effect. Tempering and custom names stay with the selected unit.

The compact blue-violet workshop keeps Name template and Start below the lists.
Close or the closing hotkey also leaves the Arcane Enchanter. Refresh reads the
current table; a pending inventory read is shown separately from an empty result.

Version 1.3 was manually tested and approved on Skyrim 1.6.1170 and 1.7.104.
Perks granting more than two effects and runtime 1.5.97 are not verified.

## Requirements

- SKSE64 for your game version
- Address Library for SKSE Plugins for your game version
- SKSE Menu Framework (v3)

Install the DLL and TOML through your mod manager. Keep your existing TOML to
retain your hotkey and settings. Open an Arcane Enchanter, then press the panel
hotkey (default L). Settings are also available in the F1 Mod Control Panel.

See [the changelog](CHANGELOG.md) and [build instructions](DEVELOPMENT.md).
Source is licensed under GPL-3.0-only; see [LICENSE](LICENSE). Built with CommonLibSSE-NG (alandtse/CommonLibVR,
`ng` branch) and SKSE Menu Framework (QTR-Modding).
