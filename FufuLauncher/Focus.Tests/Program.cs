// SPDX-License-Identifier: MIT
using System.Diagnostics;
using FufuLauncher.Helpers;

if (args is ["child"]) return 23;
static void Check(bool ok, string name)
{
    if (!ok) throw new InvalidOperationException(name);
    Console.WriteLine($"OK {name}");
}

var profile = Path.Combine(AppContext.BaseDirectory, "sample.ini");
var sections = new Dictionary<string, Dictionary<string, string>>();
string current = "";
foreach (var raw in File.ReadLines(profile))
{
    var line = raw.Trim();
    if (line.StartsWith('[') && line.EndsWith(']'))
    {
        current = line[1..^1];
        sections.Add(current, new Dictionary<string, string>());
        continue;
    }
    var entry = line.Split('=', 2, StringSplitOptions.TrimEntries);
    if (entry.Length == 2 && entry[0] is "Type" or "Value") sections[current].Add(entry[0], entry[1]);
}
var enabled = sections.Where(p => p.Value.GetValueOrDefault("Type") == "bool" && p.Value["Value"] != "0")
    .Select(p => p.Key).ToHashSet();
Check(sections["TargetFps"]["Value"] == "120" && sections["FpsUnlock"]["Value"] == "1"
    && sections["DisableFog"]["Value"] == "1" && enabled.SetEquals(["FpsUnlock", "DisableFog"]),
    "template includes only requested display preferences");

var dir = Directory.CreateTempSubdirectory("Fufu-tests-");
try
{
    var ini = Path.Combine(dir.FullName, "config.ini");
    File.Copy(profile, ini);
    var original = File.ReadAllBytes(ini);
    var start = FocusGraphics.Read(ini);
    Check(start.Enabled && start.Fps == 120 && start.FogOff, "120 FPS is selected by default");
    start.Save(false, 120);
    var automatic = FocusGraphics.Read(ini);
    Check(!automatic.Enabled && automatic.Fps == 120 && automatic.FogOff, "follow game with saved 120 target");
    automatic.Save(true, 120);
    Check(File.ReadAllBytes(ini).SequenceEqual(original), "round trip preserves every other setting");
    // TargetFps and AutoExpeditionKey both use 120 in the template. Only change the FPS field.
    var expected = File.ReadAllText(ini).ReplaceLineEndings("\r\n");
    var position = expected.IndexOf("Value = 120", expected.IndexOf("[TargetFps]", StringComparison.Ordinal),
        StringComparison.Ordinal) + "Value = ".Length;
    var previous = expected.Remove(position, 3).Insert(position, "165");
    File.WriteAllText(ini, previous, System.Text.Encoding.UTF8);
    var custom = FocusGraphics.Read(ini);
    Check(custom.Fps == 165, "existing target is read without rewriting");
    custom.Save(true, 120);
    var saved = FocusGraphics.Read(ini);
    Check(saved.Enabled && saved.Fps == 120 && saved.FogOff &&
        File.ReadAllText(ini) == expected, "select 120 FPS without changing the shortcut key or other values");
    File.AppendAllText(ini, "\r\n; external change");
    try { saved.Save(false, 120); throw new Exception("stale write"); }
    catch (IOException) { Check(File.ReadAllText(ini).EndsWith("; external change"), "preserve external changes"); }
    File.AppendAllText(ini, "\r\n[TargetFps]\r\nValue=60");
    try { FocusGraphics.Read(ini); throw new Exception("duplicate accepted"); }
    catch (InvalidDataException) { Check(true, "reject ambiguous settings"); }

    Check(RollingLog.MaxBytes == 209715200 && RollingLog.Count == 20, "200 MiB in 20 volumes");
    var log = new RollingLog(dir.FullName, 20 * 100);
    var other = Path.Combine(dir.FullName, "my.log");
    File.WriteAllText(other, "keep");
    for (var i = 0; i < 66; ++i)
        if (!log.Write($"测试用记录测试用记录 seq={i:D3}")) throw new IOException();
    var slots = Enumerable.Range(0, RollingLog.Count).Select(log.Slot).ToArray();
    Check(slots.Select((path, i) => File.ReadAllText(path).Contains($"seq={65-i:D3}")).All(x => x),
        "keep newest volumes in order");
    Check(slots.Sum(p => new FileInfo(p).Length) <= 2000, "limit counts UTF-8 bytes");
    Check(!log.Write(new string('x', 150)), "reject oversized line");
    var concurrent = new RollingLog(dir.FullName);
    Parallel.For(0, 60, i => { if (!concurrent.Write($"thread={i}\r\nno-newline")) throw new IOException(); });
    Check(File.ReadAllLines(log.Slot(0)).Length == 61, "concurrent complete records");
    foreach (var file in slots)
    {
        using var stream = File.Create(file);
        stream.SetLength(RollingLog.MaxBytes / RollingLog.Count);
    }
    Check(concurrent.Write("overflow") && slots.Sum(p => new FileInfo(p).Length) <= RollingLog.MaxBytes
        && File.ReadAllText(other) == "keep", "roll at actual 200 MiB, preserve unrelated files");
    File.Delete(slots[2]);
    Directory.CreateDirectory(slots[2]);
    Check(!concurrent.Write("ignored") && Directory.Exists(slots[2]), "refuse occupied log path");

    var id = new GameIdentity("YuanShen.exe", 321, 0x12345);
    object?[] data = ["yuanshen.exe", "", "", @"C:\hidden\render.dll", "", "", "c0000005", "", "0x141", "12345"];
    Check(GameDiagnostics.Parse(id, data) == new Fault("render.dll", 0xc0000005), "event match and module privacy");
    Check(GameDiagnostics.Parse(id with { Pid = 322 }, data) == null &&
          GameDiagnostics.Parse(id with { Name = "Other.exe" }, data) == null &&
          GameDiagnostics.Parse(id with { Creation = 1 }, data) == null &&
          GameDiagnostics.Parse(id, []) == null, "no false positives for stale, unrelated or truncated events");
    data[6] = 0xc0000005u;
    data[8] = 321u;
    data[9] = 0x12345L;
    Check(GameDiagnostics.Parse(id, data) != null, "typed event fields");
    Check(GameDiagnostics.Find(id) == null, "Windows Application log query");
    var exe = Environment.ProcessPath!;
    var child = Process.Start(new ProcessStartInfo(exe, "child") { UseShellExecute = true })!;
    await GameDiagnostics.Watch(child, Path.GetFileName(exe)).WaitAsync(TimeSpan.FromSeconds(35));
    var lines = File.ReadAllLines(FocusLog.Files.Slot(0));
    Check(lines.Any(l => l.Contains("game_exit") && l.Contains("code=0x00000017")) &&
          lines.Last().Contains("result=unknown"), "fast exit 23 recorded without inventing a crash");
    return 0;
}
finally { dir.Delete(true); }
