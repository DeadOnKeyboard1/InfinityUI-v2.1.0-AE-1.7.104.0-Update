# InfinityUI 2.1.8

![Platform](https://img.shields.io/badge/Platform-Windows%20x64-777777?style=for-the-badge)
![Version](https://img.shields.io/badge/InfinityUI-2.1.8-0088CC?style=for-the-badge)
![Edition](https://img.shields.io/badge/Edition-SE%20%2F%20AE-005B96?style=for-the-badge)
![Primary Skyrim target](https://img.shields.io/badge/Skyrim%20%28Primary%29-1.7.104.0-0088CC?style=for-the-badge)
![SKSE for primary target](https://img.shields.io/badge/SKSE%20%28Primary%29-2.3.1-F26D3D?style=for-the-badge)
![Distribution](https://img.shields.io/badge/Distribution-Steam%20%2F%20GOG-5865A8?style=for-the-badge)
[![License](https://img.shields.io/badge/License-GPL--3.0--or--later-80BD00?style=for-the-badge)](LICENSE)

InfinityUI lets Skyrim UI mods add or replace individual Scaleform clips. Install
the replacement DLL through Vortex or Mod Organizer 2. The package supplies
InfinityUI itself. Other UI mods supply their own files in `Data/Interface/InfinityUI`.

## Requirements

- Skyrim Special Edition or Anniversary Edition for Windows x64, including GOG.
- SKSE and the regular Address Library matching the game runtime.
- Skyrim 1.7.104.0 uses SKSE 2.3.1 and Address Library format 5.

The maintainer confirmed 2.1.8 in game after restarting Skyrim.
Steam 1.5.97.0, 1.6.1170.0 and 1.7.104.0 were checked against their EXEs.
The GOG 1.6.659.0 and 1.6.1179.0 databases were checked for the required IDs.
Skyrim VR is outside the build's runtime scope.

## Changes in 2.1.8

- Install both validated hooks together and restore the original bytes if installation fails.
- Check compressed SWF headers and verify clip identities across Scaleform callbacks.
- Reduce repeated ActionScript lookups and temporary path copies.
- Correct nested Interface paths and read INIs that use CR line endings.

## Source and credits

See [BUILDING.md](BUILDING.md) for the toolchain and exact dependency sources.
[alexsylex](https://github.com/alexsylex/InfinityUI) created InfinityUI.
DeadOnKeyboard1 prepared this compatibility update.

The combined port is distributed under GPL-3.0-or-later. The original MIT terms
and dependency notices appear in [NOTICE.md](NOTICE.md). The retained CommonLib
permissions are in [EXCEPTIONS.md](EXCEPTIONS.md).
