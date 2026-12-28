using System;
using System.Collections;
using System.Diagnostics;
using System.IO;
using System.Reflection;
using HarmonyLib;
using Microsoft.Xna.Framework;
using Microsoft.Xna.Framework.Graphics;
using StardewModdingAPI;
using StardewValley;

namespace PelipperSwitchCompat;

/// <summary>Replaces only WildSpritePreloader.Decode (background thread) with the StbImageSharp decoder bundled in MonoGame.
/// If anything here throws, Pelipper Town catches it and loads the sprite the normal way.</summary>
public class ModEntry : Mod
{
    const BindingFlags Any = BindingFlags.Static | BindingFlags.Instance | BindingFlags.Public | BindingFlags.NonPublic;
    static MethodInfo fromMemory, needsWrapping, tryPlan, wrap, tint;
    static PropertyInfo width, height, data;
    static ConstructorInfo result;
    static object rgba;

    public override void Entry(IModHelper helper)
    {
        LocalServerWithoutNetworkInfo();
        KeepScreenWhenNothingChanged();
        helper.Events.GameLoop.GameLaunched += (_, _) => { RegisterOtherPads(); FaceButtonsLikeRetail(); };
        ReadSavesWithGeneratedCode();
        if (!helper.ModRegistry.IsLoaded("Griff.PelipperTown")) return; // the rest is only for Pelipper Town
        ReleaseOnDeparture();
        helper.Events.GameLoop.UpdateTicking += (_, _) => OneActionPerStickClick();
        try
        {
            Type T(string n) => AccessTools.TypeByName("PelipperTown." + n) ?? throw new MissingMemberException(n);
            Assembly mg = typeof(Texture2D).Assembly;
            Type image = mg.GetType("StbImageSharp.ImageResult", true), components = mg.GetType("StbImageSharp.ColorComponents", true);
            fromMemory = Need(image.GetMethod("FromMemory", Any, null, new[] { typeof(byte[]), components }, null));
            rgba = Enum.Parse(components, "RedGreenBlueAlpha");
            width = image.GetProperty("Width"); height = image.GetProperty("Height"); data = image.GetProperty("Data");
            Type layout = T("AtlasWrapLayout");
            needsWrapping = Need(layout.GetMethod("NeedsWrapping", Any)); tryPlan = Need(layout.GetMethod("TryPlan", Any));
            wrap = Need(layout.GetMethod("Wrap", Any)).MakeGenericMethod(typeof(byte));
            tint = Need(T("PokemonOutlineTintProcessor").GetMethod("TintOutlines", Any));
            result = Need(T("DecodedWildSprite").GetConstructor(Any, null, new[] { typeof(int), typeof(int), typeof(byte[]), typeof(Color[]), typeof(double), typeof(double) }, null));
            new Harmony(ModManifest.UniqueID).Patch(Need(T("WildSpritePreloader").GetMethod("Decode", Any)), new HarmonyMethod(typeof(ModEntry), nameof(Decode)));
            Monitor.Log("Wild sprites use the managed decoder.", LogLevel.Info);
        }
        catch (Exception e) { Monitor.Log("Not active, this Pelipper Town version works differently: " + e.Message, LogLevel.Warn); }
    }

    static FieldInfo encounters;
    static MethodInfo despawn, ordinary, occupied;
    static PropertyInfo id, location, suspended, shiny;
    static IMonitor log;

    /// <summary>Pelipper Town hides the wild Pokemon of a map when everyone leaves it, but keeps their textures until the end of the day.
    /// This removes the ordinary ones instead, as the mod already does in dungeons. Bosses, event Pokemon and shinies stay.</summary>
    void ReleaseOnDeparture()
    {
        try
        {
            log = Monitor;
            Type c = AccessTools.TypeByName("PelipperTown.WildEncounterController"), e = AccessTools.TypeByName("PelipperTown.WildEncounter");
            encounters = Need(c.GetField("_encounters", Any)); despawn = Need(c.GetMethod("DespawnEncounter", Any));
            ordinary = Need(c.GetMethod("IsOrdinaryAmbientEncounter", Any)); occupied = Need(c.GetMethod("IsLocationOccupied", Any));
            id = Need(e.GetProperty("EncounterId", Any)); location = Need(e.GetProperty("Location", Any));
            suspended = Need(e.GetProperty("IsSuspended", Any)); shiny = Need(e.GetProperty("IsShiny", Any));
            new Harmony(ModManifest.UniqueID).Patch(Need(c.GetMethod("HandleLocationDeparture", Any)), postfix: new HarmonyMethod(typeof(ModEntry), nameof(AfterDeparture)));
            Monitor.Log("Wild sprites are released when leaving a map.", LogLevel.Info);
        }
        catch (Exception e) { Monitor.Log("Release on departure not active: " + e.Message, LogLevel.Warn); }
    }

    public static void AfterDeparture(object __instance, object[] __args)
    {
        object left = __args[0];
        if (left == null || ReferenceEquals(left, __args[1])) return;
        try
        {
            if ((bool)occupied.Invoke(null, new[] { left })) return;
            var gone = new ArrayList();
            foreach (object e in ((IDictionary)encounters.GetValue(__instance)).Values)
                if (ReferenceEquals(location.GetValue(e), left) && (bool)suspended.GetValue(e) && !(bool)shiny.GetValue(e) && (bool)ordinary.Invoke(null, new[] { e })) gone.Add(id.GetValue(e));
            foreach (object key in gone) despawn.Invoke(__instance, new[] { key, false });
        }
        catch (Exception e) { log.LogOnce("Could not release wild sprites: " + e.GetBaseException().Message, LogLevel.Warn); }
    }

    /// <summary>SAMPI-NX registers only the first controller, so nobody else can join in split screen. Registers controllers 2 to 4.</summary>
    void RegisterOtherPads()
    {
        try
        {
            Assembly mg = typeof(Texture2D).Assembly;
            Type gp = mg.GetType("Microsoft.Xna.Framework.Input.GamePad", true), sdl = mg.GetType("Sdl", true);
            var pads = (IDictionary)Need(gp.GetField("Gamepads", Any)).GetValue(null);
            MethodInfo add = Need(gp.GetMethod("AddDevice", Any));
            int seen = (int)Call(sdl.GetNestedType("Joystick", Any), "NumJoysticks");
            for (int i = pads.Count; pads.Count > 0 && i < Math.Min(seen, 4); i++)
                if (Convert.ToInt32(Call(sdl.GetNestedType("GameController", Any), "IsGameController", i)) != 0) add.Invoke(null, new object[] { i });
            Monitor.Log($"Controllers: {pads.Count} registered, {seen} seen.", LogLevel.Info);
        }
        catch (Exception e) { Monitor.Log("Could not register more controllers: " + e.GetBaseException().Message, LogLevel.Warn); }
    }

    /// <summary>Split screen connects the players over 127.0.0.1. The console can't list network interfaces, which stopped the local
    /// server from starting, and may not resolve names, so neither is needed here.</summary>
    void LocalServerWithoutNetworkInfo()
    {
        try
        {
            var harmony = new Harmony(ModManifest.UniqueID);
            HarmonyMethod Use(string n) => new HarmonyMethod(typeof(ModEntry), n);
            Type T(string n) => AccessTools.TypeByName(n) ?? throw new MissingMemberException(n);
            Assembly.Load("Lidgren.Network"); // not loaded yet when no other mod needed it
            harmony.Patch(Need(T("Lidgren.Network.NetUtility").GetMethod("GetNetworkInterface", Any)), Use(nameof(NoInterface)));
            harmony.Patch(Need(T("StardewValley.Network.LidgrenServer").GetMethod("IsLocal", Any)), Use(nameof(LoopbackIsLocal)));
            harmony.Patch(Need(T("Lidgren.Network.NetUtility").GetMethod("Resolve", Any, null, new[] { typeof(string) }, null)), Use(nameof(LocalhostIsLoopback)));
            Monitor.Log("Local server works without network information.", LogLevel.Info);
        }
        catch (Exception e) { Monitor.Log("Split screen fix not active: " + e.GetBaseException().Message, LogLevel.Warn); }
    }

    public static bool NoInterface(ref object __result) { __result = null; return false; }

    public static bool LoopbackIsLocal(string __0, ref bool __result)
    {
        if (!System.Net.IPAddress.TryParse(__0, out var ip) || !System.Net.IPAddress.IsLoopback(ip)) return true;
        __result = true;
        return false;
    }

    public static bool LocalhostIsLoopback(string __0, ref System.Net.IPAddress __result)
    {
        if (__0 != "localhost") return true;
        __result = System.Net.IPAddress.Loopback;
        return false;
    }

    static object generatedReaders;
    static MethodInfo mark;

    /// <summary>Without SpaceCore, SAMPI-NX reads saves through reflection, and loading a farm hung on the console. With SpaceCore it uses
    /// the generated reader, which works, so that one is used here too. SpaceCore's own serializers are already read that way.</summary>
    void ReadSavesWithGeneratedCode()
    {
        if (Helper.ModRegistry.IsLoaded("spacechase0.SpaceCore")) return;
        try
        {
            Type hybrid = Array.Find(AppDomain.CurrentDomain.GetAssemblies(), a => a.GetName().Name == "SmapiNx.Boot")?.GetType("XmlHybrid");
            if (hybrid == null) return; // not on the console
            int n = UseGeneratedReader(hybrid);
            new Harmony(ModManifest.UniqueID).Patch(Need(AccessTools.Method("StardewValley.SaveSerialization.SaveSerializer:GetSerializer")), postfix: new HarmonyMethod(typeof(ModEntry), nameof(AfterGetSerializer)));
            Monitor.Log($"Saves are read with generated code ({n} serializers).", LogLevel.Info);
        }
        catch (Exception e) { Monitor.Log("Generated save reader not active: " + e.GetBaseException().Message, LogLevel.Warn); }
    }

    public static int UseGeneratedReader(Type hybrid)
    {
        generatedReaders = Need(hybrid.GetField("needsCodegen", Any)).GetValue(null);
        mark = Need(generatedReaders.GetType().GetMethod("AddOrUpdate"));
        int n = 0;
        foreach (FieldInfo f in typeof(SaveGame).GetFields(Any))
            if (f.IsStatic && f.GetValue(null) is System.Xml.Serialization.XmlSerializer s) { AfterGetSerializer(s); n++; }
        return n;
    }

    public static void AfterGetSerializer(object __result) { if (__result != null) mark.Invoke(generatedReaders, new[] { __result, (object)true }); }

    static readonly System.Runtime.CompilerServices.ConditionalWeakTable<Game1, object> applied = new();

    /// <summary>Opening the game menu makes a temporary Options object (OptionsPage reads the startup preferences), and its defaults ask
    /// for a window refresh. That recreates the full screen textures at the same size; on the console about 32 MB is lost each time
    /// at 1080p, until the game closes. While playing, a refresh that changes nothing is skipped.</summary>
    void KeepScreenWhenNothingChanged()
    {
        try
        {
            MethodInfo m = Need(typeof(Game1).GetMethod("SetWindowSize", Any));
            new Harmony(ModManifest.UniqueID).Patch(m, new HarmonyMethod(typeof(ModEntry), nameof(BeforeResize)), new HarmonyMethod(typeof(ModEntry), nameof(AfterResize)));
            Monitor.Log("Screen textures are kept when the menu opens.", LogLevel.Info);
        }
        catch (Exception e) { Monitor.Log("Screen fix not active: " + e.GetBaseException().Message, LogLevel.Warn); }
    }

    static object Screen(int w, int h) => (w, h, Game1.gameMode, GameRunner.instance.gameInstances.Count, Game1.options.zoomLevel, Game1.options.uiScale, Game1.options.lightingQuality, Game1.options.vsyncEnabled);

    public static bool BeforeResize(Game1 __instance, int __0, int __1) =>
        !(Game1.gameMode == Game1.playingGameMode && __instance.screen is { IsDisposed: false } && __instance.uiScreen is { IsDisposed: false }
          && applied.TryGetValue(__instance, out object last) && last.Equals(Screen(__0, __1)));

    public static void AfterResize(Game1 __instance, int __0, int __1, bool __runOriginal) { if (__runOriginal) applied.AddOrUpdate(__instance, Screen(__0, __1)); }

    /// <summary>SAMPI-NX maps all face buttons by label. The retail game confirms with A, but uses tools with Y (left) and opens the menu
    /// with X (top), so only those two go back to their position.</summary>
    void FaceButtonsLikeRetail()
    {
        try
        {
            Type boot = Array.Find(AppDomain.CurrentDomain.GetAssemblies(), a => a.GetName().Name == "SmapiNx.Boot")?.GetType("Boot");
            if (boot == null) return; // not on the console
            string map = SwapXY((string)Need(boot.GetField("SwitchPadMapping", Any)).GetRawConstantValue());
            Monitor.Log("Buttons X and Y like the retail game: " + Need(boot.GetMethod("SDL_GameControllerAddMapping", Any)).Invoke(null, new object[] { map }), LogLevel.Info);
        }
        catch (Exception e) { Monitor.Log("Could not change buttons X and Y: " + e.GetBaseException().Message, LogLevel.Warn); }
    }

    public static string SwapXY(string map) => map.Contains(",x:b2,y:b3,") ? map.Replace(",x:b2,y:b3,", ",x:b3,y:b2,") : throw new InvalidOperationException("other mapping");

    object pelipperConfig;
    PropertyInfo modEnabled, recallButton, journalButton;
    bool stickLookupDone;

    /// <summary>Pelipper Town recalls the Pokemon with a right stick click and opens its journal when held, but the game also opens the
    /// chat (click) or the emotes (held). While the mod uses that button, the game doesn't count how long it is held.</summary>
    void OneActionPerStickClick()
    {
        if (!Context.IsWorldReady) return;
        try
        {
            if (!stickLookupDone)
            {
                stickLookupDone = true;
                object meta = Helper.ModRegistry.Get("Griff.PelipperTown");
                object mod = meta?.GetType().GetProperty("Mod", Any)?.GetValue(meta);
                object config = Need(mod?.GetType().GetField("_config", Any)).GetValue(mod);
                PropertyInfo P(string n) => config.GetType().GetProperty(n, Any) ?? throw new MissingMemberException(n);
                modEnabled = P("Enabled"); recallButton = P("RecallControllerKey"); journalButton = P("CommandControllerKey");
                pelipperConfig = config;
                Monitor.Log("The right stick click only controls the Pokemon.", LogLevel.Info);
            }
            if (pelipperConfig == null || !(bool)modEnabled.GetValue(pelipperConfig)) return;
            if ((SButton)recallButton.GetValue(pelipperConfig) == SButton.RightStick || (SButton)journalButton.GetValue(pelipperConfig) == SButton.RightStick) Game1.rightStickHoldTime = 0;
        }
        catch (Exception e) { pelipperConfig = null; Monitor.Log("Right stick fix not active: " + e.GetBaseException().Message, LogLevel.Warn); }
    }

    static object Call(Type t, string name, params object[] args) =>
        t.GetMethod(name, Any) is { } m ? m.Invoke(null, args) : ((Delegate)Need(t.GetField(name, Any)).GetValue(null)).DynamicInvoke(args);

    static M Need<M>(M m) where M : MemberInfo => m ?? throw new MissingMemberException(typeof(M).Name);

    public static bool Decode(string filePath, int frameWidth, int frameHeight, bool processOutlines, ref object __result)
    {
        __result = null;
        if (string.IsNullOrWhiteSpace(filePath) || !File.Exists(filePath)) return false;
        long start = Stopwatch.GetTimestamp();
        object image = fromMemory.Invoke(null, new[] { File.ReadAllBytes(filePath), rgba });
        if (image == null) return false;
        int w = (int)width.GetValue(image), h = (int)height.GetValue(image);
        var pixels = (byte[])data.GetValue(image);
        if ((bool)needsWrapping.Invoke(null, new object[] { w, h }))
        {
            object[] plan = { w, h, frameWidth, frameHeight, 0, 0 };
            if ((bool)tryPlan.Invoke(null, plan))
            {
                pixels = (byte[])wrap.Invoke(null, new object[] { pixels, w, h, frameWidth, frameHeight, plan[4], plan[5], 4 });
                w = (int)plan[4] * frameWidth; h = (int)plan[5] * frameHeight;
            }
        }
        long decoded = Stopwatch.GetTimestamp(), done = decoded;
        Color[] outlines = null;
        if (processOutlines)
        {
            var colors = new Color[w * h];
            for (int i = 0, p = 0; i < colors.Length; i++, p += 4) colors[i] = new Color(pixels[p], pixels[p + 1], pixels[p + 2], pixels[p + 3]);
            outlines = (Color[])tint.Invoke(null, new object[] { colors, w, h, frameWidth, frameHeight });
            done = Stopwatch.GetTimestamp();
        }
        double ms = 1000.0 / Stopwatch.Frequency;
        __result = result.Invoke(new object[] { w, h, pixels, outlines, (decoded - start) * ms, (done - decoded) * ms });
        return false;
    }
}
