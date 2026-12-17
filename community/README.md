Track Workshop 1.0.3

Edit wheels and suspension directly in the Stormworks vehicle workbench.
Windows x64. Supported game build for this release: Stormworks 1.15.33
(Steam 27424410). Tested loader target: SWML 5.0.1. The editor checks
the game build and disables workbench access on unrecognized builds.
Client-side mod. Multiplayer compatibility has not been tested.

Getting started
1. Enable Track Workshop in SWML and start the game. No world mod selection
   is required. Keep only one copy of this mod active.
2. At the workbench, press Tab and search for hub under Vehicle Control.
   Place Track Workshop - Drive Hub on each side. Mirror across X.
   This editor works with its own hubs. It cannot convert vanilla tracks.
3. Press F7 or F6. Choose EN for English or JA for Japanese (default).
   Drag a wheel, hold Shift to lock an axis, or type a value in the panel.
   Check the linked sides before applying.
4. Back up the vehicle XML and matching component folder first. Apply
   changes the workbench vehicle. Save under a new name. Stormworks Undo
   cannot reverse an applied change.

Controls and limits
Ctrl+Z undoes up to 40 draft edits. Cancel discards the whole draft.
Closing preserves the draft and hides guides. Tracks remain visible.
Change shortcuts in SWML Settings. Use None to disable a shortcut.
When Apply is unbound, Enter outside a number field can spawn the vehicle
and discard a draft. Use the on-screen Apply button.
The editor reads the first 32 supported hubs and draws up to 512 parts
per track. For long tracks, increase pitch or disable split shoes.
New Drive Hubs are silent. Older compatible hubs keep their sound controls.
Experimental arms and axles may appear distorted as the vehicle turns.

Active suspension
Connect the same composite signal to both Suspension Control ports.
Number channels in metres: 1 lift, 2 front up (+Z), 3 right up.
Zero returns to neutral. Linked editing does not create wiring.

Updates
For a manual installation, close the game and SWML first. Move the old
mod folder outside mods, install the new version and restore only
settings.overrides.ini if needed. Do not mix DLLs or script versions.

Source and support
https://github.com/okamuru/TrackWorkshop
Japanese guide
https://github.com/okamuru/TrackWorkshop/blob/main/swml/README.ja.md
