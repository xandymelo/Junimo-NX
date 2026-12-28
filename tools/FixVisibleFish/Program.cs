using Mono.Cecil;
using Mono.Cecil.Cil;
// Stardew 1.6.14+ added a trailing optional string parameter to these methods. SMAPI adapts old mods when it loads
// them, but SVPC-NX turns that off (RewriteMods=false), so do it here: pass null for the new parameter.
// usage: FixVisibleFish <showFishInWater.dll>
string path = args[0];
var old = new Dictionary<string, int> {
    ["StardewValley.ArgUtility::TryGet"] = 5, ["StardewValley.ArgUtility::TryGetFloat"] = 4,
    ["StardewValley.ArgUtility::TryGetInt"] = 4, ["StardewValley.Internal.ItemQueryContext::.ctor"] = 3 };
using var asm = AssemblyDefinition.ReadAssembly(new MemoryStream(File.ReadAllBytes(path)));
var mod = asm.MainModule; int n = 0;
foreach (var m in mod.GetTypes().SelectMany(t => t.Methods).Where(m => m.HasBody))
{
    var il = m.Body.GetILProcessor();
    foreach (var ins in m.Body.Instructions.ToList())
    {
        if (ins.Operand is not MethodReference r || !old.TryGetValue(r.DeclaringType.FullName + "::" + r.Name, out int count) || r.Parameters.Count != count) continue;
        var to = new MethodReference(r.Name, r.ReturnType, r.DeclaringType) { HasThis = r.HasThis };
        foreach (var p in r.Parameters) to.Parameters.Add(new ParameterDefinition(p.ParameterType));
        to.Parameters.Add(new ParameterDefinition(mod.TypeSystem.String));
        il.InsertAfter(ins, il.Create(ins.OpCode, to));
        ins.OpCode = OpCodes.Ldnull; ins.Operand = null; // edited in place so jumps to the call still land here
        n++;
    }
    if (n > 0) foreach (var i in m.Body.Instructions) // short jumps may no longer reach
        if (i.OpCode.OperandType == OperandType.ShortInlineBrTarget)
            i.OpCode = (OpCode)typeof(OpCodes).GetField(i.OpCode.Code.ToString()[..^2])!.GetValue(null)!;
}
if (n == 0) { Console.WriteLine("nothing to fix"); return; }
asm.Write(path); Console.WriteLine($"fixed {n} calls in {Path.GetFileName(path)}");
