KNOWN LIMITATIONS - 1.0.0 (all disclosed; none of these are fixed in this release)

Performance
- Startup is about 6.1-6.3 s on the test machine (warm cache), NOT under 5 s. Retail reached the
  menu in about 23.6 s on the same machine.
- Cold-cache startup (first launch after reboot) was not measured.

Animation
- The logo animation can hitch briefly (up to ~70 ms, roughly 18 times per startup) while the engine
  loads synchronously inside a frame; Direct3D does not allow presenting at those moments.
- Before the Direct3D device exists (about the first 1-1.5 s) the game window can briefly appear blank/white
  with the desktop visible. The logo cannot be drawn before the device is created (engine behaviour).
- The menu's own control bar intro animation still plays after the reveal.

Audio (UNVERIFIED - no audio capture was available during testing)
- Menu UI sound events are suppressed while the logo is shown (code path verified, not listened to).
- The game's native loading screen still runs underneath the logo (it is required for the menu's traffic
  and pedestrians). Its scene and text are covered by the logo, but its background sounds (rain, gunfire,
  rooftop ambience) and menu-world ambience may still be audible during the logo.

Stability
- The game sometimes takes more than 10 s to close (2 of 5 release benchmark runs; the main thread waits in the
  sound system's shutdown). The same slow exit was also seen with earlier builds of this mod; retail was not
  tested for it.

Not tested in this release
- Options menu, Load Game from the menu (the Load Game screen was seen opening correctly, no save loaded through it),
  story cinematics beyond the opening scene, windowed mode, other resolutions, NVIDIA/Intel GPUs.
