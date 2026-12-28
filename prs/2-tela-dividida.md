Fixes #3

Two changes in SmapiNx.Boot so local split screen works:

- Controllers 1 to 4 are registered at start-up, not only the first one.
- The local server no longer needs System.Net.NetworkInformation, which isn't available on the console. "localhost" and loopback addresses are also handled without a name lookup, because LidgrenServer.IsLocal returns false when the lookup fails, and the game then ignores the player who is joining.

Testing: the same fixes have been running on my Switch from a small SMAPI mod, and two players can play in split screen in handheld mode. This version, inside Boot, has only been tested on a computer so far: with six virtual controllers the first four are registered, and with network information and name lookups made to fail, a client can still join the local server. That's why this is a draft. I'll update it after running it on the console.

I haven't tested split screen docked. Before these fixes the game crashed there once, which may be the memory problem in #4.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
