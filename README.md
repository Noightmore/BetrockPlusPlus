# BetrockPlusPlus/Betrock++

![C++23](https://img.shields.io/badge/Language-C%2B%2B23-5E96CF)
[![Issues](https://img.shields.io/github/issues/OpenBetaGroup/BetrockPlusPlus)](https://github.com/OpenBetaGroup/BetrockPlusPlus/issues)
[![Pull requests](https://img.shields.io/github/issues-pr/OpenBetaGroup/BetrockPlusPlus)](https://github.com/OpenBetaGroup/BetrockPlusPlus/pulls)
[![OpenBeta](https://img.shields.io/badge/OpenBeta-Discord-purple)](https://discord.gg/JHTz2HSKrf)

A full, from-scratch reimplementation of Beta 1.7.x into C++.

## Goals

1. Betrock++ should be capable of acting as a drop-in replacement for the Java Server
2. Functionality may be extended where desired or necessary, but generally compatibility and faithfulness will be prioritized
3. Cross-platform (Windows, Linux, MacOS, etc.)
4. Fully open-source: Anyone can fork, commit and contribute however they please
5. Unless something requires decompiled code for the sake of accuracy, none will be used or referenced. If it **is** used for anything, it'll be very clearly marked as such in the code via comments. At most it'll serve as a reference for what not to do, and what architectural or implementation pitfalls we should avoid

## Community

This is another project that's part of/worked on by the OpenBeta Community. We have a [Discord Server](https://discord.gg/JHTz2HSKrf) and [Website](https://openbetagroup.github.io)!

## Running

Grab the [latest build from the Releases tab](https://github.com/OpenBetaGroup/BetrockPlusPlus/releases/latest), choose the build that you need for your OS, then just run it wherever you need!

### Infdev terrain

Set `generator` in `server.properties` to choose the Overworld terrain. Everything else stays Beta 1.7.3.

| Value         | Terrain                                                                          |
| ------------- | -------------------------------------------------------------------------------- |
| `beta173`     | Beta 1.7.3 (default)                                                             |
| `inf20100327` | Infdev 20100327 terrain shape, with Beta 1.7.3 surface blocks, caves, ores, etc. |

The generator isn't stored in the world, so choose it before creating one and keep it set. Changing it later leaves visible borders between old and new chunks.

### Structures
Set `generate-structures=true` in `server.properties` to add the following to the overworld. It is off by default, and works with every `generator`.

- **Brick pyramids**, as in early Infdev. There's one in every 1024x1024 block region.
- **Abandoned camps**, with a tent, a bed, a furnace with some coal and a campfire that can be lit. The chest always has cooked porkchops and leather, a 90% chance of flint and steel, a 15% chance of iron gear and a 5% chance of a diamond item.
- **Fisherman's rests**, a hut with a dock, next to larger bodies of water. There's at most one in every 256x256 block region. The chest always has two or three fishing rods and a boat, and the same chances of iron and diamond as a camp.
- **Mineshafts**, a hole with a ladder and torches that goes down 50 blocks, or until it reaches bedrock. The chest next to it always has torches, a 90% chance each of a wooden and a stone pickaxe, 30% of an iron one and 5% of a diamond one. These are rare, but 30% of villages have one too.
- **Villages**, with gravel paths, lamps and a random mix of houses, farmer's houses and blacksmiths. There's at most one in every 512x512 block region. The blacksmith's chest has a 2% chance of a diamond item.

Camps and fisherman's rests are always at least 256 blocks away from any village.

Only newly generated chunks are affected, so existing worlds keep what they already have.

## Bug Reporting

If you encounter a bug, inaccuracy or other issue, please file an issue here on Github. Check if a similar issue has already been reported, and roughly follow the same sort of style we use. Provide as much info as you can!

If you don't have a Github account, please report the issue on Discord, though this is generally discouraged.

## Hardware Requirements

To find out what's needed to run the project, please see the [recommended hardware requirements on the hardware page](./HARDWARE.md#recommended-specs-server).
The server can be run on lesser hardware, though the experience may not be ideal.

## Building

Please read the [BUILDING](./BUILDING.md) page.

## FAQ

Please read the [FAQ](./FAQ.md) page.

## Contributing

Please read the [CONTRIBUTING](./CONTRIBUTING.md) page.

## Addons

We provide a C ABI that allows for the creation of addons.
This feature is still in its infancy, so don't expect it to be reliable or stable just yet.
None the less, a few addons exist to demonstrate what's possible.

- [bpa_lua](https://github.com/OfficialPixelBrush/bpa_lua): A lua plugin API for easier plugin development
- [bpa_discord](https://github.com/OfficialPixelBrush/bpa_discord): Discord chat integration
- [bpa_offauth](https://github.com/OfficialPixelBrush/bpa_offauth): Offline-mode authentication (in-server login)
- [beta-map](https://github.com/jomner/beta-map): Isometric web map for Minecraft Beta (McRegion) worlds (uses `bpa_lua` to get live player positions)

For anyone curious in how to use the addon C ABI, check our [addon_api.h](./include/addon_api.h) file to see what interfaces are available.

## Related projects

- Beta++ by JcbbcEnjoyer: Beta 1.7.3 Client written in C++
- [Technical Beta Wiki](https://openbetagroup.github.io/beta-wiki): Technical protocol and implementation reference (any findings are documented here)
- [LibreProg](https://github.com/OpenBetaGroup/LibreProg): Fully FOSS Beta 1.7.3 textures, sounds, etc. (will be used for default textures for Client)
- [LegacyMcServer](https://github.com/OfficialPixelBrush/LegacyMcServer): Beta 1.7.3 Server written in C++ (some code was adopted from this)

## Credits

- Markus "Notch" Persson & Mojang, for creating Minecraft. https://www.minecraft.net/
- Barak Shoshany. Licensed under the MIT license. BS::thread_pool. https://github.com/bshoshany/thread-pool
- Keith Potz. Licensed under the MIT license. CrashCatch. https://github.com/keithpotz/CrashCatch
- Dugy. Licensed under the MIT license. quick_arg_parser. https://github.com/Dugy/quick_arg_parser
- Andre Weissflog. Licensed under the zlib license. sokol. https://github.com/floooh/sokol
- Micha Mettke. Licensed under the MIT license/Public Domain. sdefl & sinfl. https://github.com/vurtun/lib

## Star History

<a href="https://www.star-history.com/?repos=OpenBetaGroup%2FBetrockPlusPlus&type=timeline&legend=bottom-right">
 <picture>
   <source media="(prefers-color-scheme: dark)" srcset="https://api.star-history.com/chart?repos=OpenBetaGroup/BetrockPlusPlus&type=timeline&theme=dark&legend=bottom-right&sealed_token=SiCPUTgIUA-J_nSNcOU255DhQcl9bI97c4J8pNGJ9H4SeGNcr2x9AIZCUyciKwnWu5iaPMBpR4jH4zbKPNe2eER55IKQuu1AjYEKt_HRJ0inpQtePnebJMKz9p6VF4Ffj2fBtcVkhnj2OCTm-tGDL_zD4Knq2lWGpJrYml1hH_bRvDJM4I2K_mlmapI9" />
   <source media="(prefers-color-scheme: light)" srcset="https://api.star-history.com/chart?repos=OpenBetaGroup/BetrockPlusPlus&type=timeline&legend=bottom-right&sealed_token=SiCPUTgIUA-J_nSNcOU255DhQcl9bI97c4J8pNGJ9H4SeGNcr2x9AIZCUyciKwnWu5iaPMBpR4jH4zbKPNe2eER55IKQuu1AjYEKt_HRJ0inpQtePnebJMKz9p6VF4Ffj2fBtcVkhnj2OCTm-tGDL_zD4Knq2lWGpJrYml1hH_bRvDJM4I2K_mlmapI9" />
   <img alt="Star History Chart" src="https://api.star-history.com/chart?repos=OpenBetaGroup/BetrockPlusPlus&type=timeline&legend=bottom-right&sealed_token=SiCPUTgIUA-J_nSNcOU255DhQcl9bI97c4J8pNGJ9H4SeGNcr2x9AIZCUyciKwnWu5iaPMBpR4jH4zbKPNe2eER55IKQuu1AjYEKt_HRJ0inpQtePnebJMKz9p6VF4Ffj2fBtcVkhnj2OCTm-tGDL_zD4Knq2lWGpJrYml1hH_bRvDJM4I2K_mlmapI9" />
 </picture>
</a>

## Legal Disclaimer

NOT AN OFFICIAL MINECRAFT PRODUCT. NOT APPROVED BY OR ASSOCIATED WITH MOJANG OR MICROSOFT
