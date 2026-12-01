BENCHMARKS - 1.1.0 (1.0.0 configuration + FastExit) (frozen release configuration, measured 2026-12-01)
Machine: Windows 11, AMD Radeon RX 6850M XT, 2560x1600 @ 165 Hz, game on SSD, warm file cache.
Metric: process creation -> 3D main menu visibly rendered AND a menu input confirmed (arrow key moves
the selection), then the game is closed immediately. Automated, no manual timing.

Release runs (same installed files as this package):
  run 1: excluded - harness flagged a pre-device blank white window frame at 1.14 s (see KNOWN_LIMITATIONS)
  run 2: 6.12 s
  run 3: 6.26 s   (slow exit afterwards, 11.5 s)
  run 4: 6.28 s
  run 5: 6.15 s   (slow exit afterwards, 11.4 s)
  Earlier checks of the same build: 6.28, 6.53, 6.78 s.

Reference on the same machine:
  Retail (mod removed, trimmed intro movie kept): menu ready at 23.6 s.

Functional checks on this build:
  Menu backdrop populated (cars, pedestrians) over 20 s of idle menu: PASS (photos).
  Continue Game -> gameplay HUD: PASS. SaveAndLoadNative placement matched the saved position in
  4 earlier runs; in the final run the player was ~4 m from the saved spot (possible user input during the test).
  New Game -> difficulty -> opening cinematic: PASS.
  Save files unchanged after all tests (46/46 SHA-256 match).
  SaboteurPerformance 120 FPS cap restored at the menu: PASS (limiter flag read back).

1.1.0 exit timing (close request -> window gone / process gone), 2026-12-01:
  FastExit, 10 runs: window gone 0.200-0.224 s, process gone 0.851-0.939 s, 0 hangs, all clean (SABSE clean flag set).
  FastExit, live install check: window gone 0.187 s, process gone 0.788 s, startup 7.61 s.
  1.0.0 (no FastExit), 6 runs: window gone 0.164-0.256 s, process gone 0.738-1.04 s, 1 hang (window 4.0+ s, process 15.6 s).
  Windows StickyKeys/ToggleKeys/FilterKeys settings identical before and after the FastExit runs.
  Startup with 1.1.0: 6.27-6.91 s across 15 runs (unchanged from 1.0.0 within run-to-run variation).
