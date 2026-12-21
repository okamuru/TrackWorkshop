# Track Workshop for SWML Community

Use `community/` as the source directory. It contains the complete mod.
The older `swml/` tree and the root build script are for the manual release.
The two builds share a mod ID and should never be enabled together.

## Reproduce the client build

Start in an empty staging directory in a Visual Studio 2022 x64 Native Tools
prompt with a Windows SDK, CMake 3.24 or newer, Ninja, Python 3 and luac on PATH.
The commands below use PowerShell. Set $repo to this checkout first.

```powershell
git clone https://github.com/kiVts/swml.git swml
git -C swml checkout d8882da03336dcd10bdca2c4d42bade8a8659f81
Copy-Item -LiteralPath "$repo/community" -Destination track_workshop -Recurse
cmake -S track_workshop -B bin -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build bin
python -B "$repo/test_community.py" --soak
```

The local CMake project uses the SDK's swml_add_mod with C17, C++20 and
the static runtime. The SWML service generates its own project. Ship the
runtime files named in the publishing requirements and track_workshop.dll.
Keep the asset bytes intact. The host tests use a simulated workbench and
a real WGL context. They require an interactive Windows desktop.

## Additional SWML tuning checks

In the same temporary staging directory, use Node.js 22+ and Lua 5.4.
Run the generated scripts only with the bundled test component.

~~~powershell
cl /nologo /std:c17 /utf-8 /O2 /Itrack_workshop/src "$repo/swml/row110.c"
./row110.exe
node "$repo/swml/tuning.cjs" track_workshop/content/data/components/tw_drive_hub.bin
lua "$repo/swml/dynamics.lua"
lua "$repo/swml/grip.lua"
~~~

The C checks cover geometry and suspension. The JS checks bake the stock
and alternate drives twice, and the Lua fixture supplies flat ground and
records component impulses. The fixture does not model high-speed handling.

## What runs

The editor runs on the client. The SWML callbacks obtain the game base,
watch the workbench and file views, draw the scene and panel, and expose
the editor service. The named C exports are the SWML entry point,
the editor interface and the document owner's message adapter.

The DLL reads the running game image to match a supported build by size
and SHA-256. It uses build-specific offsets, a presentation-thread stack
walk and memory checks to find the live vehicle, components and camera.
It registers the packaged Drive Hub with the chooser and uses game
functions to update the selected in-memory definitions and Lua bindings
on Apply and when editing starts on a recognized older hub. The automatic
path recompiles only outdated members from their entry snapshots, checks
the round trip, and uses the same document and port checks as Apply. It
does not write vehicle saves. Back up before editing and save as a new vehicle.

The client subclasses the game window on its own thread for shortcuts,
numeric input and dragging. Unhandled messages follow the original
window procedure. A single toolbar scanline distinguishes file dialogs
from the workbench. The mod uses OpenGL extension lookups, scene depth
and the game camera for the preview. It uses SWML logging and settings.
There is no independent networking, child process or global input hook.

## Dependencies and data

* QuickJS-NG v0.18.0 from [upstream](https://github.com/quickjs-ng/quickjs/tree/d7215b0ad3fc2c562e8317fd9bca058fd4863804).
  The vendored core omits the bytecode reader and writer, precompiled
  built-ins, OS bindings and unused x87 code. It includes MSVC portability
  edits. The only JS entry point is readable assets/workshop.js via
  SWML asset_read, checked by SHA-256. Vehicle data is passed as bytes.
  The 7,202-byte stock mount is a separate geometry asset at
  `community/assets/stock_mount_x.mesh`. It is identical to
  `stormworks-track-builder/assets/stock_mount_x.mesh`. The loader
  checks its length and SHA-256 before passing it as an ArrayBuffer.
  The script includes exact legacy XML pairs and Lua source templates.
  It does not execute user Lua.

  Entry points for source inspection:

  - `src/plugin.cpp` reads both fixed asset names through the SDK.
  - `src/engine.inc` sets up QuickJS, compiles the verified source with
    `JS_Eval` and calls `compileTrack`. Only the base language, parser,
    regular expressions, JSON, maps/sets and typed arrays are initialized.
  - `assets/workshop.js` uses `trackGeometry` for the preview and
    `bakeLayout` to rebuild a component. Axle field indices correspond
    to the doubles in `src/shared.h`.
  - `src/present.hpp` obtains OpenGL extension functions through
    `wglGetProcAddress` for the active context.
  - `src/workbench_window.hpp` subclasses only the game's own window
    on the owning thread and forwards unhandled messages.
  - `src/bench.hpp` checks live placements and port objects before
    and after binding. `src/workshop.c` validates the automatic update
    before handing the batch to the workbench.

* Khronos OpenGL declarations are a subset of glext.h. Both dependencies
  include their notices in src/third_party and the runtime LICENSE.
* The Drive Hub is a Stormworks component built with the game's SDK
  component_mod_compiler.com with -s. Its inputs are track.xml,
  track_frame.mesh, stock_roller.mesh, stock_link.mesh, stock_drive.mesh,
  editor_preview.mesh, track.lua and track_rattle.ogg (filtered loop from [craigsmith, CC0](https://freesound.org/people/craigsmith/sounds/438120/), muted by default).
  Three stock wheel and link meshes originate in Stormworks. Game content
  remains subject to its owners' terms. No game executable or SDK ships.
