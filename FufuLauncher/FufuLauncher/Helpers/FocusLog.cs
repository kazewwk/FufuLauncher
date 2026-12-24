// SPDX-License-Identifier: MIT
using System.Diagnostics;
using System.Text;

namespace FufuLauncher.Helpers;

internal sealed class RollingLog(string folder, long limit = RollingLog.MaxBytes)
{
    internal const long MaxBytes = 200L * 1024 * 1024;
    internal const int Count = 20;
    private readonly long _part = limit / Count;
    internal string Folder { get; } = folder;
    internal string Slot(int i) => Path.Combine(Folder, i == 0 ? "Fufu.log" : $"Fufu.{i}.log");

    public bool Write(string text)
    {
        try
        {
            if (text.Length > 2048) text = text[..2048];
            var bytes = Encoding.UTF8.GetBytes($"{DateTime.UtcNow:O} {text.Replace('\r',' ').Replace('\n',' ')}\n");
            if (bytes.Length > _part) return false;
            // Separate launcher processes can overlap during a restart.
            using var gate = new Mutex(false, @"Local\FufuLauncher.Focus.RollingLog.v1");
            try { if (!gate.WaitOne(TimeSpan.FromSeconds(1))) return false; }
            catch (AbandonedMutexException) { }
            try
            {
                var directory = Directory.CreateDirectory(Folder);
                if ((directory.Attributes & FileAttributes.ReparsePoint) != 0) return false;
                long current = 0;
                for (var i = 0; i < Count; i++)
                {
                    var file = new FileInfo(Slot(i));
                    if (file.LinkTarget != null || Directory.Exists(file.FullName)) return false;
                    if (!file.Exists) continue;
                    if ((file.Attributes & FileAttributes.ReparsePoint) != 0) return false;
                    if (file.Length > _part) file.Delete();
                    else if (i == 0) current = file.Length;
                }

                if (current + bytes.Length > _part)
                {
                    File.Delete(Slot(Count - 1));
                    for (var i = Count - 1; i > 0; --i)
                    {
                        if (File.Exists(Slot(i - 1))) File.Move(Slot(i - 1), Slot(i));
                    }
                }
                using var stream = new FileStream(Slot(0), FileMode.Append, FileAccess.Write, FileShare.Read);
                stream.Write(bytes);
                return true;
            }
            finally { gate.ReleaseMutex(); }
        }
        catch (Exception) { return false; }
    }
}

internal static class FocusLog
{
    internal static readonly RollingLog Files = new(Path.Combine(
        Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "FufuLauncher", "Logs"));
    internal static event Action<string>? StatusChanged;
    internal static string Status { get; private set; } = "游戏运行时请保持启动器打开，可最小化。";

    internal static void Write(string message, string? status = null)
    {
        if (!Files.Write(message)) status = "日志写入失败，请检查本机日志目录权限和磁盘空间。";
        if (status == null) return;
        Status = status;
        try { StatusChanged?.Invoke(status); } catch { /* A closing window cannot receive updates. */ }
    }

    // Messages and command lines can contain login tickets, file paths or account information.
    internal static void Error(string stage, Exception error)
    {
        var ex = error.GetBaseException();
        var code = ex is System.ComponentModel.Win32Exception win
            ? $" win32={win.NativeErrorCode}" : "";
        Write($"error stage={stage} type={ex.GetType().Name} hr=0x{ex.HResult:X8}{code}");
    }
}
