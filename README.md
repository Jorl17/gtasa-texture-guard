# Texture Guard

Fixes a crash at the address `0x7FDCFC` that can happen when you use [SA Proper Shaders](https://www.patreon.com/djjr) and [Weapons on Straps](https://libertycity.net/files/gta-san-andreas/250956-weapons-on-straps-and-in-holster-on-cj.html) together.

This is one part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). If you have the Steam or the Rockstar version, downgrade it to 1.0 US first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [SA Proper Shaders](https://www.patreon.com/djjr) 12-26 by Junior_Djjr and Jéssica Natália.
- [Weapons on Straps](https://libertycity.net/files/gta-san-andreas/250956-weapons-on-straps-and-in-holster-on-cj.html) 0.9.1, the build of 20 March 2018.
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), to build the add-on. There is no finished file to download yet.

## Install

1. Install everything under "What you need".
2. Download this repository and build the add-on, see [Build and tests](#build-and-tests). You get the file `AppRecipes.TextureGuard.asi`.
3. Close the game. Make a new folder in `modloader`, for example `modloader/Texture Guard`, and copy `AppRecipes.TextureGuard.asi` into it.
4. Start the game. Then open `AppRecipes.TextureGuard.log`, which is in the same folder. The line `1.0.0 on.` means that the add-on works.

To remove the add-on, delete that folder.

I normally install my whole game with [App Recipes](https://github.com/Jorl17/app-recipes), my personal installer. You do not need it here.

## How it works

**The problem.** RenderWare, the graphics engine of the game, remembers which picture (raster) is set in each texture stage. After [Proper Shaders](https://www.patreon.com/djjr) has drawn something directly with Direct3D, it writes -1 there, so that the next picture is always set again. [Weapons on Straps](https://libertycity.net/files/gta-san-andreas/250956-weapons-on-straps-and-in-holster-on-cj.html) reads the remembered picture before it draws a strap and sets it again afterwards. When the value is -1, the game uses it as an address, and crashes.

**The fix.** -1 means that the picture is not known, so there is nothing to set. In that case we return at the start of `_rwD3D9RWSetRasterStage`. For all other values, the function runs as before.

In the log, there is a line when this happens for the first time.

### Addresses in gta_sa.exe 1.0 US

We read, call or change these addresses:

| Address | Name in the source | What it is |
|---|---|---|
| `0x7FDCD0` | `SET_RASTER_STAGE` | int __cdecl _rwD3D9RWSetRasterStage(RwRaster *, uint32_t stage) |

## Build and tests

Put the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) in `PATH` and run this in a shell such as [Git Bash](https://git-scm.com/downloads):

    sh build.sh

The test runs the function of your own `gta_sa.exe` with a stand-in for Direct3D, before and after the change. It does not start the game:

    test_texture_guard.exe <gta_sa.exe>

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods belong to their authors. This project has no connection to them.
