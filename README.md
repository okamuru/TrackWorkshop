# Track Workshop

Edit tracks directly on a vehicle in the Stormworks workbench. Drag a wheel to move it, adjust suspension travel and track pitch, or link both sides and edit them together. Tracks remain visible when you close the panel.

**Windows x64 · Stormworks 1.15.33 · SWML 5.0.1 · Single player**

[Download 1.0.2 for SWML](https://github.com/okamuru/TrackWorkshop/releases/download/v1.0.2/TrackWorkshop-SWML-1.0.2.zip) · [English guide](swml/README.md) · [日本語の操作説明](swml/README.ja.md) · [Release notes](CHANGELOG.md)

![The workbench with linked tracks, a selected wheel and the English layout controls](docs/workbench.jpg)

*Workbench screenshot from 1.0.1. In 1.0.2, new Drive Hubs are silent. Older hubs retain their embedded audio.*

## Get started

1. Close the game and SWML. Extract the **TrackWorkshop-SWML-1.0.2.zip** release asset into SWML's `mods` folder. Check for `mods/track_workshop/mod.ini`.
2. Enable **Track Workshop** in SWML and launch the game. In the workbench, press **Tab**, search for `hub` and place **Track Workshop - Drive Hub** on each side. Mirror across X. Vanilla tracks cannot be converted.
3. Press **F7** or **F6**. Click **EN** beside the units button for English. **JA** returns to Japanese. SWML remembers your choice.
4. Drag a wheel. Hold **Shift** to constrain movement. **Ctrl+Z** undoes draft changes. Verify the linked sides before applying.

**Back up the vehicle XML and its matching component folder first.** Apply changes the current workbench vehicle. Save under a new name. Stormworks Undo cannot reverse an applied change.

## Compatibility

This unofficial client mod includes a native DLL. It reads the active workbench, uses the game's rendering and input systems and registers edited components in memory. The editor checks the game build before connecting. Game updates can break compatibility. Multiplayer is untested.

The panel retains 40 draft actions. It reads the first 32 supported hubs, with up to 512 rendered parts per track. There is no edit quota. The game can retain additional component definitions in memory until exit.

## Build and test on Windows

Use a Windows x64 desktop with OpenGL 3.3 or newer, MinGW-w64 x64 (GCC and G++), Python 3.13, Node.js and Git on PATH. The build reads three wheel and track meshes from your installed game and four headers from the [SWML SDK](https://github.com/kiVts/swml/tree/7a561e2c4f2f02dffef6cac4ad1134d235b3e1db/sdk). It verifies these inputs by SHA-256. Keep the SDK checkout next to this repository.

From the root of this repository in PowerShell, run

```powershell
git clone https://github.com/kiVts/swml.git ../swml
git -C ../swml checkout 7a561e2c4f2f02dffef6cac4ad1134d235b3e1db
$env:SWML_SDK = (Resolve-Path ../swml/sdk).Path
$env:STORMWORKS_DIR = 'C:\Program Files (x86)\Steam\steamapps\common\Stormworks'
$env:PYTHONUTF8 = '1'
python -B build_swml.py
```

Adjust the game path for other Steam libraries. The build regenerates the component, compiles the DLL, runs the mock workbench and rendering tests and writes `out/test-*/track_workshop.zip`. It does not install the mod. Run `python -B run_soak.py 60` for an optional one-minute local test.

## Credits

Track Workshop is an independent mod for Stormworks. Stormworks and its game assets belong to Geometa and its licensors. [SWML](https://swml.kivts.net/) is developed by kiVts. The loader and SDK are separate dependencies. QuickJS is bundled under its [own license](stormworks-live-tuner/windows/vendor/quickjs-2026-06-04/LICENSE).
