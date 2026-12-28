// Writes a quest text the way the game does overnight, with SAMPI-NX's serializers. usage: QuestWriteCheck <game folder> - x
// (set-up as in SaveReadCheck) Reads real farms with SAMPI-NX's own save reader (no SpaceCore) on .NET 9. usage: SaveReadCheck <game folder> <save cache folder or -> <reflection|generated> <save file...>
using System; using System.Collections.Generic; using System.Diagnostics; using System.IO; using System.IO.Compression; using System.Linq; using System.Reflection; using System.Runtime.CompilerServices; using System.Runtime.Loader; using System.Threading; using System.Xml.Serialization; using HarmonyLib;
static class Boot { public static List<string> Lines = new(); public static void Log(string s) { lock (Lines) Lines.Add(s); if (Environment.GetEnvironmentVariable("V") != null) Console.WriteLine("  " + s); } }
static class P {
  static bool Skip() => false; static Type tex;
  static bool Blank(ref object __result) { __result = RuntimeHelpers.GetUninitializedObject(tex); GC.SuppressFinalize(__result); foreach (var n in new[] { "width", "height" }) AccessTools.Field(tex, n)?.SetValue(__result, 256); return false; }
  static void Slash(ref string assetName) => assetName = assetName.Replace((char)92, '/');
  static int Main(string[] a) {
    string g = Path.GetFullPath(a[0]); var files = new[] { g, Path.Combine(g, "smapi-internal") }.SelectMany(d => Directory.GetFiles(d, "*.dll")).GroupBy(Path.GetFileNameWithoutExtension).ToDictionary(x => x.Key, x => x.First());
    AssemblyLoadContext.Default.Resolving += (c, n) => files.TryGetValue(n.Name, out var f) ? c.LoadFromAssemblyPath(f) : null;
    if (a[1] != "-") XmlCache.Install(new Harmony("cache"), Path.GetFullPath(a[1]));
    XmlHybrid.Install();
    var sdv = AssemblyLoadContext.Default.LoadFromAssemblyPath(files["Stardew Valley"]); var sg = sdv.GetType("StardewValley.SaveGame", true);
    var ser = (XmlSerializer)sg.GetField("serializer").GetValue(null);
    if (a[2] == "generated") { var mod = AssemblyLoadContext.Default.LoadFromAssemblyPath(Path.GetFullPath(Environment.GetEnvironmentVariable("MOD"))); Console.WriteLine($"{((int)mod.GetType("PelipperSwitchCompat.ModEntry", true).GetMethod("UseGeneratedReader", BindingFlags.Public | BindingFlags.Static).Invoke(null, new object[] { typeof(XmlHybrid) }) > 0 ? "PASS" : "FAIL")} given SAMPI-NX's reader, when the mod starts, then saves use the generated reader"); }
    // no window or images here: skip what only prepares drawing
    var h = new Harmony("nodraw"); var skip = new HarmonyMethod(typeof(P).GetMethod("Skip", BindingFlags.NonPublic | BindingFlags.Static));
    h.Patch(AccessTools.Method(sdv.GetType("StardewValley.BellsAndWhistles.PlayerStatusList"), "AddSpriteDefinition"), skip);
    var g1 = sdv.GetType("StardewValley.Game1"); var lcm = sdv.GetType("StardewValley.LocalizedContentManager");
    // the game's real data files, without graphics
    var mg = lcm.BaseType.Assembly; string content = Environment.GetEnvironmentVariable("CONTENT");
    h.Patch(AccessTools.Method(mg.GetType("Microsoft.Xna.Framework.Content.ContentManager"), "OpenStream"), new HarmonyMethod(typeof(P).GetMethod("Slash", BindingFlags.NonPublic | BindingFlags.Static)));
    tex = mg.GetType("Microsoft.Xna.Framework.Graphics.Texture2D", true);
    h.Patch(AccessTools.Method(mg.GetType("Microsoft.Xna.Framework.Content.Texture2DReader"), "Read", new[] { mg.GetType("Microsoft.Xna.Framework.Content.ContentReader"), tex }), new HarmonyMethod(typeof(P).GetMethod("Blank", BindingFlags.NonPublic | BindingFlags.Static)));
    var services = Activator.CreateInstance(mg.GetType("Microsoft.Xna.Framework.GameServiceContainer", true));
    g1.GetField("content").SetValue(null, Activator.CreateInstance(lcm, services, content));
    var one = RuntimeHelpers.GetUninitializedObject(g1); g1.GetField("game1").SetValue(null, one);
    foreach (var f in g1.GetFields(BindingFlags.Instance | BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.DeclaredOnly)) // empty lists instead of null
      if (f.GetValue(one) == null && !f.FieldType.IsAbstract && typeof(System.Collections.IEnumerable).IsAssignableFrom(f.FieldType) && f.FieldType.GetConstructor(Type.EmptyTypes) != null) f.SetValue(one, Activator.CreateInstance(f.FieldType));
    h.Patch(AccessTools.Method(g1, "getLocationFromName", new[] { typeof(string), typeof(bool) }), skip);
    var c0 = g1.GetField("content").GetValue(null); var loaders = sdv.GetType("StardewValley.DataLoader").GetMethods(BindingFlags.Public | BindingFlags.Static).Where(m => m.GetParameters().Length == 1).ToList();
    foreach (var f in g1.GetFields(BindingFlags.Static | BindingFlags.Public).Where(f => f.Name.EndsWith("Data") && typeof(System.Collections.IEnumerable).IsAssignableFrom(f.FieldType) && f.FieldType.IsGenericType)) {
      var fit = loaders.Where(m => f.FieldType.IsAssignableFrom(m.ReturnType)).ToList(); if (fit.Count == 1) f.SetValue(null, fit[0].Invoke(null, new[] { c0 })); else Boot.Log($"not loaded: {f.Name} ({fit.Count})"); }
    AccessTools.Method(sdv.GetType("StardewValley.CraftingRecipe"), "InitShared").Invoke(null, null);
    AccessTools.Method(sdv.GetType("StardewValley.ItemRegistry"), "RegisterItemTypes").Invoke(null, null);
    AccessTools.Field(g1, "xTileContent")?.SetValue(AccessTools.Field(g1, "xTileContent").IsStatic ? null : one, c0);
    var ws = g1.GetField("netWorldState"); ws.SetValue(null, Activator.CreateInstance(ws.FieldType, Activator.CreateInstance(sdv.GetType("StardewValley.Network.NetWorldState"))));
    AccessTools.Field(g1, "_player").SetValue(null, Activator.CreateInstance(sdv.GetType("StardewValley.Farmer")));
    h.Patch(AccessTools.Method(sdv.GetType("StardewValley.Options"), "setToDefaults"), skip);
    h.Patch(AccessTools.Method(AccessTools.TypeByName("xTile.Map"), "LoadTileSheets"), skip);
    h.Patch(AccessTools.Method(sdv.GetType("StardewValley.LocalMultiplayer"), "IsLocalMultiplayer"), skip);
    int bad = 0; void Check(bool ok, string t) { Console.WriteLine((ok ? "PASS " : "FAIL ") + t); if (!ok) bad++; }
    const BindingFlags Any = (BindingFlags)60; var de = sdv.GetType("StardewValley.Quests.DescriptionElement", true);
    XmlSerializer Like(bool spaceCore) { if (!spaceCore) return new XmlSerializer(de); // SpaceCore's serializers are built between these two calls
      var hy = typeof(XmlHybrid); var state = new object[1]; hy.GetMethod("CodegenPrefix", Any).Invoke(null, state); try { return new XmlSerializer(de); } finally { hy.GetMethod("CodegenFinalizer", Any).Invoke(null, new object[] { state[0], null }); } }
    var item = sdv.GetType("StardewValley.ItemRegistry").GetMethods().First(m => m.Name == "Create" && !m.IsGenericMethod).Invoke(null, new object[] { "(O)24", 1, 0, false });
    object Part(params object[] subs) => Activator.CreateInstance(de, "Strings\\StringsFromCSFiles:ItemDeliveryQuest.cs.13335", subs);
    string Write(XmlSerializer s, object o, out string err) { err = null; try { var w = new StringWriter(); s.Serialize(w, o); return w.ToString(); } catch (Exception e) { err = e.GetBaseException().GetType().Name + " in " + e.GetBaseException().StackTrace?.Split('\n')[0].Trim(); return null; } }
    foreach (bool sc in new[] { false, true }) { string who = sc ? "SpaceCore's serializer" : "the game's serializer"; var s = Like(sc);
      Write(s, Part("x"), out var e0); Check(e0 == null, $"given {who}, when writing a quest text without an item, then it works {e0}");
      var x = Write(s, Part(item, "Robin"), out var e1); Check(e1 == null && x.Contains("Parsnip"), $"given {who}, when writing a quest that asks for an item, then it works {e1}");
      if (x != null) { object back = null; string e2 = null; try { back = s.Deserialize(new StringReader(x)); } catch (Exception e) { e2 = e.GetBaseException().Message; } var again = back == null ? null : Write(s, back, out e2); Check(again == x, $"given {who}, when reading that quest back and writing it again, then it is the same {e2}"); }
      var err3 = new System.Collections.Concurrent.ConcurrentBag<string>(); var ths = Enumerable.Range(0, 4).Select(_ => new Thread(() => { for (int k = 0; k < 40; k++) { var y = Write(s, Part(item, "Robin"), out var er); if (y == null || x != null && y != x) err3.Add(er ?? "different text"); } })).ToList(); ths.ForEach(t => t.Start()); bool done = ths.All(t => t.Join(20000)); Check(done && err3.IsEmpty, $"given {who}, when four threads write at once, then all texts are right {(done ? err3.FirstOrDefault() : "stuck")}"); }
    return bad == 0 ? 0 : 1; } }
