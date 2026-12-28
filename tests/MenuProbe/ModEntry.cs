using HarmonyLib; using Microsoft.Xna.Framework; using StardewModdingAPI; using StardewValley; using StardewValley.Menus;
// Test only: opening the menu must not recreate the screen textures; a real size change must.
public class ModEntry : Mod {
  static readonly HashSet<string> who = new(); static IMonitor M = null!; static bool watch;
  public static void Asked() { if (watch && who.Count < 4) { var s = string.Join(" < ", new System.Diagnostics.StackTrace().GetFrames().Select(f => f.GetMethod()).Where(m => m != null).Select(m => m!.DeclaringType?.Name + "." + m.Name).Skip(1).Take(9)); if (who.Add(s)) M.Log("PROBE asked by: " + s, LogLevel.Info); } }
  public static bool Yes(ref bool __result) { __result = true; return false; }
  int t, opened, made; bool asked; object? screen; float zoom;
  void Say(bool ok, string s) => Monitor.Log($"PROBE {(ok ? "PASS" : "FAIL")} {s}", LogLevel.Info);
  public override void Entry(IModHelper h) { M = Monitor; var har = new Harmony("menuprobe");
    har.Patch(AccessTools.Method(typeof(GameRunner), "OnWindowSizeChange"), new HarmonyMethod(typeof(ModEntry), nameof(Asked)));
    har.Patch(AccessTools.PropertySetter(typeof(Game1), "screen"), new HarmonyMethod(typeof(ModEntry), nameof(Asked))); foreach (var n in new[]{"setCheckBoxToProperValue","changeCheckBoxOption","changeDropDownOption","setToDefaults"}) if (AccessTools.Method(typeof(Options), n) is { } m) har.Patch(m, new HarmonyMethod(typeof(ModEntry), nameof(Asked)));
    har.Patch(AccessTools.PropertyGetter(typeof(Game), "IsActive"), new HarmonyMethod(typeof(ModEntry), nameof(Yes)));
    h.Events.GameLoop.UpdateTicked += (_, _) => { if (t < 0) return; t++; Game1.options.pauseWhenOutOfFocus = false;
      if (!asked) { if (t > 90 && Game1.gameMode == 0) { asked = true; Game1.activeClickableMenu?.exitThisMenu(false); SaveGame.Load("lamoshi_396603038"); t = 0; } return; }
      if (!Context.IsWorldReady || t < 240) return;
      if (t == 240) { Game1.activeClickableMenu = null; screen = Game1.game1.screen; watch = true; }
      if (!ReferenceEquals(screen, Game1.game1.screen)) { screen = Game1.game1.screen; made++; }
      if (t < 540) { if (t % 60 == 0) { Game1.activeClickableMenu = new GameMenu(); opened++; } if (t % 60 == 30) Game1.activeClickableMenu = null; return; }
      if (t == 560) { Say(made == 0, $"given a loaded farm, when the menu opens {opened} times, then the screen is not recreated (recreated {made})"); made = 0; watch = false; zoom = Game1.options.desiredBaseZoomLevel; Game1.options.desiredBaseZoomLevel = zoom + .25f; }
      if (t == 600) { Say(made >= 1 && Game1.game1.screen.Width == (int)Math.Ceiling(Game1.game1.localMultiplayerWindow.Width / Game1.options.zoomLevel), $"given a loaded farm, when the zoom changes, then the screen gets the new size (recreated {made})"); var map = "x,a:b0,b:b1,x:b2,y:b3,back:b11"; var swapped = AccessTools.TypeByName("PelipperSwitchCompat.ModEntry")?.GetMethod("SwapXY")?.Invoke(null, new object[] { map }) as string; Say(swapped == "x,a:b0,b:b1,x:b3,y:b2,back:b11", "given the label layout, when made like retail, then only X and Y change place"); bool pk = Environment.GetEnvironmentVariable("PROBE_PROFILE") == "pokemon"; Say(Helper.ModRegistry.IsLoaded("Griff.PelipperTown") == pk && Helper.ModRegistry.IsLoaded("PeacefulEnd.DynamicReflections") == !pk, $"given the {(pk ? "Pokemon" : "other")} profile, when the game starts, then only its mods are loaded ({Helper.ModRegistry.GetAll().Count()})"); Say(Constants.SavesPath.Contains(pk ? "/base/home/" : "/profiles/outros/home/"), "given a profile, when the game starts, then it uses its own farms"); Monitor.Log("PROBE done", LogLevel.Info); t = int.MinValue; } }; } }
