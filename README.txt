SNAKE GROVE    /    1.0.1  /    WINDOWS x64

Extract the ZIP and double-click SnakeGrove.exe. No installer, Python,
internet connection or administrator privileges are needed to play.
This is an unsigned Windows desktop build.

FIRST RUN
Choose Classic, Trail or Rush with the arrows beside the mode name.
Pick a speed, then click Play or press Space. Steer before you hit
the edge. The snake starts moving to the right. Each apple adds one
segment. Avoid rocks, walls and your own body.

CLASSIC
Collect red apples for 10 points each. Win by filling the 24 x 20 board.
In Walls mode, hitting an edge ends your run. Wrap joins opposite edges.

TRAIL
Five courses have goals of 5, 8, 10, 12 and 15 apples. Finish each
course to unlock the next one at the same speed. All courses have walls.
Choose Next after a win, inspect the new course, then press Play.
Use the small arrows beside the course name to revisit unlocked stages.

RUSH
Start with 60 seconds. Every fourth apple is gold and gives you 30
points and 3 extra seconds. A crash ends the run immediately.

ABOUT AND LICENSES
Click About or press F2 to visit the download page or check a license.
https://pulseware.online/snake-grove
Verify sends your email and key to Pulseware over HTTPS for product 8.
The check requires internet access. Neither field is saved.

KEYBOARD
Arrow keys or WASD    Steer, start or resume
Space or Enter        Play, pause, resume, retry or advance
R                     Reset the current run and return to setup
Q and E               Previous and next mode
1, 2 and 3            Easy, Normal and Hard
T                     Switch between Walls and Wrap in Classic or Rush
Minus and plus        Select an unlocked Trail stage
B                     Show high scores
H or F1               Show how to play
M                     Toggle sound
F11                   Toggle full screen
Esc                   Close a panel or pause and resume
Alt + F4              Quit

Change settings before starting a run or after it ends. Press R to
abandon a run and change settings. The game pauses if you switch to
another app, open a panel or drag the window. Resume when ready.

SAVING AND IMPORT
Click the trophy to see 27 separate personal bests. The game saves
new records, unlocked courses, selected settings and sound preference.
It does not save a run in progress. To open the save folder, press
Windows + R, paste the line below and press Enter.

%LOCALAPPDATA%\SnakeGrove

The main file is highscores.json. A backup named highscores.json.bak
is used if the main file is damaged. A warning at the bottom of the
game means the current changes could not be saved.

If you have a highscores.json from the original Python game, put a
copy beside the EXE before the first launch. Its six Classic records
are imported automatically when no existing local profile is available.
The uploaded game contained no saved records.

SOURCE CODE
The Source folder includes all C files, the Windows build script,
an icon, tests and build instructions in BUILD.md.

WINDOWS INSTALLERS AND UPDATES
https://github.com/lakshitha1992/SnakeGrove/releases/latest

SnakeGrove-Offline-Setup.exe includes the game and works without internet.
SnakeGrove-Online-Setup.exe downloads the latest stable game from GitHub
and checks its SHA-256 checksum before installation. Both installers use
the same per-user location. Close the game before running either installer.
Starting with 1.0.1, Snake Grove checks for updates on launch. You can
also choose About (F2) > Check for updates. Accept the prompt to download,
verify and restart the same game. Scores and settings are preserved.
Updates need write access to the game folder. Offline play still works.
Version 1.0.0 needs a one-time install of 1.0.1 or newer.
Uninstall from Windows Settings. Your scores stay in your profile.
