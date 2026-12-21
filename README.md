# Track Workshop

Edit tracks directly on a vehicle in the Stormworks workbench. Drag a wheel to move it, adjust suspension travel and track pitch, or link both sides and edit them together. Tracks remain visible when you close the panel.

**SWML Community 1.1.4 · Windows x64 · English and Japanese**

[Player guide / 操作説明](community/README.md) · [Changes since 1.0.3](community/CHANGELOG.md) · [Build and test](COMMUNITY_BUILD.md)

**Back up your vehicle XML and its matching component folder before editing.** Starting an edit on a compatible older Drive Hub updates the workbench vehicle immediately. Save the vehicle under a new name to keep it. Discard and Stormworks Undo cannot reverse the update.

**編集前に車両XMLと同名の部品フォルダをバックアップしてください。** 対応する旧版の履帯は編集開始時に作業台上で自動更新されます。更新結果を残すには車両を別名で保存してください。

## Getting started

1. Install Track Workshop from the [SWML](https://swml.kivts.net/) Community list and enable it. Keep one copy active. Check the version in the launcher.
2. At the workbench, search for **hub** and place a **Track Workshop - Drive Hub** on each side, mirrored across X.
3. Open the panel with **F7** or **F6**. Drag a wheel or enter values. The blue info buttons explain each setting. Verify the linked sides before applying edits.

![The workbench with linked tracks, a selected wheel and the English layout controls](docs/workbench.jpg)

*Earlier workbench view from 1.0.1. The settings and layout have since changed.*

## Compatibility

This unofficial client mod includes a native DLL. It reads the active workbench, uses the game's rendering and input systems and registers edited components in memory. The editor checks the game build before connecting. Game updates can break compatibility. Multiplayer is untested.

The panel retains 40 draft actions. It reads the first 32 supported hubs, with up to 512 rendered parts per track. There is no edit quota. The game can retain additional component definitions in memory until exit.

## Source and credits

The SWML Community source directory is [community](community). The older manual build scripts are retained for the [1.0.2 release](https://github.com/okamuru/TrackWorkshop/releases/tag/v1.0.2).

Track Workshop is an independent mod. Stormworks and its game assets belong to Geometa and its licensors. SWML is developed by kiVts. The new hub uses a filtered excerpt of [craigsmith's M4 recording](https://freesound.org/people/craigsmith/sounds/438120/) (CC0), muted by default. See the [license and third-party notices](community/LICENSE).
