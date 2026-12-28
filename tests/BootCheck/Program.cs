// usage: BootCheck <folder with SmapiNx.Boot.dll> <game DLL folder> pads|server|xy    Checks SAMPI-NX start-up fixes on a computer.
using System.Reflection; using System.Runtime.InteropServices; using System.Runtime.CompilerServices; using HarmonyLib;
static class P {
  const BindingFlags Any = (BindingFlags)60; static int bad; static string game;
  static void Check(bool ok, string s) { Console.WriteLine((ok ? "PASS " : "FAIL ") + s); if (!ok) bad++; }
  [DllImport("SDL2")] static extern int SDL_Init(uint f); [DllImport("SDL2")] static extern int SDL_JoystickAttachVirtual(int type, int axes, int buttons, int hats); [DllImport("SDL2")] static extern int SDL_NumJoysticks();
  public static bool NoNetworkInfo() => throw new PlatformNotSupportedException("System.Net.NetworkInformation is not supported on this platform.");
  public static bool NoNames() => throw new System.Net.Sockets.SocketException(11001);
  static int Main(string[] a) {
    game = a[1]; AppDomain.CurrentDomain.AssemblyResolve += (_, e) => { foreach (var d in new[] { a[0], game }) { var p = Path.Combine(d, new AssemblyName(e.Name).Name + ".dll"); if (File.Exists(p)) return Assembly.LoadFrom(p); } return null; };
    var bootDll = Assembly.LoadFrom(Path.Combine(Path.GetFullPath(a[0]), "SmapiNx.Boot.dll")); var boot = bootDll.GetType("Boot", true);
    DllImportResolver sdl = (n, _, _) => n == "SDL2" ? NativeLibrary.Load(Path.Combine(game, "libSDL2-2.0.0.dylib")) : IntPtr.Zero; NativeLibrary.SetDllImportResolver(bootDll, sdl); NativeLibrary.SetDllImportResolver(typeof(P).Assembly, sdl);
    if (a[2] == "xy") { var m = "," + (string)boot.GetField("SwitchPadMapping", Any).GetRawConstantValue();
      Check(m.Contains(",x:b3,") && m.Contains(",y:b2,"), "given the retail game, when mapping X and Y, then the left button is the tool and the top one the menu");
      Check(m.Contains(",a:b0,") && m.Contains(",b:b1,"), "given the retail game, when mapping A and B, then they stay by label"); }
    if (a[2] == "pads") { Environment.SetEnvironmentVariable("SDL_VIDEODRIVER", "dummy"); int r = SDL_Init(0x2200); int before = SDL_NumJoysticks(); for (int i = 0; i < 6; i++) SDL_JoystickAttachVirtual(1, 6, 15, 0);
      var mg = Assembly.LoadFrom(Path.Combine(game, "MonoGame.Framework.dll")); boot.GetField("monoGame", Any).SetValue(null, mg); boot.GetMethod("AfterGameInitialize", Any).Invoke(null, new object[] { null });
      var pads = (System.Collections.IDictionary)mg.GetType("Microsoft.Xna.Framework.Input.GamePad").GetField("Gamepads", Any).GetValue(null);
      Check(SDL_NumJoysticks() == before + 6 && pads.Count == 4, $"given six controllers at start-up, when the game starts, then the first four are registered (seen {SDL_NumJoysticks()}, registered {pads.Count})"); }
    if (a[2] == "server") { var sdv = Assembly.LoadFrom(Path.Combine(game, "Stardew Valley.dll"));
      new Harmony("console").Patch(typeof(System.Net.NetworkInformation.IPGlobalProperties).GetMethod("GetIPGlobalProperties"), new HarmonyMethod(typeof(P), nameof(NoNetworkInfo)));
      new Harmony("console").Patch(typeof(System.Net.Dns).GetMethod("GetHostAddresses", new[] { typeof(string) }), new HarmonyMethod(typeof(P), nameof(NoNames)));
      var fix = bootDll.GetType("LocalCoop"); if (fix == null) Console.WriteLine("(no LocalCoop in this build)"); else fix.GetMethod("Install", Any).Invoke(null, new object[] { game, sdv });
      var net = Assembly.LoadFrom(Path.Combine(game, "Lidgren.Network.dll")); Type T(string n) => net.GetType("Lidgren.Network." + n, true); string err = null; bool connected = false;
      try { object Conf(int port) { var c = Activator.CreateInstance(T("NetPeerConfiguration"), "t"); T("NetPeerConfiguration").GetProperty("Port").SetValue(c, port); return c; }
        var sc = Conf(24742); T("NetPeerConfiguration").GetProperty("MaximumConnections").SetValue(sc, 4); var s = Activator.CreateInstance(T("NetServer"), sc); var c = Activator.CreateInstance(T("NetClient"), Conf(0));
        T("NetPeer").GetMethod("Start").Invoke(s, null); T("NetPeer").GetMethod("Start").Invoke(c, null); T("NetPeer").GetMethod("Connect", new[] { typeof(string), typeof(int) }).Invoke(c, new object[] { "localhost", 24742 });
        for (int i = 0; i < 50 && !connected; i++) { Thread.Sleep(100); connected = (int)T("NetPeer").GetProperty("ConnectionsCount").GetValue(s) == 1; } } catch (Exception e) { err = e.GetBaseException().Message; }
      Check(connected, $"given no network information and no name lookup, when a player joins on localhost, then the local server accepts them ({err ?? "no error"})");
      var ls = sdv.GetType("StardewValley.Network.LidgrenServer", true); var o = RuntimeHelpers.GetUninitializedObject(ls); bool? Local(string ip) { try { return (bool)ls.GetMethod("IsLocal", Any).Invoke(o, new object[] { ip }); } catch (Exception e) { Console.WriteLine("  " + ip + ": " + e.GetBaseException().GetType().Name); return null; } }
      Check(Local("127.0.0.1") == true, "given no name lookup, when asking about the loopback address, then it is local"); Check(Local("10.0.0.9") == false, "given another address, when asked, then it is not local"); }
    return bad; } }
