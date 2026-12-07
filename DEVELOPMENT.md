# Building Soul Ledger

Public release: 1.3. The approved binary reports technical build revision 1.3.7;
CMake keeps that revision so this source corresponds to the approved binary.
Rebuilding can change paths, debug information and bytes. A newly built DLL is
not the already approved release artifact.

## Dependencies

Use Windows x64, Visual Studio 2022 with a C++23 toolset and Windows SDK,
CMake 3.21 or newer, Git and vcpkg. Set VCPKG_ROOT to your vcpkg checkout after
opening an x64 Native Tools shell. The manifest pins its baseline. All dependency
licenses remain their own; see THIRD-PARTY-NOTICES.md and licenses/.

Clone with submodules, or initialize them before configuring:

```powershell
git submodule update --init --recursive
cd plugin-skse
cmake --preset vs2022-windows
cmake --build --preset release
ctest --test-dir build -C Release --output-on-failure
```

CommonLibSSE-NG is pinned at 70c1acd5261210982bd52f6d4468a082fe04d798
(alandtse/CommonLibVR, ng). Its own tests and VR target are disabled by this
consumer. The optional SOULLEDGER_COMMONLIB_PACKAGE accepts an explicitly staged
same-ABI CommonLibSSE CMake package; otherwise the pinned submodule is built.
Use matching compiler, x64 Release, dynamic MSVC runtime and runtime macros when
reusing a package. No prebuilt dependency binary is stored in this repository.

The SKSE Menu Framework SDK header is included at its documented upstream pin.
The framework DLL is installed separately at runtime; no import library is needed.

## Deployment

Builds do not copy anything into a game or mod directory by default.
SOULLEDGER_ENABLE_DEPLOY defaults to OFF. To opt in, configure both
SOULLEDGER_ENABLE_DEPLOY=ON and SOULLEDGER_OUTPUT_FOLDER to an explicit destination
SKSE/Plugins directory. That copies the DLL and default TOML; preserve existing
settings before choosing it. Never change a mod's files while the game uses them.

## Source layout

plugin-skse/src/core and include/soulledger/core contain pure product logic.
The engine adapters and UI use CommonLibSSE-NG and the framework header. Tests
exercise product logic and layout helpers; they do not run Skyrim or render SMF.
The default configuration is SKSE/Plugins/SoulLedger.toml. Some shipped diagnostic
strings cite historical implementation notes. Those literals are kept unchanged
to preserve the release's executable source; they are not build dependencies.

First-party source is copyright (c) 2026 Awrawra, GPL-3.0-only. CommonLibSSE-NG
retains GPL-3.0-or-later and its original additional permissions. The SMF SDK
retains its LGPL-2.1 license. No game records, assets, saves or credentials belong
in this repository. Development changes use a local candidata branch; only the
reviewed main snapshot is intended for publication.
