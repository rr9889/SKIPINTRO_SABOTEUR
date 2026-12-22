# SKIPINTRO_SABOTEUR

Fast startup for **The Saboteur** (PC). GOG: version **1.1.0**. Steam: version **1.2.2**.

Retail reaches the main menu in about 23.6 s on the test machine; with this mod it takes about **6.1–6.3 s**,
with an animated Saboteur logo on black until the original living 3D main menu is ready.

## What it does
- Skips the intro movie, legal-screen timer, startup fades and loading-screen minimum timers.
- Draws the Saboteur logo animation over the screen until the 3D main menu is natively ready, then reveals it.
- Keeps the original 3D menu backdrop with traffic and pedestrians.
- Mutes menu UI sound events while the logo is shown.
- Fast exit: closing never hangs (the window disappears ~0.2 s after closing; the engine's slow teardown is skipped).
- Uses the desktop refresh rate in fullscreen when resolutions match (no display-mode switch).
- Steam: fixes the stock Steam game's start-up crash on CPUs with many threads (`HighCoreFix=1`, in memory).
- All patches are applied in memory; `Saboteur.exe` on disk is not modified.

## Download and install
Pick the zip for your copy of the game:
- **GOG:** `SKIPINTRO_SABOTEUR-1.1.0.zip` from the [v1.1.0 release](../../releases/tag/v1.1.0). Requires an ASI loader (`dinput8.dll`).
- **Steam:** `SKIPINTRO_SABOTEUR-1.2.2-Steam.zip` from the [v1.2.2 release](../../releases/tag/v1.2.2). It includes an ASI loader
  (`dinput8.dll`, Ultimate ASI Loader 9.7.4, MIT); skip it if you already have one.
1. Close the game. Back up `Bink\saboteur.bik` if you want the original intro back later.
2. Copy `dinput8.dll` and the `scripts` and `Bink` folders from the zip into the game folder (next to `Saboteur.exe`).
   Steam: Library > right-click The Saboteur > Manage > Browse local files.
3. Start the game. `scripts\SaboteurSkipIntro.log` shows what was applied.

**Uninstall:** delete `scripts\SaboteurSkipIntro.*` (asi, ini, the two `.raw` files, log) and restore your original `Bink\saboteur.bik`.

## Compatibility
- `Saboteur.exe` SHA-256 `7c722494cbae056c4b3cf39d3b71deeaaaf3c91cafcc92c80582347c2ffa7e50` (GOG),
  `c0af25eadc46afa209d2c0cbc2bd6bdfcaf0a9d1c760d56fa0b65928aa563900` (Steam) or
  `96fc1f38ceda7ef527ebb2c8215b4bd580d52b860c8956baada30eb8d1ec1405` (Steam, CPU byte patched). On any other exe the mod refuses and does nothing.
- Steam 1.2.2 was tested in game on one machine (boots, logo, menu reveal, fast exit); the timings below are from GOG.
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
