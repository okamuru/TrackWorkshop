# Track Workshop 1.0.2

Windows x64 | Stormworks 1.15.33 | SWML 5.0.1 | Single player
Select EN in the workbench for English, or JA for Japanese (default).
This choice is saved in SWML. You can also change English UI under Settings
before launch. This setting controls Track Workshop, not the game or loader.
Japanese instructions are in README.ja.md.

Close the game and SWML. Extract track_workshop into the loader's mods folder.
Enable Track Workshop in SWML. No world mod selection is required.
In the workbench, press Tab and search for hub under Vehicle Control.
Double-click Track Workshop - Drive Hub. Place one per side, mirrored on X.

Open with F7 or F6. Start editing and drag a wheel. Shift locks the axis.
Ctrl+Z undoes a draft change. Apply updates the workbench. Save As in Stormworks
to keep a copy. Game Undo after Apply is unsupported. Close the panel to hide
guides. Alt+drag a wheel to reopen. Tracks remain visible with the panel closed.

Change shortcuts in Settings. Press Enter to confirm, then restart the game.
Check None to disable a key without erasing it, or type None in the key field.
If Apply is unbound, Enter can spawn the vehicle and discard your draft.
Enter and Escape still control numeric entry. A hidden draft accepts shortcuts.

There is no per-session edit quota. The game retains new definitions in
memory. Identical results reuse an existing definition. Undo keeps the last
40 draft actions. Cancel discards the draft, including earlier changes.
The editor reads the first 32 supported hubs. X mirroring is supported.
Keep each side within 512 rendered parts. Increase pitch or avoid split shoes
if a long track hits that limit. Arms can distort as the vehicle rotates.
Multiplayer is untested.
Only recognized game builds can connect to the workbench.

Manual updates: back up your mod folder outside mods, install the new folder,
and restore only settings.overrides.ini. Back up vehicle XML files together
with their matching component folders. Disable in SWML and restart to remove
the inventory entry. Saved vehicle components remain intact.

New Drive Hubs are silent. The volume control is only shown for compatible hubs with sound. Tracks saved with older versions keep their embedded audio. This build is distributed manually. The component uses wheel and link models from Stormworks (Geometa). QuickJS license included.
