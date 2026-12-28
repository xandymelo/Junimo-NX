Title: Local split screen doesn't work: only one controller is registered and the local server can't start

The PC version of the game has local split screen (in a loaded farm with a free cabin: menu > options > multiplayer section). With SAMPI-NX v1.0 it can't be used, for two separate reasons. I worked around both from a small SMAPI mod, and now two players can play in split screen on my Switch.

1. Only the first controller is registered

AfterGameInitialize in runtime/SmapiNx.Boot/Program.cs calls GamePad.AddDevice(0), because SDL doesn't send CONTROLLERDEVICEADDED for pads present at start-up. The other pads are never added. My boot log showed "sdl joysticks 8" and "gamepads registered: 1".

Workaround: also call AddDevice for pads 1 to 3 when IsGameController says yes.

2. The local server doesn't start

Split screen players connect to the host through Lidgren on localhost. When the second player presses +, this happens:

    PlatformNotSupportedException: System.Net.NetworkInformation is not supported on this platform.
       at System.Net.NetworkInformation.IPGlobalProperties.GetIPGlobalProperties()
       at Lidgren.Network.NetUtility.GetNetworkInterface()
       at Lidgren.Network.NetUtility.GetBroadcastAddress()
       at Lidgren.Network.NetPeerConfiguration..ctor(String appIdentifier)
       at StardewValley.Network.LidgrenServer.initialize()

After that LidgrenServer.receiveMessages throws a NullReferenceException on every update, and the game stays on the "press start to join" screen.

Workaround: a Harmony prefix that makes NetUtility.GetNetworkInterface return null. Lidgren already handles null there. I also made NetUtility.Resolve("localhost") return 127.0.0.1 and LidgrenServer.IsLocal return true for loopback addresses, so no name lookup is needed. I added those two as a precaution and haven't checked whether they are required on the console.

Both could go into SmapiNx.Boot. I can open a PR if you'd like.
