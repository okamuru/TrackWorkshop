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
git -C swml checkout fad2c3af88db00c75739c39fd123cf32f4ff2503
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
on Apply. It does not write vehicle saves. Back up and save as a new vehicle.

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
  The initial 7,202 numbers are the mount mesh from
  stormworks-track-builder/assets/stock_mount_x.mesh. Long XML lines
  describe legacy hub versions. The script includes Lua source templates.
* Khronos OpenGL declarations are a subset of glext.h. Both dependencies
  include their notices in src/third_party and the runtime LICENSE.
* The Drive Hub is a Stormworks component built with the game's SDK
  component_mod_compiler.com with -s. Its inputs are track.xml,
  track_frame.mesh, stock_roller.mesh, stock_link.mesh, stock_drive.mesh,
  editor_preview.mesh, track.lua and the silent track_rattle.ogg.
  Three stock wheel and link meshes originate in Stormworks. Game content
  remains subject to its owners' terms. No game executable or SDK ships.
