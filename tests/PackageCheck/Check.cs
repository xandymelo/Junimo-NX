using Mono.Cecil;
using SvpcNxLauncher;
namespace SvpcNxLauncher { internal static class Program { public static List<string> Lines = new(); internal static void Log(string m) { Lines.Add(m); Console.WriteLine("    " + m); } } }

// usage: PackageCheck <scratch copy of sdcard/>   (the copy gets patched in place, never pass the real package)
static class Check
{
    static int failed;
    static void Test(string name, Func<string> run)
    {
        string err; try { err = run(); } catch (Exception e) { err = e.ToString(); }
        Console.WriteLine((err == null ? "PASS " : "FAIL ") + name + (err == null ? "" : "\n     " + err));
        if (err != null) failed++;
    }
    static int Main(string[] a)
    {
        string sd = a[0], app = Path.Combine(sd, "switch/SVPC-NX"), fw = Path.Combine(sd, "mono/framework_net9.0"), mods = Path.Combine(app, "Mods");
        string[] core = "BmFont.dll CPExtBmFont.dll GalaxyCSharp.dll Lidgren.Network.dll MonoGame.Framework.dll SkiaSharp.dll|Stardew Valley.deps.json|Stardew Valley.dll|StardewModdingAPI.deps.json|StardewModdingAPI.dll|StardewValley.GameData.dll Steamworks.NET.dll System.Data.HashFunction.Core.dll System.Data.HashFunction.Interfaces.dll System.Data.HashFunction.xxHash.dll TextCopy.dll xTile.dll"
            .Split('|').SelectMany(p => p.StartsWith("Stardew Valley") ? new[] { p } : p.Split(' ')).ToArray();
        Test("given the package, when listing the core files, then all 17 documented files exist", () => { var m = core.Where(f => !File.Exists(Path.Combine(app, f))).ToList(); return core.Length == 17 && m.Count == 0 ? null : $"{core.Length} listed, missing: {string.Join(", ", m)}"; });
        Test("given the package, when checking runtime files, then launcher, bridge, NRO, helper, content and framework exist", () => { var m = new[] { "SVPC-NX.nro", "SVPC-NX.Launcher.dll", "SVPC-NX.SmapiBridge.dll", "Mods/SVPC-NX.SwitchHelper/manifest.json", "Content/ContentHashes.json", "smapi-internal/0Harmony.dll" }.Where(f => !File.Exists(Path.Combine(app, f))).ToList(); return m.Count == 0 && File.Exists(Path.Combine(sd, "mono/config.ini")) ? null : "missing: " + string.Join(", ", m); });
        Test("given the package, when scanning it, then no saves are included", () => Directory.Exists(Path.Combine(app, "saves")) ? "saves/ present" : null);
        Test("given files for a FAT card, when checking names, then none is illegal or collides by case", () => {
            var all = Directory.EnumerateFileSystemEntries(sd, "*", SearchOption.AllDirectories).ToList();
            var bad = all.Where(p => Path.GetFileName(p).IndexOfAny("\\:*?\"<>|".ToCharArray()) >= 0 || Path.GetFileName(p).StartsWith("._") || Path.GetFileName(p) == ".DS_Store")
                .Concat(all.GroupBy(p => p.ToLowerInvariant()).Where(g => g.Count() > 1).Select(g => g.First())).ToList();
            return bad.Count == 0 ? null : string.Join("\n     ", bad.Take(10)); });
        Test("given the user's desktop DLLs, when the SVPC-NX auto-patcher runs, then every patch applies without errors", () => {
            SvpcAutoPatcher.EnsurePatched(app);
            var bad = Program.Lines.Where(l => l.Contains("failed", StringComparison.OrdinalIgnoreCase) || l.Contains("ERROR") || l.Contains("not found") || l.Contains("absent")).ToList();
            foreach (var need in new[] { "Patched Stardew Valley.dll", "Patched SMAPI.Toolkit.dll", "Patched StardewModdingAPI.dll", "Patched 0Harmony.dll", "Patched MonoMod.Common.dll", "Patched SaveGame", "Complete & stamped" })
                if (!Program.Lines.Any(l => l.Contains(need))) bad.Add("no log line: " + need);
            return bad.Count == 0 ? null : string.Join("\n     ", bad); });

        var dirs = Directory.EnumerateFiles(mods, "manifest.json", SearchOption.AllDirectories).Select(Path.GetDirectoryName).ToList();
        foreach (string dll in dirs.SelectMany(d => Directory.EnumerateFiles(d, "*.dll")).OrderBy(x => x))
            Test($"given {Path.GetFileName(dll)} loaded without SMAPI's rewriter, when resolving its references, then every type and member exists", () => Refs(dll, app, fw));
        Console.WriteLine(failed == 0 ? "ALL PASSED" : failed + " FAILED");
        return failed == 0 ? 0 : 1;
    }
    static string Refs(string dll, string app, string fw)
    {
        var r = new DefaultAssemblyResolver();
        foreach (var d in r.GetSearchDirectories()) r.RemoveSearchDirectory(d);
        foreach (var d in new[] { Path.GetDirectoryName(dll), app, Path.Combine(app, "smapi-internal"), fw }) r.AddSearchDirectory(d);
        using var asm = AssemblyDefinition.ReadAssembly(dll, new ReaderParameters { AssemblyResolver = r });
        var bad = new SortedSet<string>();
        foreach (var t in asm.MainModule.GetTypeReferences()) { try { if (t.Resolve() == null) bad.Add("type " + t.FullName + " @ " + t.Scope); } catch (Exception e) { bad.Add("type " + t.FullName + ": " + e.Message); } }
        foreach (var m in asm.MainModule.GetMemberReferences())
        {
            if (m.DeclaringType is ArrayType) continue;
            try { if (m.Resolve() == null) bad.Add("member " + m.FullName); } catch (Exception e) { bad.Add("member " + m.FullName + ": " + e.Message); }
        }
        return bad.Count == 0 ? null : string.Join("\n     ", bad.Take(25)) + $"\n     ({bad.Count} total)";
    }
}
