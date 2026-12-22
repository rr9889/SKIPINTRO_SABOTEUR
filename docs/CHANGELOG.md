CHANGELOG

1.2.2 (2026-12-22)
- Fix: the stock Steam exe hash was mistyped in 1.2.0/1.2.1 (4 hex digits), so the stock Steam exe was
  refused and only HighCoreFix ran. All accepted hashes are now checked against the real files by script.
- The exe is opened with full read/write/delete sharing (harmless; was suspected first).
- Each failure step of the exe check is logged (open/read/hash error code, or the unknown size and SHA-256).

1.2.0 (2026-12-22)
- Steam support: the Steam Saboteur.exe (stock, or with the CPU-count byte patched) is accepted.
  All 29 instruction gates and the patched operand sites were byte-compared against the GOG exe.
- HighCoreFix (default on): skips the CPU-count loop in memory, before the game's system init.
  Fixes the start-up crash on CPUs with many threads (the GOG exe already ships this change).
- Package includes Ultimate ASI Loader 9.7.4 (dinput8.dll, MIT License).

1.1.0 (2026-12-01)
- FastExit: quitting skips the engine subsystem teardown (sound-system shutdown could hang 10+ s);
  the window is destroyed and accessibility keys restored natively, then the process exits.

1.0.0 (2026-12-01) - first release
- Intro movie trimmed (Bink\saboteur.bik), legal screen 4.5 s timer and startup fades removed.
- Startup profile/save scan 2 s minimum, loading-screen 3 s tip minimum, 1 s splash fade, 10 s menu music-cue
  wait and first-menu 0.5 s input lockout removed (startup only; later menus unchanged).
- Fullscreen uses the desktop refresh rate when resolutions match (no display-mode switch).
- Frame limiter and per-frame luminance readback suspended during startup only; restored at the menu.
- Loading-screen splash scene (sniper/watchtower rooftop) is not requested; menu UI resources requested earlier.
- Animated Saboteur logo drawn over the screen until native menu readiness, with an independent presenter
  for engine stalls; storage "Loading content" notice suppressed; menu UI sounds muted during the logo.
- Living 3D menu backdrop preserved (the game's loading screen runs underneath the logo).
