// SPDX-License-Identifier: MIT
using System.Diagnostics;
using System.Text;
using System.Text.Encodings.Web;
using System.Text.Json;
using Microsoft.Win32;

namespace FufuLauncher.Helpers;

// The game's own volumetric fog preference. This is independent of the launcher INI.
internal static class NativeFog
{
    private const string ValueName = "GENERAL_DATA_h2389025596";
    private const int MaxSize = 4 * 1024 * 1024;

    private static RegistryKey Open(string exe, bool write)
    {
        var path = exe.ToLowerInvariant() switch
        {
            "yuanshen.exe" => @"Software\miHoYo\原神",
            "genshinimpact.exe" => @"Software\miHoYo\Genshin Impact",
            _ => throw new InvalidDataException("Unknown game")
        };
        return Registry.CurrentUser.OpenSubKey(path, write) ?? throw new FileNotFoundException();
    }

    private static byte[] Load(RegistryKey key) =>
        key.GetValue(ValueName, null, RegistryValueOptions.DoNotExpandEnvironmentNames) as byte[]
        ?? throw new InvalidDataException("No binary graphics settings");

    internal static bool Read(string exe)
    {
        using var key = Open(exe, false);
        return Inspect(Load(key)).Enabled;
    }

    internal static bool Busy()
    {
        foreach (var game in new[] { "YuanShen", "GenshinImpact" })
        {
            var processes = Process.GetProcessesByName(game);
            foreach (var process in processes) process.Dispose();
            if (processes.Length > 0) return true;
        }
        return false;
    }

    internal static void Set(string exe, bool expected, bool enabled)
    {
        using var key = Open(exe, true);
        var original = Load(key);
        var changed = Update(original, expected, enabled);
        if (Busy() || !Load(key).AsSpan().SequenceEqual(original))
            throw new IOException("Game running or settings changed");
        key.SetValue(ValueName, changed, RegistryValueKind.Binary);
        if (!Load(key).AsSpan().SequenceEqual(changed))
            throw new IOException("Settings changed during verification");
    }

    // Preserve unrelated data, numeric precision, escaping and terminating NULs byte-for-byte.
    internal static byte[] Update(byte[] data, bool expected, bool enabled)
    {
        var (current, grade, perf) = Inspect(data);
        if (current != expected) throw new IOException("Stale fog setting");
        var next = (byte[])data.Clone();
        next[grade] = enabled ? (byte)'2' : (byte)'1';
        next[perf] = enabled ? (byte)'1' : (byte)'0';
        if (Inspect(next) != (enabled, grade, perf)) throw new InvalidDataException();
        return next;
    }

    private static (bool Enabled, int Grade, int Perf) Inspect(byte[] data)
    {
        if (data.Length is 0 or > MaxSize) throw new InvalidDataException();
        int end = data.Length;
        while (end > 0 && data[end - 1] == 0) --end;
        using var json = JsonDocument.Parse(data.AsMemory(0, end));
        var grade = Locate(data, json.RootElement, "graphicsData", "customVolatileGrades", "key", "value", 1);
        var perf = Locate(data, json.RootElement, "globalPerfData", "saveItems", "entryType", "index", 0);
        if (grade.Enabled != perf.Enabled) throw new InvalidDataException("Conflicting fog values");
        return (grade.Enabled, grade.Offset, perf.Offset);
    }

    private static JsonElement Field(JsonElement obj, string name) =>
        obj.EnumerateObject().Single(p => p.NameEquals(name)).Value;

    // Only accept known compact records. Locate the exact digit inside the selected
    // encoded row of the selected field instead of replacing matching numbers globally.
    private static (bool Enabled, int Offset) Locate(byte[] data, JsonElement root, string section,
        string list, string id, string setting, int off)
    {
        var source = Field(root, section);
        using var nested = JsonDocument.Parse(source.GetString() ?? throw new InvalidDataException());
        var profile = nested.RootElement;
        if (section == "graphicsData" && Field(profile, "currentVolatielGrade").GetInt32() != -1)
            throw new InvalidDataException("Graphics preset is not custom");
        var rows = Field(profile, list);
        if (rows.GetArrayLength() > 256) throw new InvalidDataException();
        var row = rows.EnumerateArray().Single(x => Field(x, id).GetInt32() == 9);
        var n = Field(row, setting).GetInt32();
        if (n != off && n != off + 1) throw new InvalidDataException();

        var container = Encoding.UTF8.GetBytes(source.GetRawText());
        var record = JsonEncodedText.Encode(row.GetRawText(), JavaScriptEncoder.UnsafeRelaxedJsonEscaping);
        var token = Encoding.ASCII.GetBytes($"\\\"{setting}\\\":{n}");
        var offset = Unique(data, container) + Unique(container, record.EncodedUtf8Bytes)
            + Unique(record.EncodedUtf8Bytes, token) + token.Length - 1;
        return (n != off, offset);
    }

    private static int Unique(ReadOnlySpan<byte> text, ReadOnlySpan<byte> part)
    {
        int index = text.IndexOf(part);
        if (index < 0 || index != text.LastIndexOf(part)) throw new InvalidDataException("Ambiguous setting");
        return index;
    }
}
