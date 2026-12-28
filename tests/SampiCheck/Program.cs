// usage: SampiCheck <switch/smapi-nx folder>. Reads only. Exit 1 when a test fails.
using Mono.Cecil;
string A = args[0], G = Path.Combine(A, "game"), M = Path.Combine(G, "Mods"); int bad = 0;
void Test(string name, IEnumerable<string> problems) { var p = problems.Distinct().ToList(); if (p.Count > 0) bad++; Console.WriteLine($"{(p.Count == 0 ? "PASS" : "FAIL")} {name}"); foreach (var x in p.Take(25)) Console.WriteLine("     " + x); if (p.Count > 25) Console.WriteLine($"     ... {p.Count} total"); }
IEnumerable<string> Missing(params string[] f) => f.Where(x => !File.Exists(Path.Combine(A, x))).Select(x => "missing " + x);
Test("given the package, when listing it, then game, SMAPI and runtime files are there", Missing("smapi_nx.nro", "config.ini", "game/Stardew Valley.dll", "game/StardewModdingAPI.dll", "game/SmapiNx.Boot.dll", "game/Stardew Valley.deps.json", "game/StardewModdingAPI.deps.json", "game/MonoGame.Framework.dll", "game/Content/Data/Objects.xnb", "mono/lib_net9.0/System.Private.CoreLib.dll", "mono/etc/icudt77l.dat"));
if (!Directory.Exists(G)) return 1;
var all = new[] { "mono/lib_net9.0", "mono/framework_net9.0", "game", "game/smapi-internal" }.Select(d => Path.Combine(A, d)).Where(Directory.Exists).SelectMany(d => Directory.GetFiles(d, "*.dll")).Concat(Directory.Exists(M) ? Directory.GetFiles(M, "*.dll", SearchOption.AllDirectories) : []).ToList();
var res = new Res(all); var rp = new ReaderParameters { AssemblyResolver = res };
// SAMPI-NX v1.0 ships this SMAPI without MonoMod.Common (it uses a newer Harmony), so that gap is upstream and expected.
IEnumerable<string> Refs(IEnumerable<string> files) => Refs0(files).Where(x => !x.Contains("MonoMod.Common") && !x.Contains("MonoMod.Utils.ReflectionHelper::GetModuleType"));
IEnumerable<string> Refs0(IEnumerable<string> files) {
  foreach (var f in files) { using var m = ModuleDefinition.ReadModule(f, rp); string n = Path.GetFileName(f);
    foreach (var r in m.AssemblyReferences) if (!res.Has(r.Name)) yield return $"{n}: assembly {r.Name}";
    foreach (var t in m.GetTypeReferences()) { string? e = null; try { if (res.Has(t.Scope.Name) && t.Resolve() == null) e = "not found"; } catch (Exception x) { e = x.GetType().Name; } if (e != null) yield return $"{n}: type {t.FullName} [{t.Scope.Name}] {e}"; }
    foreach (var r in m.GetMemberReferences()) { string? e = null; try { if (r.DeclaringType is ArrayType) continue; if (r.DeclaringType.Resolve() == null) continue; if (r is MethodReference mr ? mr.Resolve() == null : ((FieldReference)r).Resolve() == null) e = "not found"; } catch (Exception x) { e = x.GetType().Name; } if (e != null) yield return $"{n}: {r.FullName}"; } } }
Test("given SMAPI-NX's own DLLs, when resolving references against this game, then nothing is missing", Refs(new[] { "SmapiNx.Boot.dll", "SmapiNx.Runtime.dll", "StardewModdingAPI.dll" }.Select(x => Path.Combine(G, x)).Concat(Directory.GetFiles(Path.Combine(G, "smapi-internal"), "SMAPI*.dll"))));
Test("given the mods, when resolving references, then nothing is missing", Refs(Directory.GetFiles(M, "*.dll", SearchOption.AllDirectories)));
Test("given the save code step, when it ran, then save serializers were made", Directory.Exists(A + "/home/smapi-nx-aot") && Directory.GetFiles(A + "/home/smapi-nx-aot", "SmapiNxXml2_*.dll").Length > 0 ? [] : ["none"]);
Test("given the turbo build, when it ran, then the launcher is native and in JIT mode", [.. File.Exists(A + "/jit") ? Array.Empty<string>() : ["no jit marker"], .. new FileInfo(A + "/smapi_nx.nro") is { Exists: true, Length: > 150_000_000 } ? Array.Empty<string>() : ["launcher too small: not the turbo build"]]);
Test("given a FAT card, when checking names, then all are plain and unique", Directory.GetFiles(A, "*", SearchOption.AllDirectories).Where(f => f.Any(c => c > 126 || "\":*?<>|".Contains(c)) || Path.GetFileName(f).StartsWith("._") || f.EndsWith(".DS_Store")));
return bad == 0 ? 0 : 1;
class Res(List<string> files) : BaseAssemblyResolver { readonly Dictionary<string, string> map = files.GroupBy(f => Path.GetFileNameWithoutExtension(f)).ToDictionary(g => g.Key, g => g.First()); readonly Dictionary<string, AssemblyDefinition> c = new();
  public bool Has(string n) => map.ContainsKey(n.EndsWith(".dll") ? n[..^4] : n);
  public override AssemblyDefinition Resolve(AssemblyNameReference n, ReaderParameters p) => c.TryGetValue(n.Name, out var a) ? a : c[n.Name] = map.TryGetValue(n.Name, out var f) ? AssemblyDefinition.ReadAssembly(f, new ReaderParameters { AssemblyResolver = this }) : throw new AssemblyResolutionException(n); }
