<p align="center">
  <img src="docs/images/junimo.png" width="180" alt="A green Junimo">
</p>

<h1 align="center">Junimo-NX</h1>

<p align="center">Choose your Stardew Valley mods on the Switch, then play.</p>

Junimo-NX is a fork of [SMAPI-NX](https://github.com/BlackDes1/SAMPI-NX) by BlackDes1, the project that runs the PC version of Stardew Valley with SMAPI mods on a Switch with custom firmware. This fork adds a screen where you turn mods on and off before the game starts.

![The mod menu, with a list of mods and a switch next to each one](docs/images/mod-menu.png)

The picture was drawn on a computer with the same code. The menu is in Portuguese when the console is, and in English otherwise.

## What is different from SMAPI-NX

It is SMAPI-NX v1.1 plus two changes:

- **The mod menu.** Mods that depend on each other are switched together, nothing is deleted, and your farms stay the same whatever you turn off. [More about it](native/mod-menu/README.md).
- **A fix for saving the day.** With SpaceCore installed, the game could get stuck when you went to sleep if the daily quest asked for an item. The fix works in tests on a computer. It is not confirmed on the console yet.

## How to use it

There is no download yet, so you build it yourself. You need your own PC copy of Stardew Valley 1.6.15.

1. Build and install the game with your mods, following the [SMAPI-NX guide](docs/SMAPI-NX.md).
2. Build the menu with `native/mod-menu/build.sh` and copy `stardew-mods.nro` to `/switch/` on the SD card.
3. On the Switch, hold R while opening any game to enter the Homebrew Menu, then open **Junimo-NX**.

Mods are compiled together with the game. The menu can turn off what you built, but a new mod needs a new build. Back up your saves first.

Never share `smapi_nx.nro` or the `game` folder. They contain the game.

## Thanks

To BlackDes1 for SMAPI-NX, and to the projects it is built on: SMAPI, mono-nx, Harmony and the others in the [original credits](docs/SMAPI-NX.md#credits).

## Notice

Unofficial fan project, not affiliated with or endorsed by ConcernedApe, Nintendo or the SMAPI team. Stardew Valley and the Junimo character belong to ConcernedApe, and the Junimo picture is not covered by this repository's license. No game files are included.

The code is under the [MIT license](LICENSE), except the SMAPI fork in `smapi/`, which is under the [LGPL-3.0](smapi/LICENSE.txt). Other components are listed in [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).
