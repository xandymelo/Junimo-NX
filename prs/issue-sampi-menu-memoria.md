Title: Opening the game menu recreates the screen textures and native memory grows each time, until it crashes (docked)

Playing docked with SAMPI-NX v1.0, the game closed right after I opened the menu. Single player, about 7 minutes in.

Crash report: data abort at address 0xe, in st_update_renderbuffer_surface, called from st_render_texture and _mesa_FramebufferTexture2D. The registers hold 1920 and 1080, so it looks like the storage for a new 1920x1080 render target was missing.

What triggers it is in the base game:

- opening GameMenu builds OptionsPage
- a dropdown there creates a StartupPreferences, which creates an Options object
- Options.setToDefaults calls GameRunner.OnWindowSizeChange
- on the next draw, Game1.SetWindowSize recreates screen and uiScreen at the same size

I reproduced this on a computer without any mods: 5 menu openings, 5 recreations. On the console, native memory went up with each one and didn't come back. From the boot log, compared with the Window_ClientSizeChanged lines in the SMAPI log:

    period             recreations   native memory
    00:44:38-00:46:08  0             1556 -> 1567 MB
    00:46:08-00:46:38  1             1567 -> 1599 MB
    00:46:38-00:47:38  0             1599 -> 1591 MB
    00:47:38-00:48:08  3             1591 -> 1689 MB (of 1925)

That is about 32 MB each at 1080p. The next recreation was at 00:48:12, where the log ends. I don't know why the memory isn't returned, or why the allocation failed with some heap still free. This was my own build with the native heap share raised from 60 to 68 percent, and with mods installed.

Workaround: a Harmony prefix on Game1.SetWindowSize that skips the call while playing if nothing changed since the last one (size, zoom, UI scale, lighting quality, vsync, number of game instances). On a computer the menu no longer recreates the textures, and changing the zoom still does. I haven't confirmed it on the console yet.
