# Mod menu

A small start screen for the Switch: turn mods on and off, then start the game. It is in Portuguese when the console is set to Portuguese, and in English otherwise.

- Copy `stardew-mods.nro` to `/switch/` and start it from the Homebrew Menu (hold R while opening a game, so there is enough memory).
- A mod is turned off by putting a dot in front of its folder name. SMAPI ignores those folders. Nothing is deleted.
- Mods that need each other are switched together.
- There is one set of farms, whatever is turned on.
- Mods are compiled into `smapi_nx.nro`, so new mods still need a new build.
- Without SpaceCore, the menu turns off the background compile (`no-jitwarm`): loading a farm hung on the console with both.

Build: `native/mod-menu/build.sh`. Test: `native/mod-menu/test.sh`.
