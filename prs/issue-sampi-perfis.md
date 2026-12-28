Title: Feature idea: choose between several setups (with or without mods) at start-up. Would you accept a PR?

I'd like to keep more than one setup on the same Switch, for example the game without mods, one with visual mods and one with a big content mod, and pick one from a simple screen when the game starts. Right now I have to rename mod folders on the SD card to switch.

Before I start, I'd like to know if you want this in SAMPI-NX and if the approach fits.

What I have in mind:

- Each profile is a folder with its own Mods and its own home (saves, config, logs), so a modded save can't be opened by accident without its mods.
- The game files, the runtime and the launcher are shared, so a profile only costs the size of its mods and saves.
- The launcher shows a list before the runtime starts, only when there is more than one profile. With none, everything works as it does today, and the current folders are the default profile.

From reading the code, main.c already sets HOME and the XDG folders in one place, and SMAPI can take another mods folder from SMAPI_MODS_PATH, so that part looks small. These are the parts I'm not sure about:

- The builder compiles the mods into smapi_nx.nro. Should it compile the mods of all profiles into one launcher, or make one launcher per profile?
- Some paths are fixed to /switch/smapi-nx/home, like the saves folder and the warm-up lists in SmapiNx.Boot. They would have to follow the profile.

Different game versions side by side would need a full copy of the game and its own build, so I'd leave that out at first.

I haven't written any code for this yet. If you'd rather keep it out of the project, that's fine too, I can do it in a fork.
