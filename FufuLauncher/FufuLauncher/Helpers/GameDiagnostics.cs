// SPDX-License-Identifier: MIT
using System.Diagnostics;
using System.Diagnostics.Eventing.Reader;
using System.Globalization;

namespace FufuLauncher.Helpers;

internal readonly record struct GameIdentity(string Name, int Pid, long Creation);
internal readonly record struct Fault(string Module, uint Exception);

internal static class GameDiagnostics
{
    private static ulong? Number(object? value) => value switch
    {
        byte n => n, ushort n => n, uint n => n, ulong n => n,
        int n => unchecked((uint)n), long n when n >= 0 => (ulong)n,
        DateTime t => (ulong)t.ToUniversalTime().ToFileTimeUtc(),
        string text when text.Length <= 18 && ulong.TryParse(
            text.StartsWith("0x", StringComparison.OrdinalIgnoreCase) ? text.AsSpan(2) : text.AsSpan(),
            NumberStyles.AllowHexSpecifier, CultureInfo.InvariantCulture, out var n) => n,
        _ => null
    };

    internal static Fault? Parse(GameIdentity game, object?[] data)
    {
        // Application Error 1000 identifies the failing process in the event data,
        // independently of the Windows service that wrote the event.
        if (data.Length < 10 || game.Pid <= 0 || game.Creation <= 0 ||
            !string.Equals(game.Name, data[0] as string, StringComparison.OrdinalIgnoreCase) ||
            Number(data[8]) != (ulong)game.Pid || Number(data[9]) != (ulong)game.Creation ||
            Number(data[6]) is not ulong code || code > uint.MaxValue) return null;
        var module = Path.GetFileName(data[3] as string);
        if (string.IsNullOrWhiteSpace(module) || module.Length > 180 || module.Any(char.IsControl))
            module = "unknown";
        return new Fault(module, (uint)code);
    }

    internal static Fault? Find(GameIdentity game)
    {
        const string filter = "*[System[Provider[@Name='Application Error'] and EventID=1000 and TimeCreated[timediff(@SystemTime) <= 120000]]]";
        using var reader = new EventLogReader(new EventLogQuery("Application", PathType.LogName, filter)
            { ReverseDirection = true });
        for (var i = 0; i < 64; i++)
        {
            using var entry = reader.ReadEvent();
            if (entry == null) break;
            if (Parse(game, entry.Properties.Select(p => p.Value).ToArray()) is Fault fault) return fault;
        }
        return null;
    }

    internal static Task Watch(Process child, string executableName) => Task.Run(async () =>
    {
        using (child)
        {
            try
            {
                var id = new GameIdentity(executableName, child.Id,
                    child.StartTime.ToUniversalTime().ToFileTimeUtc());
                FocusLog.Write($"game_started pid={id.Pid} created={id.Creation:X}",
                    $"正在跟踪游戏进程 {id.Pid}。可最小化启动器。");
                await child.WaitForExitAsync().ConfigureAwait(false);
                var elapsed = Math.Max(0, (child.ExitTime.ToUniversalTime().ToFileTimeUtc() - id.Creation) / 10000);
                var code = child.ExitCode;
                FocusLog.Write($"game_exit pid={id.Pid} duration_ms={elapsed} code=0x{code:X8}",
                    $"游戏已退出，退出码 0x{code:X8}。正在检查 Windows 错误记录。");
                try
                {
                    foreach (var delay in code == 0 ? new[] { 0, 1500 } : new[] { 0, 1200, 2800, 5000 })
                    {
                        await Task.Delay(delay).ConfigureAwait(false);
                        if (Find(id) is not Fault fault) continue;
                        FocusLog.Write($"application_error event=1000 pid={id.Pid} module={fault.Module} exception=0x{fault.Exception:X8}",
                            $"Windows 记录到崩溃 · {fault.Module} · 异常代码 0x{fault.Exception:X8}");
                        return;
                    }
                }
                catch (Exception e) { FocusLog.Error("event_query", e); }
                var outcome = code == 0 ? "exit_zero" : "unknown";
                FocusLog.Write($"diagnosis pid={id.Pid} result={outcome}",
                    code == 0 ? "游戏已退出，退出码 0。未确认崩溃。" : $"退出码 0x{code:X8}，没有匹配的崩溃记录，原因未知。");
            }
            catch (Exception e)
            {
                FocusLog.Error("watch", e);
                FocusLog.Write("monitor_failed", "无法继续跟踪该进程，未能确认退出原因。");
            }
        }
    });
}
