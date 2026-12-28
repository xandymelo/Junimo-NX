using System.Diagnostics; using StardewModdingAPI; using StardewModdingAPI.Events; using StardewValley;
// Test-only: loads PROBE_SAVE, visits a few maps and logs CPU time per update and per draw. Never sleeps or saves.
public class ModEntry : Mod {
  long u0, d0; double u, d; int un, dn;
  [EventPriority(EventPriority.High + 1000)] void U0(object s, UpdateTickingEventArgs e) => u0 = Stopwatch.GetTimestamp();
  [EventPriority(EventPriority.Low - 1000)] void U1(object s, UpdateTickedEventArgs e) { u += Stopwatch.GetTimestamp() - u0; un++; }
  [EventPriority(EventPriority.High + 1000)] void D0(object s, RenderingEventArgs e) => d0 = Stopwatch.GetTimestamp();
  [EventPriority(EventPriority.Low - 1000)] void D1(object s, RenderedEventArgs e) { d += Stopwatch.GetTimestamp() - d0; dn++; }
  public override void Entry(IModHelper h) {
    int t = 0, step = -1; bool asked = false; string[] maps = { "Farm", "Forest", "Town" }; double ms = 1000.0 / Stopwatch.Frequency;
    h.Events.GameLoop.UpdateTicking += U0; h.Events.GameLoop.UpdateTicked += U1; h.Events.Display.Rendering += D0; h.Events.Display.Rendered += D1;
    h.Events.GameLoop.SaveLoaded += (_, _) => { step = 0; t = 0; Monitor.Log($"PROBE furniture={Game1.locations.Sum(l => l.furniture.Count)} homeBeds={Game1.getFarm().buildings.Select(b => b.GetIndoors()).OfType<StardewValley.Locations.FarmHouse>().Append(Game1.RequireLocation<StardewValley.Locations.FarmHouse>("FarmHouse")).Sum(h => h.furniture.Count(f => f is StardewValley.Objects.BedFurniture))} water={string.Join(",", Game1.player.Items.OfType<StardewValley.Tools.WateringCan>().Select(w => w.WaterLeft))}", LogLevel.Info); };
    h.Events.GameLoop.UpdateTicked += (_, _) => { t++;
      if (!asked && Game1.activeClickableMenu is StardewValley.Menus.TitleMenu && t > 60) { asked = true; Game1.activeClickableMenu.exitThisMenu(false); SaveGame.Load(Environment.GetEnvironmentVariable("PROBE_SAVE")); }
      if (step < 0) return;
      if (t % 240 == 90) { u = d = 0; un = dn = 0; }
      if (t % 240 == 0) {
        if (step > 0) Monitor.Log($"PROBE {Game1.currentLocation?.Name,-7} update={u * ms / Math.Max(un, 1):F2}ms draw={d * ms / Math.Max(dn, 1):F2}ms frames={dn}", LogLevel.Info);
        if (step < maps.Length) Game1.warpFarmer(maps[step], 40, 30, false); else Monitor.Log("PROBE done", LogLevel.Info);
        step++; } };
  } }
