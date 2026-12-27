# Texture Guard

Stops a crash at `0x7FDCFC` when [Proper Shaders](https://www.patreon.com/djjr) and [Weapons on Straps](https://libertycity.net/files/gta-san-andreas/250956-weapons-on-straps-and-in-holster-on-cj.html) are used together.

An add-on for GTA San Andreas. It is part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game. That repository lists all the parts.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). Other versions have other addresses, and Steam and Rockstar copies must be downgraded first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [SA Proper Shaders](https://www.patreon.com/djjr) 12-26 by Junior_Djjr and Jéssica Natália.
- [Weapons on Straps](https://libertycity.net/files/gta-san-andreas/250956-weapons-on-straps-and-in-holster-on-cj.html) 0.9.1, the build of 20 March 2018.

## Install

1. Install everything under "What you need".
2. Build the add-on, see "Build". There are no ready builds here yet.
3. Close the game and put the `.asi` file into a new folder in `modloader`, for example `modloader/Texture Guard/`.
4. Start the game. The `.log` file next to the add-on says whether it works. To remove the add-on, delete the file again.

I install my own setup with [App Recipes](https://github.com/Jorl17/app-recipes), my personal tool that puts a whole modded game together from a recipe. You do not need it for this add-on.

## How it works

AppRecipes.TextureGuard.asi 1.0.0: ignores a raster of -1 in GTA San Andreas 1.0 US.

RenderWare remembers the raster of each texture stage. Proper Shaders writes -1 there after it has drawn with
Direct3D, so that the next raster is always set again. Weapons on Straps reads the remembered raster before it draws a
strap and sets it again afterwards. When that raster is -1, the game reads memory at that address and crashes.

-1 means that the raster is not known, so there is nothing to set. We return at the start of
_rwD3D9RWSetRasterStage, and RenderWare still remembers the raster that was set last.

AppRecipes.TextureGuard.log, next to the .asi, contains the first time that this happens.

## Addresses

What we read, call or change in `gta_sa.exe` 1.0 US, with the names from the source:

| Address | Name | |
|---|---|---|
| `0x7FDCD0` | `SET_RASTER_STAGE` | int __cdecl _rwD3D9RWSetRasterStage(RwRaster *, uint32_t stage) |

## Build

`sh build.sh`, with the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (i686) in `PATH`.

Tests: `test_texture_guard.c`. The comment at the top of each one says how to run it.

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods to their authors. This project has no connection to them.
