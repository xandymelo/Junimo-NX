using System.Diagnostics; using System.Reflection; using HarmonyLib; using Microsoft.Xna.Framework; using StardewModdingAPI; using StardewModdingAPI.Events; using StardewValley;
// Test only, for an isolated copy of the game: compares sprite decoders, then loads PROBE_SAVE, walks maps, sleeps and saves.
public class ModEntry : Mod {
  const BindingFlags Any = (BindingFlags)60; long u0, d0; double u, d; int un, dn;
  void Test(string name, bool ok, string more = "") => Monitor.Log($"PROBE {(ok ? "PASS" : "FAIL")} {name} {more}", ok ? LogLevel.Info : LogLevel.Error);
  void Decoders() {
    const string name = "given wild sprites, when decoded without SkiaSharp, then the pixels equal the original decoder's";
    var mine = AccessTools.TypeByName("PelipperSwitchCompat.ModEntry")?.GetMethod("Decode"); if (mine == null) { Test(name, false, "compat mod not loaded"); return; }
    var pt = AccessTools.TypeByName("PelipperTown.WildSpritePreloader"); var orig = pt.GetMethod("Decode", Any);
    bool patched = Harmony.GetPatchInfo(orig)?.Prefixes.Any(p => p.owner == "stardewnx.PelipperSwitchCompat") == true;
    new Harmony("probe").Unpatch(orig, HarmonyPatchType.Prefix, "stardewnx.PelipperSwitchCompat");
    string root = Path.Combine(Path.GetDirectoryName(pt.Assembly.Location)!, "assets", "pokemon"); var files = Directory.GetFiles(root, "*overworld*.png", SearchOption.AllDirectories); Array.Sort(files);
    int n = 0, bad = 0, wide = 0; string ex = ""; double tm = 0, to = 0;
    foreach (var f in files.Where((_, i) => i % 40 == 0).Concat(files.Where(f => new FileInfo(f).Length > 900000).Take(4))) { bool outline = n++ % 2 == 0; long t0 = Stopwatch.GetTimestamp(); object a = orig.Invoke(null, new object[] { f, 32, 32, outline })!; long t1 = Stopwatch.GetTimestamp();
      object[] args = { f, 32, 32, outline, null! }; mine.Invoke(null, args); object b = args[4]; to += t1 - t0; tm += Stopwatch.GetTimestamp() - t1;
      object P(object o, string p) => o.GetType().GetProperty(p, Any)!.GetValue(o)!; if ((int)P(a, "Width") * (int)P(a, "Height") > 2000000) wide++;
      bool same = P(a, "Width").Equals(P(b, "Width")) && P(a, "Height").Equals(P(b, "Height")) && ((byte[])P(a, "Pixels")).AsSpan().SequenceEqual((byte[])P(b, "Pixels")) && (P(a, "ProcessedOutlinePixels") as Color[] ?? Array.Empty<Color>()).AsSpan().SequenceEqual(P(b, "ProcessedOutlinePixels") as Color[] ?? Array.Empty<Color>());
      if (!same) { bad++; ex = Path.GetRelativePath(root, f); } }
    Test(name, n > 20 && bad == 0 && patched, $"files={n} large={wide} different={bad} {ex} patched={patched} original={to * 1000 / Stopwatch.Frequency / n:F1}ms new={tm * 1000 / Stopwatch.Frequency / n:F1}ms");
    new Harmony("stardewnx.PelipperSwitchCompat").Patch(orig, new HarmonyMethod(mine)); }
  [EventPriority((EventPriority)2000)] void U0(object? s, UpdateTickingEventArgs e) => u0 = Stopwatch.GetTimestamp();
  [EventPriority((EventPriority)(-2000))] void U1(object? s, UpdateTickedEventArgs e) { u += Stopwatch.GetTimestamp() - u0; un++; }
  [EventPriority((EventPriority)2000)] void D0(object? s, RenderingEventArgs e) => d0 = Stopwatch.GetTimestamp();
  [EventPriority((EventPriority)(-2000))] void D1(object? s, RenderedEventArgs e) { d += Stopwatch.GetTimestamp() - d0; dn++; }
  public override void Entry(IModHelper h) {
    int t = 0, step = -1, wild = 0; bool asked = false, tested = false; string[] maps = { "Farm", "Forest", "Town", "Mountain" }; double ms = 1000.0 / Stopwatch.Frequency;
    h.Events.GameLoop.UpdateTicking += U0; h.Events.GameLoop.UpdateTicked += U1; h.Events.Display.Rendering += D0; h.Events.Display.Rendered += D1;
    h.Events.GameLoop.SaveLoaded += (_, _) => { step = 0; t = 0; Test("given a save without Pokemon, when loading it with the mods, then it loads", true, $"day {Game1.dayOfMonth} {Game1.currentSeason}"); };
    h.Events.GameLoop.Saved += (_, _) => { Test("given a loaded farm, when sleeping, then the day is saved", true, $"day {Game1.dayOfMonth}"); };
    h.Events.GameLoop.DayStarted += (_, _) => { if (step > maps.Length) { Monitor.Log("PROBE done", LogLevel.Info); } };
    h.Events.GameLoop.UpdateTicked += (_, _) => { t++;
      if (!asked && t > 90 && Game1.gameMode == 0) { if (!tested) { tested = true; try { Decoders(); } catch (Exception e) { Test("decoders", false, e.ToString()); } } asked = true; Game1.activeClickableMenu?.exitThisMenu(false); SaveGame.Load(Environment.GetEnvironmentVariable("PROBE_SAVE")); }
      if (step < 0) return; if (step <= maps.Length && Game1.activeClickableMenu != null) Game1.activeClickableMenu = null;
      if (step > maps.Length && t % 60 == 0 && Game1.activeClickableMenu is { } m) { if (m is StardewValley.Menus.ShippingMenu) m.receiveLeftClick(m.xPositionOnScreen, m.yPositionOnScreen); if (m is StardewValley.Menus.ShippingMenu sm && sm.okButton != null) m.receiveLeftClick(sm.okButton.bounds.Center.X, sm.okButton.bounds.Center.Y); else if (m.GetType().Name.Contains("LevelUpMenu")) AccessTools.Method(m.GetType(), "okButtonClicked").Invoke(m, null); }
      wild = Math.Max(wild, Game1.currentLocation?.characters.Count(c => c.GetType().Namespace == "PelipperTown") ?? 0);
      if (t % 420 == 180) { u = d = 0; un = dn = 0; }
      if (t % 420 == 0) { if (step > 0 && step <= maps.Length) Monitor.Log($"PROBE {Game1.currentLocation?.Name,-9} update={u * ms / Math.Max(un, 1):F2}ms draw={d * ms / Math.Max(dn, 1):F2}ms pokemon={wild} mem={Process.GetCurrentProcess().WorkingSet64 >> 20}MB", LogLevel.Info); wild = 0;
        if (step < maps.Length) Game1.warpFarmer(maps[step], 40, 30, false); else if (step == maps.Length) { Monitor.Log("PROBE sleeping", LogLevel.Info); Game1.player.isInBed.Value = true; Game1.NewDay(0f); } else if (step > maps.Length) Monitor.Log($"PROBE waiting menu={Game1.activeClickableMenu?.GetType().Name} newDay={Game1.newDay} event={Game1.eventUp}", LogLevel.Info); step++; } };
  } }
