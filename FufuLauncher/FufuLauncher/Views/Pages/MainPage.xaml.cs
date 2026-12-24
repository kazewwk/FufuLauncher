/*
Copyright (c) FufuLauncher Dev Team. All rights reserved.
Licensed under the MIT License.
*/
using System.ComponentModel;
using System.Diagnostics;
using CommunityToolkit.Mvvm.Messaging;
using FufuLauncher.Contracts.Services;
using FufuLauncher.Helpers;
using FufuLauncher.Messages;
using FufuLauncher.Services;
using FufuLauncher.ViewModels;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace FufuLauncher.Views;

public sealed partial class MainPage : Page
{
    public MainViewModel ViewModel { get; } = App.GetService<MainViewModel>();
    private readonly IGameLauncherService _launcher = App.GetService<IGameLauncherService>();
    private bool _ready;
    private bool _pathValid;
    private bool _choosing;

    public MainPage()
    {
        DataContext = ViewModel;
        InitializeComponent();
    }

    private async void Page_Loaded(object sender, RoutedEventArgs e)
    {
        FocusLog.StatusChanged -= ShowStatus;
        FocusLog.StatusChanged += ShowStatus;
        ViewModel.PropertyChanged -= StateChanged;
        ViewModel.PropertyChanged += StateChanged;
        LastStatus.Text = FocusLog.Status;
        RefreshButtons();
        try
        {
            var accepted = await App.GetService<ILocalSettingsService>().ReadSettingAsync("UserAgreementAccepted");
            if (accepted == null || !Convert.ToBoolean(accepted)) return;
            if (!_ready) await ViewModel.InitializeAsync();
            _ready = true;
            await RefreshPathAsync();
            ShowPreferences();
        }
        catch (Exception error)
        {
            FocusLog.Error("home", error);
            LastStatus.Text = "读取启动配置失败，请检查日志。";
        }
        finally { RefreshButtons(); }
    }

    private void Page_Unloaded(object sender, RoutedEventArgs e)
    {
        FocusLog.StatusChanged -= ShowStatus;
        ViewModel.PropertyChanged -= StateChanged;
    }

    private void ShowStatus(string message) => DispatcherQueue.TryEnqueue(() => LastStatus.Text = message);

    private void StateChanged(object? sender, PropertyChangedEventArgs e)
    {
        if (e.PropertyName is nameof(MainViewModel.IsGameLaunching) or nameof(MainViewModel.IsGameRunning)
            or nameof(MainViewModel.IsLaunchButtonEnabled)) DispatcherQueue.TryEnqueue(RefreshButtons);
    }

    private void RefreshButtons()
    {
        var idle = _ready && !_choosing && !ViewModel.IsGameLaunching && !ViewModel.IsGameRunning;
        BrowseButton.IsEnabled = idle;
        LaunchButton.IsEnabled = idle && _pathValid && ViewModel.IsLaunchButtonEnabled;
    }

    private async Task RefreshPathAsync()
    {
        var folder = _launcher.GetGamePath();
        var files = await GameExeManager.GetExeNamesAsync();
        var found = files.Where(name => !string.IsNullOrWhiteSpace(folder) && File.Exists(Path.Combine(folder, name))).ToList();
        _pathValid = found.Count == 1;
        GameFile.Text = _pathValid ? Path.Combine(folder, found[0])
            : found.Count == 0 ? "请选择原神游戏程序" : "同一目录中发现多个游戏程序，请检查安装目录";
        ToolTipService.SetToolTip(GameFile, GameFile.Text);
        Region.Text = _pathValid ? found[0].ToLowerInvariant() switch
        {
            "yuanshen.exe" => "国服", "genshinimpact.exe" => "国际服", _ => "自定义"
        } : "";
        ViewModel.UpdateLaunchButtonState();
    }

    private async void Browse_Click(object sender, RoutedEventArgs e)
    {
        _choosing = true;
        RefreshButtons();
        try
        {
            var names = await GameExeManager.GetExeNamesAsync();
            var selected = await FufuLauncher.Services.FilePickerService.PickOpenFileAsync(App.MainWindow,
                new[] { ("原神游戏程序", new[] { "*.exe" }) }, onError: message => LastStatus.Text = message);
            if (string.IsNullOrEmpty(selected)) return;
            var folder = Path.GetDirectoryName(selected);
            if (string.IsNullOrEmpty(folder) || !File.Exists(selected) ||
                !names.Contains(Path.GetFileName(selected), StringComparer.OrdinalIgnoreCase) ||
                names.Count(n => File.Exists(Path.Combine(folder, n))) != 1)
            {
                FocusLog.Write("selection_rejected", "请选择 YuanShen.exe 或 GenshinImpact.exe，并确认目录中只安装了一个客户端。");
                return;
            }
            await _launcher.SaveGamePathAsync(folder);
            var saved = await App.GetService<ILocalSettingsService>().ReadSettingAsync(GameLauncherService.GamePathKey);
            if (!string.Equals(saved as string, folder, StringComparison.OrdinalIgnoreCase))
            {
                FocusLog.Write("selection_failed", "路径未保存，请检查设置目录的写入权限。");
                return;
            }
            WeakReferenceMessenger.Default.Send(new GamePathChangedMessage(folder));
            await RefreshPathAsync();
            FocusLog.Write("selection_saved", "已保存游戏路径，下次可直接启动。");
        }
        catch (Exception error)
        {
            FocusLog.Error("select_game", error);
            LastStatus.Text = "无法保存路径，请检查日志。";
        }
        finally { _choosing = false; RefreshButtons(); }
    }

    private void ShowPreferences()
    {
        var directory = Path.Combine(AppContext.BaseDirectory, "Plugins", "FuFuPlugin");
        try
        {
            var values = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
            string section = "";
            foreach (var raw in File.ReadLines(Path.Combine(directory, "config.ini")))
            {
                var line = raw.Trim();
                if (line.StartsWith('[') && line.EndsWith(']')) section = line[1..^1].Trim();
                else if (section is "FpsUnlock" or "TargetFps" or "DisableFog")
                {
                    var pair = line.Split('=', 2, StringSplitOptions.TrimEntries);
                    if (pair.Length == 2 && pair[0] == "Value") values.Add(section, pair[1]);
                }
            }
            if (values["FpsUnlock"] is not ("1" or "0") || values["DisableFog"] is not ("1" or "0") ||
                !int.TryParse(values["TargetFps"], out var fps) || fps is < 1 or > 1000) throw new InvalidDataException();
            Target.Text = values["FpsUnlock"] == "1" ? $"{fps} FPS" : "未指定";
            Fog.Text = values["DisableFog"] == "1" ? "已选" : "未选";
            GraphicsNote.Text = File.Exists(Path.Combine(directory, "FufuLauncher.UnlockerIsland.dll"))
                ? "以上为原版配置值，游戏内实际帧率和雾效尚未验证。"
                : "未找到原版画面模块。仅有配置无法解锁帧率或去除环境雾。";
        }
        catch (Exception ex)
        {
            Target.Text = Fog.Text = "不可用";
            GraphicsNote.Text = "未能读取原版画面配置。";
            FocusLog.Error("read_graphics", ex);
        }
    }

    private void OpenLogs_Click(object sender, RoutedEventArgs e)
    {
        try
        {
            Directory.CreateDirectory(FocusLog.Files.Folder);
            Process.Start(new ProcessStartInfo(FocusLog.Files.Folder) { UseShellExecute = true })?.Dispose();
        }
        catch (Exception error)
        {
            FocusLog.Error("open_logs", error);
            LastStatus.Text = "无法打开日志，请检查 %LOCALAPPDATA%\\FufuLauncher\\Logs。";
        }
    }
}
