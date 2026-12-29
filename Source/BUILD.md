# Snake Grove source

This is a C11 port of the supplied Python Snake game. The game logic, controls, renderer,
audio synthesis and profile format can be tested without a Windows desktop. The Windows
adapter uses the native window system, GDI, WinMM and the per-user application data folder.

## Build on Windows x64

1. Install a 64-bit MinGW-w64 toolchain that includes GCC and GNU windres. With MSYS2,
   use a UCRT64 terminal and run `pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-binutils`.
2. Open a terminal in this source folder with the toolchain on PATH. In an MSYS2 UCRT64
   terminal run `cmd.exe //c Build-Windows.cmd`. From Windows Command Prompt run
   `Build-Windows.cmd`.
3. The new executable appears in this folder. The original packaged copy is unchanged.

## Build on Linux for Windows

Install the x86_64 MinGW-w64 C compiler, binutils and make. In this directory run
`make`. The default tool names are `x86_64-w64-mingw32-gcc` and
`x86_64-w64-mingw32-windres`. Override WINCC and WINDRES to use other paths.
The packaged game was cross-compiled with GCC 14.2.0 and MinGW-w64.

## Run tests on Linux

With a native C11 compiler and make installed, run `make test`. The tests check
movement, collisions, controls, timing, score isolation, recovery from a damaged save,
legacy JSON keys and audio buffers. A route planner plays all five courses at each speed.
The test process creates its own temporary save folder. It never opens a player's profile.

Run `make preview` to render a startup frame into preview.ppm. The preview tool can
render other states with `./grove-preview 2 > trail.ppm`. Scenes 0 through 7 cover
the start screen, play, Trail, Rush, records, help, game over and pause.
The preview uses the same drawing functions as the Windows game.

## Source map

| File | Purpose |
| --- | --- |
| game.c | Grid, courses, speeds, food, movement and scoring |
| app.c | Buttons, input queue handling, mode selection, pause and timer |
| save.c | Local JSON, legacy imports, temporary writes and backup |
| windows.c | Window, keyboard, mouse, focus, screen scaling and playback |
| pixel.c | Drawing primitives, bitmap type and logo |
| art.c | Landscape, mascot, fruit and other sprites |
| board.c | Arena, snake and eating effects |
| ui.c | Score panel, controls, menus, messages and help |
| sound.c | PCM sound generation |
| grove.rc and grove.manifest | Version, icon, standard user privileges and DPI settings |
| tests/test.c | Automated checks and simulated play |
| tools/preview.c and tools/icon.c | Offline frame and icon generators |

The ready screen has a decorative snake pose. Live play starts with the original three
segments. The first apple is in the launch lane. Later apples are selected from free cells.

To regenerate the included multi-size icon after changing the mascot, run
`cc -std=c11 tools/icon.c art.c pixel.c -lm -o make-icon && ./make-icon` in this
folder on a little-endian Linux system, then rebuild the game.

## Windows installers and releases

Build Source/SnakeGrove.exe first. From the project root, run
`./installer/build.ps1 -Compiler "C:\Program Files (x86)\Inno Setup 6\ISCC.exe"`
in PowerShell using Inno Setup 6.7.4. Keep all four files in dist together.
The online installer uses the latest stable GitHub release assets
SnakeGrove.exe and SnakeGrove.sha256 (a single SHA-256 hex digest).
The checksum detects incomplete or mismatched downloads. The release
publisher is trusted for both files.

For a new version update FILEVERSION, PRODUCTVERSION, both string versions
and the About text in grove.rc. Update README.txt. Push the changes and
a matching version tag such as v1.0.1. The Windows release workflow
publishes all four assets. Running the workflow manually on a branch
builds a test artifact without publishing a release.
