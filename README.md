# SKIPINTRO_SABOTEUR

Fast startup for **The Saboteur** (PC, GOG build). Version **1.1.0**.

Retail reaches the main menu in about 23.6 s on the test machine; with this mod it takes about **6.1–6.3 s**,
with an animated Saboteur logo on black until the original living 3D main menu is ready.

## What it does
- Skips the intro movie, legal-screen timer, startup fades and loading-screen minimum timers.
- Draws the Saboteur logo animation over the screen until the 3D main menu is natively ready, then reveals it.
- Keeps the original 3D menu backdrop with traffic and pedestrians.
- Mutes menu UI sound events while the logo is shown.
- Fast exit: closing never hangs (the window disappears ~0.2 s after closing; the engine's slow teardown is skipped).
- Uses the desktop refresh rate in fullscreen when resolutions match (no display-mode switch).
- All patches are applied in memory; `Saboteur.exe` on disk is not modified.

## Download and install
Get `SKIPINTRO_SABOTEUR-1.1.0.zip` from [Releases](../../releases). Requires an ASI loader (`dinput8.dll`).
1. Close the game. Back up `Bink\saboteur.bik` if you want the original intro back later.
2. Copy the `scripts` and `Bink` folders from the zip into the game folder (next to `Saboteur.exe`).
3. Start the game. `scripts\SaboteurSkipIntro.log` shows what was applied.

**Uninstall:** delete `scripts\SaboteurSkipIntro.*` (asi, ini, the two `.raw` files, log) and restore your original `Bink\saboteur.bik`.

## Compatibility
- `Saboteur.exe` SHA-256 `7c722494cbae056c4b3cf39d3b71deeaaaf3c91cafcc92c80582347c2ffa7e50` (GOG). On any other exe the mod refuses and does nothing.
- Tested with SABSE, SaveAndLoadNative, SaboteurPerformance, SaboteurMapKey, sab_asi and sab_delisle_shopfix on Windows 11, AMD Radeon, 2560x1600 @ 165 Hz exclusive fullscreen.

## Known limitations
- Startup is about 6.2 s, not under 5 s.
- The logo animation can hitch briefly during heavy loading.
- Audio silence during the logo is **unverified**. The game's own loading screen still runs underneath the logo (it is needed for the menu's traffic and pedestrians), so its background sounds may be audible.
- Fast exit was tested by closing the window at the main menu; quitting from in-game menus is unverified.

Full list: [docs/KNOWN_LIMITATIONS.md](docs/KNOWN_LIMITATIONS.md) · Measurements: [docs/BENCHMARKS.md](docs/BENCHMARKS.md) · Changes: [docs/CHANGELOG.md](docs/CHANGELOG.md)

## Building
`src/build.cmd` (Visual Studio 2022, x86, no CRT) builds `SaboteurSkipIntro.asi` from `src/skipintro.cpp`.

## Contents
- `package/` — the exact files shipped in the release zip, with `SHA256SUMS.txt`.
- `src/` — mod source and build script.

The trimmed intro movie and the logo frames are derived from The Saboteur (© 2009 Electronic Arts Inc.).
