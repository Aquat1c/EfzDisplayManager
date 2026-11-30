# How EfzDisplayManager works

Revival draws EFZ's 640x480 picture and scales it to the game window.
DisplayManager adjusts that last step so the picture keeps its proportions,
with bars around it where needed. Optional filters change how enlarged pixels
look.

## Settings shared with Revival

Revival still reads `EfzRevival.ini` and creates the starting window and
backbuffer using its settings. DisplayManager keeps that starting size and
position. It does not copy those settings into a second file or change
Revival's file.

After you resize the window, DisplayManager adjusts the backbuffer to match.
Returning to the original window size restores Revival's original backbuffer
size. Set `ResizeBackBuffer=0` to keep Revival's fixed backbuffer throughout.

DisplayManager's own options live in `DisplayManager.ini`. It creates that file
if needed and fills in missing or invalid options at startup. Valid choices
and unrelated entries are kept. Close the game before editing either file.

## Fullscreen and game speed

New settings start in a window. Press `F11` or `Alt+Enter` to switch to exclusive
fullscreen. Existing settings keep the fullscreen type you chose.

EFZ keeps its own timing, which targets about 64 frames per second.
`VSync=Auto` allows tearing in exclusive fullscreen so a 60 Hz screen does
not limit the game to one frame per refresh. `VSync=0` does the same.
`VSync=1` waits for refreshes and requires a display mode of at least 64 Hz;
that waiting can add delay.

If exclusive mode is unavailable, the existing fallback uses borderless.
The log records the mode that actually started. Borderless is not a substitute
for testing exclusive fullscreen performance.

## Sending the picture to the graphics card

`DynamicUpload=Auto` enables the upload improvement on supported graphics
cards with Revival 2020 or original 1.02j. It gives the graphics driver a way
to accept the current picture without waiting for the previous upload buffer.
The picture is still uploaded and submitted in the same frame iteration.
The game does not deliberately hold it for the next frame or skip presentations
to keep a counter high.

This is a preview. It leaves the game's timing, input, replay and rollback
code in place, but graphics performance and compatibility during live matches
still need testing on more machines. Set `DynamicUpload=0` if it causes picture
problems. Other Revival builds keep their original upload path.

## Resizing with other mods

Changing the display requires recreating graphics resources. DisplayManager
asks supported overlay mods to release their resources first, then rebuild
them when the display is ready. Older overlay mods may prevent resizing.

Overlay authors can use the [compatibility guide](COMPATIBILITY.md) to add
this support. That guide also covers fullscreen changes and recovery after
switching away from the game.

## Supported versions and troubleshooting

The mod checks the exact Revival DLL before changing its running code.
It supports the known 2020, 1.02f, 1.02g, 1.02h, 1.02i and two 1.02j builds.
An unknown build keeps its native display behavior. The DLL on disk is never
modified.

`DisplayManager.log` records the detected build, settings repairs and display
changes. Attach it when reporting a problem. The [README](../README.md) covers
installation, controls and common settings.

## For developers

The rest of this page is for people changing the code. It holds the reasons
behind the code, so the source itself carries only short notes.

### Startup

EfzModManager loads each mod with `LoadLibrary` from inside its own `DllMain`,
so this DLL is loaded while Windows holds the loader lock. `DllMain` in
`src/dllmain.cpp` therefore only turns off thread callbacks, opens the log and
starts a worker thread. On process exit it touches nothing.

One step cannot wait for the worker. `LowLatencyWindow=1` has to be in place
before Revival's wrapper creates its graphics device, which happens after the
mods load. `DllMain` does that step itself: it reads the wrapper's headers and
rewrites one import slot, without waiting on anything.

The worker in `src/bootstrap.cpp` then:

1. Waits up to 120 seconds for the wrapper module. `efz.exe` imports `DDRAW`,
   so it always arrives.
2. Hashes the wrapper file on disk and reads the build timestamp from the
   loaded image. Both must match a known build in `src/profiles.h`.
3. Waits up to 120 seconds for the wrapper to create its device.
4. Removes the window's background brush (see "The paused window").
5. Adds the maximize button and the sizing border while keeping the picture
   area the same size. This runs before the hooks are installed so the resize
   logic starts from the new window size.
6. Pins the DLL in memory before any hook is published. Hooks outlive single
   calls, so the DLL is never unloaded once they are in. Only a DLL that
   installed nothing can unload.
7. Installs the hooks.
8. Disables Revival's own `Alt+Enter` by changing the key it compares against
   to one that cannot be pressed. This is done only when the mod's own toggle
   is installed and enabled, because two owners of the same key would race.
   Revival's toggle stretches the picture to 4:3; the mod's keeps its shape.

### Settings

`src/config.cpp` reads `DisplayManager.ini` and repairs it. Repair runs only
from the worker thread, never under the loader lock. Paths use the wide Win32
calls so a game folder with characters outside the system code page works. A
new file is created with `CREATE_NEW` so two startups cannot overwrite each
other. On Windows XP a path that was cut short is not terminated, so the
length is checked.

The setting names and what they mean to a player are in `DisplayManager.ini`.
A few are stored in a different form inside the DLL:

| Setting | Stored as |
| --- | --- |
| `Filter` | `Linear` = 0 (keep Revival's filter), `Point` = 1, `Sharp` = 100, `xBR` = 101. Values of 100 and above use the shader path |
| `Sharpness` | 10 to 40 in the file, used as 1.0 to 4.0 |
| `FullscreenMode` | `Exclusive` = 0, `Borderless` = 1 |
| `VSync` | 1 = wait for the screen, anything else = do not wait. The old value -1 is read as 0 |
| `LogFirst`, `LogEvery` | Log the first N final picture copies, then every Nth. 0 = never |
| `FullscreenDelayMs` | For automated tests: a delay before `Fullscreen=1` acts |
| `WindowDragResize` | Adds the sizing border. Holding an edge runs Windows' own sizing loop, which pauses the game |

`src/config_schema.cpp` exports the same settings as a table for EfzConfig+.

### Building without the C runtime

The DLL links without the C runtime so it still loads on Windows XP. The
static runtime of the toolchain imports functions that only exist from Vista
on. `tools/verify_pe.py` checks the finished DLL's header and imports.

This has consequences across the code:

- The compiler still emits calls to five memory and string functions.
  `src/nocrt.cpp` supplies them as byte loops. They are marked `noinline`,
  because otherwise the compiler turns the loop back into a call to itself.
  The build disables the intrinsic forms of those functions.
- Code that uses floating point needs the `__fltused` symbol, which is
  provided through a linker alias.
- Converting a float to an integer must not happen in the DLL. With the x87
  code generation in use, the compiler turns it into a call to a runtime
  helper that is not there. `src/geometry.cpp` rounds with integers only.
- A function with more than a page of locals calls a runtime stack probe that
  is not there either. `src/sha256_file.cpp` keeps its buffer small.
- `src/sha256.cpp` is a self-contained SHA-256. The Windows crypto API is
  avoided because its SHA-256 support on XP depends on installed patches.
- `src/format.cpp` replaces `vsnprintf`. It supports `%%`, `%c`, `%s`,
  `%d`/`%i`, `%u`, `%x`/`%X` and `%p`, with an `l` prefix, zero padding and a
  field width. It writes at most `cap - 1` characters plus the terminator and
  returns the length the full text would have had. The two entry points must
  never share a name: on 32-bit MSVC `va_list` is `char*`, so a call whose
  first extra argument is a string would pick the wrong one.
- `src/logging.cpp` appends to `DisplayManager.log` next to the DLL using
  Win32 file calls only. Opening it twice is safe, and writing does nothing
  if the file could not be opened. Logging from the per-frame hooks must stay
  rare.

### Recognizing a Revival build

`src/profiles.h` holds one entry per supported wrapper build. All addresses
are relative to where the wrapper is loaded. Every code location is compared
byte for byte against the expected instructions before it is patched, and a
mismatch leaves that feature off.

- There are two 1.02j builds, one with the renderer split out and the original
  one built with MinGW. Each is accepted only on an exact file hash and
  timestamp. The hashes come from `tools/verify_anchors.py` and from
  InGameNetplay's address list, so compare against those when editing.
  `tools/verify_anchors.py` can only check the two 1.02j builds offline.
- The 2020-generation builds (814,080 bytes) share the renderer layout and the
  patch forms of the 1.02j generation. 1.02f, 1.02g and 1.02h share the
  original's code addresses. 1.02i moves all of the drawing code by 0xB0.
- The first instructions of the drawing function are 6 bytes long in the
  2020 generation and 7 in the 1.02j generation.

`tools/find_flip.py` finds these locations in a build without symbols. It
looks for a function that calls `GetBackBuffer`, then `StretchRect`, then
`Present` through the device, treats the last `StretchRect` as the picture
copy, and collects the globals the function uses to find the renderer object.
`tools/scan_refs.py` lists references to an address, dumps data and vtables,
and disassembles.

### Patching the running wrapper

`src/detour.cpp` writes patches with every other thread suspended, after
checking the bytes it is about to replace. A suspended thread that stands
exactly on the first replaced byte may continue into the new jump. A thread
stopped in the middle of the replaced instructions is let run until it has
left them. Installation retries a bounded number of times and never waits
inside a frame or under the loader lock.

Four places in the wrapper are patched:

| Place | Why there | Form |
| --- | --- | --- |
| Start of the drawing function | The only safe point to reset the device: no surface pointer is held in a register yet, and everything is reloaded from globals afterwards | The first instructions are replaced by a jump. A trampoline in its own allocated page replays them and jumps back |
| The final picture copy | This is where the picture is scaled to the window | A 6-byte indirect call becomes a direct call plus padding. The replacement takes the same six stack arguments, so the stack is unchanged |
| The `Present` call | Needed for `LowLatencyWindow` and for frame tracing | MSVC builds: `push 0; push edi; call [eax+44h]` becomes `push edi; call hook`, and the hook removes four arguments. MinGW builds: `call [eax+44h]; sub esp,14h` becomes `call hook; nop`, and the hook leaves the five stored arguments in place |
| The reset helper | Catches the wrapper's own device resets | Matched in full against bytes taken from the known builds, then redirected. The helper has no relocations or outside calls, so the comparison works at any load address |

The `Present` patch is written from the game's own thread at the start of a
frame. In the MinGW builds the return address of the original call lies
inside the patched bytes, so no thread may be inside that call while it is
rewritten.

The hook at the start of the drawing function (`dmFlipEntryWork` in
`src/hook_flip.cpp`) handles fullscreen switches and resizes. It returns
nonzero to skip the frame. Changing the window style or resetting the device
sends messages to the game's window procedure, which can start a new frame
from inside the current one; that nested frame is skipped. After a fullscreen
switch the frame is skipped even if the switch was rolled back, because
values read before the reset are no longer valid.

### Scaling the picture

`computeOutputSize` in `src/geometry.cpp` follows SokuDisplayManager's rules.
`FitToScreen` keeps the proportions and rounds to the nearest pixel.
`IntegerScaling` uses whole multiples, and 0 means the largest that fits.
`CustomResolution` uses the given size. Every mode is limited to the window,
and a zero or negative size is rejected.

After `Present` the contents of the back buffer are undefined, so the bars
have to be filled on every frame. Only the bars are filled, up to four of
them, which costs about a quarter of filling a whole 16:9 screen.

The `Sharp` and `xBR` filters (`src/shaders.cpp`) are ported from
SokuDisplayManager. Their resources are created once the picture size is
known and again after every device reset: a texture the size of the game
picture, the two pixel shaders, a saved copy of the device state, and a small
64x64 spare target. Each frame the game picture is copied into the texture
and drawn as one rectangle.

- The rectangle is shifted by half a pixel. Without that, each output pixel
  samples exactly on a texel boundary and `Sharp` has no visible effect at
  whole-number scales.
- Other mods hook the device's end-of-scene call to draw their menus. The
  extra begin and end around the mod's own drawing would make them draw a
  second time, so the spare target is bound during those calls and their
  second drawing lands there.
- The scene is always closed, even after a failure. If the filter pass fails,
  the bars are filled again and the plain copy is used.
- If the graphics card cannot run a shader, the `Linear` path is used.

A gap of more than half a second between frames is written to the log.

### Following the window size

`src/resize.cpp` decides when the back buffer follows the window. Revival's
starting pair, for example a 640x480 window with a 1280x960 back buffer, is
recorded on the first frame. Only a size that has held for 8 frames (125 ms)
changes the back buffer: to the window size, or back to Revival's original
when the window returns to its starting size. A window smaller than 320x240
is treated as minimized and ignored. After a change, 30 frames pass before the
next one. Revival's borderless switch resizes only the window and stretches
the picture; following it keeps the picture's shape there too. A resize that
another mod refused is tried again only occasionally.

### Fullscreen

`F11` and `Alt+Enter` are read once per frame. The key state call is
system-wide, so the game window must be the active one, but key presses are
still tracked while it is not. Otherwise a key held while switching windows
would fire on return.

A fullscreen switch is treated like Revival's own: mods that take part in
resets are asked to release their resources and may refuse.

Exclusive fullscreen:

- Direct3D goes exclusive on the adapter the device was created for, and the
  wrapper always uses the default one. To go exclusive on another monitor the
  device is created again on that monitor's adapter. The wrapper's own
  Direct3D object is used for this, because a device from a second object
  would lock the wrapper out of fullscreen and video memory. The old device is
  left alone until the new one exists, and the font is released before the
  device it belongs to.
- Direct3D refuses a separate exclusive device on a secondary output of an
  adapter group, which is how one graphics card with several monitors reports
  its other outputs. Borderless is used there.
- The refresh rate must be one the adapter lists for that exact size, or the
  reset fails. The nearest listed rate is used, and a tie picks the higher.
  `VSync=1` needs at least 64 Hz because EFZ draws 64 frames a second.
- If the driver refuses exclusive mode the mod lands in borderless, so the key
  never appears dead.
- An adapter change prepared for a request that was then refused must not be
  carried into the next resize or recovery.

Direct3D puts the window into the always-on-top band on any exclusive
attempt, even a failed one, and leaves it there. That flag can only be changed
through `SetWindowPos`, so leaving fullscreen clears it explicitly. The window
frame is restored only after the device and the wrapper's surfaces are ready.
The saved window placement keeps the maximized state and the restore size.

The mouse pointer is hidden after 2 seconds without movement and shown again
when it moves. The show and hide counter in Windows is kept per thread, so
this runs on the game's thread and only ever undoes its own step.

### The paused window

Revival registers its window with the system's light grey as background and
never repaints the window itself. Windows fills the window with that grey
whenever it asks for a repaint. While the game draws, the next frame covers it
at once. While the game is paused nothing covers it, and the window stays
grey. The mod removes the background brush at startup, so the last picture
stays. It does not redraw a picture: an area newly exposed by resizing a
paused window stays empty until the next frame.

### LowLatencyWindow

`src/flip_model.cpp` redirects the wrapper's `Direct3DCreate9` import to
`Direct3DCreate9Ex`, so the device is created with a flip-model swap chain in
window and borderless mode. That swap chain never tears, and Windows can show
a borderless window directly without the compositor's extra frame.

- A flip-model swap chain needs at least two back buffers, no multisampling
  and no lockable back buffer. Exclusive fullscreen keeps the classic swap
  chain, and every reset in window mode keeps the flip model.
- Vista has the extended Direct3D but not the flip model, and XP has neither.
  Both fall back to the classic device.
- On a display slower than 64 Hz the classic device is kept. Flip-model frames
  are consumed at the display's rate, so the whole game would slow down.
- At most two frames are queued. One is too few: a borderless window shown
  directly then drops frames, about 50 of 60 on a 60 Hz screen.
- The extended Direct3D refuses managed textures, which other mods and the
  wrapper's font use. A refused texture is retried in the extended runtime's
  hidden managed pool, then as a dynamic texture. Both keep locking usable.
- Presents in window mode do not wait. A frame with no refresh left is dropped
  instead of stalling the game. The wrapper resets the device on any result
  other than success, so the extra success codes of the extended runtime, and
  a dropped frame, are returned as success.
- Capture programs that read the window's old-style surface see nothing,
  because the flip model never draws into it.

Hooks on Direct3D objects replace one entry in the shared class table inside
`d3d9.dll`. The pointer to that table inside an object is never replaced, not
even with an identical copy: doing so makes the wrapper's drawing function
hang on its first call, leaving a black window.

### Resetting the device

`src/reset_transaction.cpp` holds the order of a reset without any Direct3D
types, so the failure paths can be tested. `src/renderer_reset.cpp` connects
it to the real device.

- A reset changes the parameter block it is given, even when it fails. Every
  attempt and every rollback gets a fresh copy of the wanted parameters.
- On a lost device only reset, the cooperative-level test and release are
  allowed. Recovery therefore never waits for another mod, and neither does a
  reset Revival itself asked for.
- A refused request must leave all resources as they were. Mods already asked
  to release theirs are told the reset was cancelled.
- If the device is lost again while rebuilding, only the partly rebuilt
  resources are released before the next reset. Other mods are not asked a
  second time.
- A reset that keeps failing is retried about once a second.
- The mod manages only the wrapper's own two surfaces and its font. The
  wrapper's render target is lockable and not multisampled, and it is created
  the same way again. If one of the two cannot be created, the other is kept
  and only the missing one is retried on the next frame.
- The wrapper creates its font with the wide-character call, so the font
  description is read and written with the wide-character pair only. If the
  font fails to restore it may still hold part of its resources; it is asked
  to drop them before anything else is tried. A failure in the font library
  is never a reason to release resources it may own.
- The mod never releases a resource that belongs to another mod.

Other mods take part through the exported contract described in the
[compatibility guide](COMPATIBILITY.md). Looking for those mods takes the
loader lock, so it happens only when a reset is actually requested, never per
frame. The list is refreshed at every attempt, including retries, so a mod
loaded in between cannot be skipped. Listing the loaded modules can fail for
a moment while the loader is busy and is retried. A mod that has already
resumed is asked to release again before another reset. A mod that fails to
rebuild keeps itself closed, and its resume is retried on later frames.

### DynamicUpload and frame tracing

With `DynamicUpload` on, the surface Revival converts the game picture into is
replaced by a dynamic texture that is locked with the discard option. The
original surface is kept. Revival ignores a failed lock, so if the discard
lock fails the mod switches back to the original surface within the same
frame. The call sites for this are known only for the Revival 2020 build and
the original 1.02j build. Other builds keep their own path, because similar
addresses in a build that was not examined prove nothing.

`TraceFrames` records timing points for a fixed number of frames in memory and
writes `DisplayManager-trace.bin` from a separate thread once recording has
ended. The buffer is never freed, so that thread cannot collide with the
per-frame code. Times are raw performance-counter ticks, and
`tools/read_frame_trace.py` reads the same record layout. A successful present
says nothing about when the picture reached the screen. The settings are
handed to the game's thread only once they are complete.

### Tests and tools

- `test/renderer_reset_test.cpp` links the real reset code against fake
  Direct3D objects. No graphics card is used. Only the drawing details are
  faked; the search for other mods, the callbacks, the retry rules and the
  ownership rules are the shipped code. Each case runs in its own process,
  because the reset code keeps its device and module references for the life
  of the process. The fixture DLLs sit next to the test program.
- The retry delay is 50 ms. The test waits 80 ms, because the tick counter
  advances in steps of 15.6 ms and a 60 ms wait can measure as 47.
- `test/reset_probe.cpp` builds a DLL that owns device resources but does not
  export the contract. It is never shipped, uses a fixed address from one
  1.02j build, and must only be run in a separate matching game copy. It logs
  to `ResetProbe.log` next to itself.
- `test/profile_fixture_test.cpp` checks real wrapper files and is built only
  with `DM_BUILD_PROFILE_FIXTURE_TEST`. No game files are needed for the
  default tests.
- `test/sha256_test.cpp` is an ordinary console program covering SHA-256,
  scaling, resizing, fullscreen parameters and text formatting. Only the DLL
  is built without the C runtime.
- `tools/upload_probe.cpp` is a standalone graphics experiment. Its 64 Hz
  clock is not the game's. Build it from an x86 developer prompt and link
  `d3d9.lib`, `user32.lib` and `winmm.lib`.
- `tools/build-xp.bat` compiles each source file separately and stops at the
  first error. `tools/package.py` builds the release folder and zip.
