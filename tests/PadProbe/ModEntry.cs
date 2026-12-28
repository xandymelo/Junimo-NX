using System.Reflection; using HarmonyLib; using Microsoft.Xna.Framework; using Microsoft.Xna.Framework.Input; using StardewModdingAPI; using StardewValley;
// Test only: a simulated controller. Which button throws a Poke Ball, and does the right stick click do one thing only?
public class ModEntry : Mod {
  static Buttons down; const BindingFlags Any = (BindingFlags)60;
  public static void Pad(ref GamePadState ____currentGamepadState) => ____currentGamepadState = new GamePadState(Vector2.Zero, Vector2.Zero, 0, 0, down);
  public static void Nothing() { }
  public static bool Yes(ref bool __result) { __result = true; return false; }
  static int recalls, journals; public static void Recalled() => recalls++; public static void Journal() => journals++;
  int t; bool asked; IEnumerator<int>? run; object pt = null!; int wait;
  void Say(bool ok, string s) => Monitor.Log($"PROBE {(ok ? "PASS" : "FAIL")} {s}", LogLevel.Info);
  string State() { var ps = pt.GetType().GetField("_throwing", Any)!.GetValue(pt)!; var c = ps.GetType().GetProperty("Value")!.GetValue(ps)!; return c.GetType().GetProperty("State", Any)!.GetValue(c)!.ToString()!; }
  public override void Entry(IModHelper h) { var har = new Harmony("padprobe");
    har.Patch(AccessTools.Method(typeof(InputState), "UpdateStates"), postfix: new HarmonyMethod(typeof(ModEntry), nameof(Pad)));
    var platform = typeof(Game).GetField("Platform", Any)!.GetValue(GameRunner.instance)!; var active = platform.GetType().BaseType!.GetProperty("IsActive", Any) ?? platform.GetType().GetProperty("IsActive", Any)!; var raw = platform.GetType().BaseType!.GetField("_isActive", Any);
    h.Events.GameLoop.UpdateTicked += (_, _) => { if (raw != null) raw.SetValue(platform, true); else active.SetValue(platform, true); };
    har.Patch(AccessTools.Method(AccessTools.TypeByName("StardewModdingAPI.Framework.Input.SInputState"), "TrueUpdate"), new HarmonyMethod(typeof(ModEntry), nameof(Nothing)));
    har.Patch(AccessTools.PropertyGetter(typeof(Game), "IsActive"), new HarmonyMethod(typeof(ModEntry), nameof(Yes)));
    h.Events.GameLoop.UpdateTicked += (_, _) => { if (t < 0) return; t++; Game1.options.pauseWhenOutOfFocus = false;
      if (!asked) { if (t > 90 && Game1.gameMode == 0) { asked = true; Game1.activeClickableMenu?.exitThisMenu(false); SaveGame.Load("mosu_458085793"); t = 0; } return; }
      if (!Context.IsWorldReady || t < 400) return;
      if (run == null) { var meta = h.ModRegistry.Get("Griff.PelipperTown")!; pt = meta.GetType().GetProperty("Mod", Any)!.GetValue(meta)!;
        har.Patch(pt.GetType().GetMethod("ToggleActiveCompanion", Any, null, Type.EmptyTypes, null) ?? pt.GetType().GetMethods(Any).First(m => m.Name == "ToggleActiveCompanion"), new HarmonyMethod(typeof(ModEntry), nameof(Recalled)));
        har.Patch(pt.GetType().GetMethods(Any).First(m => m.Name == "OpenCommandMenu"), new HarmonyMethod(typeof(ModEntry), nameof(Journal))); run = Steps(); }
      if (wait-- > 0) return; try { if (run.MoveNext()) { wait = run.Current; return; } } catch (Exception e) { Say(false, "probe error " + e.Message); }
      Monitor.Log("PROBE done", LogLevel.Info); t = int.MinValue; }; }
  void Clear() { if (Game1.CurrentEvent != null) { Game1.CurrentEvent.skipped = true; Game1.CurrentEvent.skipEvent(); } down = 0; Game1.chatBox.clickAway(); Game1.closeTextEntry(); Game1.activeClickableMenu = null; Game1.emoteMenu = null; Game1.dialogueUp = false; Game1.player.CurrentToolIndex = 0; }
  IEnumerator<int> Steps() {
    for (int i = 0, ok = 0; i < 60 && ok < 12; i++) { if (Game1.activeClickableMenu is { } setup && setup.GetType().Name == "JourneySetupMenu") { ok = 0; var done = setup.GetType().GetMethod("Complete", Any)!; var ct = done.GetParameters()[0].ParameterType;
      done.Invoke(setup, new[] { Activator.CreateInstance(ct, "custom", Array.Empty<string>(), new[] { "treecko" }, false) }); } else { ok++; Clear(); } yield return 15; }
    Clear(); Game1.player.Items[0] = ItemRegistry.Create("(O)Griff.PelipperTown_Pokeball", 20); Game1.warpFarmer("Farm", 64, 20, 2); yield return 180; Monitor.Log($"PROBE state: {Game1.currentLocation.Name}, free {Context.IsPlayerFree}, menu {Game1.activeClickableMenu?.GetType().Name}, event {Game1.eventUp}, gamepad {Game1.options.gamepadControls}, holding {Game1.player.ActiveObject?.QualifiedItemId}", LogLevel.Info);
    for (int i = 0; i < 30 && !Context.IsPlayerFree; i++) { Clear(); yield return 20; }
    Game1.player.Items[0] = ItemRegistry.Create("(O)Griff.PelipperTown_Pokeball", 20); Clear(); yield return 60; var pri = pt.GetType().Assembly.GetType("PelipperTown.PokemonInteractionPriority")!;
    Monitor.Log($"PROBE state 2: free {Context.IsPlayerFree}, event {Game1.eventUp}, gamepad {Game1.options.gamepadControls}, tile {Game1.player.TilePoint}, native target {pri.GetMethod("HasNativeTarget", Any)!.Invoke(null, new object[] { Game1.player, false, Point.Zero })}, sees A: {Helper.Input.GetState(SButton.ControllerA)}", LogLevel.Info);
    for (int i = 0; i < 100; i++) { down = Buttons.LeftTrigger; yield return 3; if (Helper.Input.IsDown(SButton.LeftTrigger)) { Monitor.Log($"PROBE controller live after {i}", LogLevel.Info); break; } } down = 0; yield return 10;
    for (int i = 0; i < 30 && !Context.IsPlayerFree; i++) { Clear(); yield return 20; }
    foreach (var (b, name, want) in new[] { (Buttons.A, "A", true), (Buttons.X, "Y (tool)", false), (Buttons.Y, "X (menu)", false) }) {
      Clear(); Game1.player.Items[0] = ItemRegistry.Create("(O)Griff.PelipperTown_Pokeball", 20); yield return 30; down = b; yield return 3; var seen = Helper.Input.GetState(b.ToSButton()); yield return 37; var s = State(); down = 0; yield return 5; var after = State(); yield return 150;
      Say((s == "Charging") == want, $"given a Poke Ball in hand, when holding {name}, then {(want ? "it is thrown" : "nothing is thrown")} (seen {seen}, free {Context.IsPlayerFree}, menu {Game1.activeClickableMenu?.GetType().Name}, held: {s}, released: {after}, left {Game1.player.Items[0]?.Stack})"); }
    Clear(); yield return 30; recalls = 0; down = Buttons.RightStick; yield return 5; down = 0; yield return 10;
    Say(recalls == 1 && !Game1.chatBox.isActive(), $"given the companion button on the right stick, when clicked, then only the Pokemon reacts (recalls {recalls}, chat open {Game1.chatBox.isActive()})");
    Game1.player.Items[0] = ItemRegistry.Create("(O)Griff.PelipperTown_Pokeball", 20); down = Buttons.A; yield return 40; var st = State(); var te = Game1.textEntry != null; down = 0; yield return 60;
    Say(st == "Charging" && !te, $"given the stick was just clicked, when holding A with a Poke Ball, then it is thrown (state {st}, keyboard open {te}, chat open {Game1.chatBox.isActive()})");
    Clear(); yield return 60; journals = 0; down = Buttons.RightStick; bool emote = false; for (int i = 0; i < 40; i++) { yield return 0; emote |= Game1.emoteMenu != null; } var menu = Game1.activeClickableMenu?.GetType().Name; down = 0; yield return 5;
    Say(!emote && menu == "PokemonCompanionMenu", $"given the right stick, when held, then only the journal opens (emotes {emote}, journal {journals}, menu {menu})"); Clear(); yield return 5; } }
