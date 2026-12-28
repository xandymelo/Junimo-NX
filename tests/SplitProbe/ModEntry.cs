using System.Net; using System.Net.NetworkInformation; using HarmonyLib; using Microsoft.Xna.Framework; using StardewModdingAPI; using StardewValley; using StardewValley.Menus;
// Test only: local split screen on a platform without network information and name lookup (like the Switch).
public class ModEntry : Mod {
  static bool No() => throw new PlatformNotSupportedException("simulated Switch");
  int t, joined = -1, slots; bool asked, picked; string last = "";
  void Say(bool ok, string s) => Monitor.Log($"PROBE {(ok ? "PASS" : "FAIL")} {s}", LogLevel.Info);
  void End() { Monitor.Log("PROBE done", LogLevel.Info); t = int.MinValue; }
  public override void Entry(IModHelper h) {
    var raw = new Harmony("splitprobe"); var har = new Safe(raw, Monitor); var no = new HarmonyMethod(typeof(ModEntry), nameof(No));
    var dns = typeof(Dns).Assembly; const System.Reflection.BindingFlags any = (System.Reflection.BindingFlags)60;
    har.Patch(AccessTools.Method(AccessTools.TypeByName("Lidgren.Network.NetUtility"), "GetNetworkInterface"), new HarmonyMethod(typeof(ModEntry), nameof(No)) { priority = Priority.Last });
    har.Patch(dns.GetType("System.Net.NameResolutionPal")!.GetMethod("GetHostName", any)!, no); har.Patch(dns.GetType("System.Net.NameResolutionPal")!.GetMethod("TryGetAddrInfo", any)!, no);
    har.Patch(AccessTools.PropertyGetter(typeof(Game), "IsActive"), new HarmonyMethod(typeof(ModEntry), nameof(Yes)));
    h.Events.GameLoop.UpdateTicked += (_, _) => { if (t < 0) return;
      if (Context.ScreenId == 0) { t++; Game1.options.pauseWhenOutOfFocus = false;
        if (!asked && t > 90 && Game1.gameMode == 0) { asked = true; Game1.activeClickableMenu?.exitThisMenu(false); SaveGame.Load("lamoshi_396603038"); t = 0; }
        if (asked && Context.IsWorldReady && joined < 0 && t > 120) { joined = t; try { GameRunner.instance.AddGameInstance(PlayerIndex.Two); } catch (Exception e) { Say(false, "given no network information, when a second player joins, then the local server starts: " + e.GetBaseException().Message); End(); return; } Say(true, "given no network information, when a second player joins, then the local server starts"); }
        if (joined >= 0 && t > joined + 1500) { Say(false, $"given split screen, when waiting 25 s, then player 2 is in the farm (slots={slots}, picked={picked}, menu={last})"); End(); }
        return; }
      last = Game1.activeClickableMenu?.GetType().Name + "/" + (TitleMenu.subMenu?.GetType().Name ?? "-") + "/mode" + Game1.gameMode;
      if ((Game1.activeClickableMenu as FarmhandMenu ?? TitleMenu.subMenu as FarmhandMenu) is { } menu && !picked) { var list = (System.Collections.IList)AccessTools.Field(typeof(LoadGameMenu), "menuSlots").GetValue(menu); slots = list.Count; if (slots > 0 && ++wait > 60) { picked = true; Say(true, $"given split screen, when player 2 connects, then the farm offers a place ({slots})"); AccessTools.Method(list[0]!.GetType(), "Activate").Invoke(list[0], null); } }
      if (picked && Context.IsWorldReady && Game1.player != null && ++ready > 120) { Say(true, $"given split screen, when player 2 picks a character, then both play: {Game1.player.Name} in {Game1.currentLocation?.Name}, players={Game1.getOnlineFarmers().Count}, screens={GameRunner.instance.gameInstances.Count}"); End(); } }; }
  record Safe(Harmony H, IMonitor M) { public void Patch(System.Reflection.MethodBase m, HarmonyMethod p) { try { H.Patch(m, p); } catch (Exception e) { M.Log($"PROBE could not simulate {m?.DeclaringType?.Name}.{m?.Name}: {e.GetBaseException().Message}", LogLevel.Info); } } }
  int wait, ready; public static bool Yes(ref bool __result) { __result = true; return false; } }
