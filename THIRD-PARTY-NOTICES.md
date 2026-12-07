# Third-party notices

Soul Ledger first-party source is copyright (c) 2026 Awrawra, GPL-3.0-only.
See LICENSE. Third-party code keeps its original copyright and license grants.

## CommonLibSSE-NG

https://github.com/alandtse/CommonLibVR
Pin: 70c1acd5261210982bd52f6d4468a082fe04d798, ng, 6.7.1.
GPL-3.0-or-later with the original additional permissions in EXCEPTIONS.md.
The unmodified submodule carries COPYING, EXCEPTIONS.md and its MIT notices.
Copies are retained in licenses/CommonLibSSE-NG-COPYING.txt,
CommonLibSSE-NG-EXCEPTIONS.txt and CommonLibSSE-NG-MIT.txt. No third-party grant
is replaced by the first-party SPDX notices.

## SKSE Menu Framework v3 SDK

https://github.com/QTR-Modding/SKSE-Menu-Framework-3
Pin: f93a7290f08f7f2666ee3c604afa2dc25dcd03b1.
Upstream resources/SKSEMenuFramework.h is vendored without code changes.
Header SHA256: 4dca8c4ec8be278b87858bd7ce9094a36696dd89f44c1b860b2b9e1fcfb1cd78.
The original GNU LGPL version 2.1 LICENSE is retained beside the header and
in licenses/SKSE-Menu-Framework.txt. LICENSE SHA256:
20c17d8b8c48a600800dfd14f95d5cb9ff47066a9641ddeab48dc54aec96e331.
The SDK dynamically resolves a separately installed framework DLL, which is
not included in this source repository or release package.

## Other build components

Original copyright/license texts are retained in licenses/ for DirectXMath,
DirectXTK, fmt, rapidcsv and spdlog from the installed vcpkg packages used by the
approved build. Windows system libraries are provided by the Windows SDK.
CommonLib's patch-safety decoder uses MinHook v1.3.4 hde64; its original license
is retained in licenses/minhook.txt. Dependency source and build requirements
remain available at the pinned submodule and manifest baseline.

No Bethesda game records, meshes, textures, scripts or other game data are
redistributed here. Obtain SKSE and game files from their respective providers.
