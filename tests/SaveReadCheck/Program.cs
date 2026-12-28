// Reads real farms with SAMPI-NX's own save reader (no SpaceCore) on .NET 9. usage: SaveReadCheck <game folder> <save cache folder or -> <reflection|generated> <save file...>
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
    int bad = 0;
    foreach (string f in a.Skip(3)) {
      string name = Path.GetFileName(f), err = null; object o = null; var w = Stopwatch.StartNew();
      var th = new Thread(() => { try { using var s = File.OpenRead(f); int b = s.ReadByte(); s.Position = 0; using Stream z = b == 0x78 ? new ZLibStream(s, CompressionMode.Decompress) : s; o = ser.Deserialize(z); } catch (Exception e) { err = e.ToString(); } }, 16 << 20) { IsBackground = true }; th.Start();
      bool done = th.Join(60000); if (!done) err = "still reading after 60 s"; if (err != null) bad++;
      string info = ""; if (o != null) { object pl = sg.GetField("player").GetValue(o); info = $" locations={((System.Collections.ICollection)sg.GetField("locations").GetValue(o)).Count} year={sg.GetField("year").GetValue(o)} farmer={pl != null}"; }
      if (o != null && Environment.GetEnvironmentVariable("OUT") is string dir) { var sb = new StringWriter(); try { ser.Serialize(sb, o); File.WriteAllText(Path.Combine(dir, name + "." + a[2] + ".xml"), sb.ToString()); } catch (Exception e) { info += "\n     WRITE: " + string.Join(" ", e.GetBaseException().ToString().Split((char)10).Take(7).Select(x => x.Trim().Split(" in D:")[0])); } }
      Console.WriteLine($"{(err == null ? "PASS" : "FAIL")} given {name}, when read with the {a[2]} reader, then it opens ({w.ElapsedMilliseconds} ms{info}){(err == null ? "" : "\n     " + string.Join("\n     ", err.Split('\n').Take(8)))}");
    }
    foreach (var l in Boot.Lines.Where(l => l.Contains("read") || l.Contains("code for ") || l.Contains("not "))) Console.WriteLine("     log: " + l[..Math.Min(200, l.Length)]);
    return bad == 0 ? 0 : 1; } }
