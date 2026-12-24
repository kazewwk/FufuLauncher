// SPDX-License-Identifier: MIT
using System.Globalization;
using System.Text;

namespace FufuLauncher.Helpers;

// Only the two frame-rate values are editable here. Preserve the rest of the INI verbatim.
internal sealed class FocusGraphics
{
    private static readonly UTF8Encoding Utf8 = new(false, true);
    private readonly string _path;
    private readonly byte[] _source;
    private readonly string[] _lines;
    private readonly int _enabledLine;
    private readonly int _fpsLine;

    internal bool Enabled { get; }
    internal int Fps { get; }
    internal bool FogOff { get; }

    internal static FocusGraphics Read(string path) => new(path);

    internal string Describe(string module)
    {
        if (!Enabled && !FogOff) return "帧率和远景雾跟随游戏设置。";
        var selections = Enabled && FogOff ? $"{Fps} FPS 和远景去雾均"
            : Enabled ? $"{Fps} FPS " : "远景去雾";
        return module switch
        {
            "missing" => $"未安装画面模块，{selections}未生效。",
            "disabled" => $"画面模块未启用，{selections}未生效。",
            _ => "画面预设已保存，启动器未验证实际帧率或远景雾效果。"
        };
    }

    private FocusGraphics(string path)
    {
        _path = path;
        var file = new FileInfo(path);
        if (!file.Exists || file.Length > 1024 * 1024 || file.Attributes.HasFlag(FileAttributes.ReparsePoint))
            throw new InvalidDataException("Invalid graphics profile.");
        _source = File.ReadAllBytes(path);
        _lines = Utf8.GetString(_source).Split('\n');
        var fields = new Dictionary<string, (int Index, string Value)>(StringComparer.OrdinalIgnoreCase);
        var sections = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        var section = "";
        for (int i = 0; i < _lines.Length; ++i)
        {
            var line = _lines[i].TrimStart('\uFEFF').Trim();
            if (line.StartsWith('[') && line.EndsWith(']'))
            {
                section = line[1..^1].Trim();
                if (!sections.Add(section)) throw new InvalidDataException("Duplicate section.");
                continue;
            }
            var pair = line.Split('=', 2, StringSplitOptions.TrimEntries);
            if (pair.Length != 2) continue;
            var key = section + "." + pair[0];
            if ((key.Equals("General.File", StringComparison.OrdinalIgnoreCase) ||
                 pair[0].Equals("Value", StringComparison.OrdinalIgnoreCase)) &&
                !fields.TryAdd(key, (i, pair[1]))) throw new InvalidDataException("Duplicate setting.");
        }

        if (!fields.TryGetValue("General.File", out var fileName) ||
            !fileName.Value.Equals("FufuLauncher.UnlockerIsland.dll", StringComparison.OrdinalIgnoreCase) ||
            !fields.TryGetValue("FpsUnlock.Value", out var unlocked) || unlocked.Value is not ("0" or "1") ||
            !fields.TryGetValue("DisableFog.Value", out var fog) || fog.Value is not ("0" or "1") ||
            !fields.TryGetValue("TargetFps.Value", out var target) ||
            !int.TryParse(target.Value, NumberStyles.None, CultureInfo.InvariantCulture, out int fps) ||
            fps is < 1 or > 1000) throw new InvalidDataException("Unexpected graphics settings.");
        _enabledLine = unlocked.Index;
        _fpsLine = target.Index;
        Enabled = unlocked.Value == "1";
        Fps = fps;
        FogOff = fog.Value == "1";
    }

    internal void Save(bool enabled, int fps)
    {
        if (fps != 120 && fps != Fps) throw new ArgumentOutOfRangeException(nameof(fps));
        var lines = (string[])_lines.Clone();
        void Set(int index, string value)
        {
            var raw = lines[index];
            var right = raw[(raw.IndexOf('=') + 1)..];
            lines[index] = raw[..(raw.Length - right.TrimStart().Length)] + value + raw[raw.TrimEnd().Length..];
        }
        Set(_enabledLine, enabled ? "1" : "0");
        Set(_fpsLine, fps.ToString(CultureInfo.InvariantCulture));
        var temp = _path + "." + Guid.NewGuid().ToString("N") + ".tmp";
        try
        {
            File.WriteAllText(temp, string.Join("\n", lines), Utf8);
            if (File.GetAttributes(_path).HasFlag(FileAttributes.ReparsePoint) ||
                !File.ReadAllBytes(_path).AsSpan().SequenceEqual(_source))
                throw new IOException("The graphics profile changed since it was read.");
            File.Replace(temp, _path, null);
        }
        finally { File.Delete(temp); }
    }
}
