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
    private FocusGraphics? _graphics;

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
            or nameof(MainViewModel.IsLaunchButtonEnabled) or nameof(MainViewModel.LaunchButtonText))
            DispatcherQueue.TryEnqueue(RefreshButtons);
    }

    private void RefreshButtons()
    {
        var idle = _ready && !_choosing && !ViewModel.IsGameLaunching && !ViewModel.IsGameRunning;
        BrowseButton.IsEnabled = idle;
        Target.IsEnabled = idle && _graphics != null;
        LaunchButton.IsEnabled = idle && (!_pathValid || ViewModel.IsLaunchButtonEnabled);
        ActionText.Text = _choosing ? "选择路径中" : ViewModel.IsGameRunning ? "游戏运行中"
            : ViewModel.IsGameLaunching ? "启动中" : !_pathValid ? "选择游戏" : ViewModel.LaunchButtonText;
        ActionIcon.Glyph = _pathValid ? "\uE768" : "\uE8E5";
    }

    private void Launch_Click(object sender, RoutedEventArgs e)
    {
        if (!_pathValid) { Browse_Click(sender, e); return; }
        if (ViewModel.HomeGameCommand.CanExecute(null)) ViewModel.HomeGameCommand.Execute(null);
    }

    private async Task RefreshPathAsync()
    {
        var folder = _launcher.GetGamePath();
        var files = await GameExeManager.GetExeNamesAsync();
        var found = files.Where(name => !string.IsNullOrWhiteSpace(folder) && File.Exists(Path.Combine(folder, name))).ToList();
        _pathValid = found.Count == 1;
        GameFile.Text = _pathValid ? folder.TrimEnd('\\', '/')
            : found.Count == 0 ? "请选择原神游戏程序" : "同一目录中发现多个游戏程序，请检查安装目录";
        Executable.Text = _pathValid ? "\\" + found[0] : "";
        ToolTipService.SetToolTip(PathInfo, GameFile.Text + Executable.Text);
        Microsoft.UI.Xaml.Automation.AutomationProperties.SetName(PathInfo, GameFile.Text + Executable.Text);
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
        // Changing the selection while loading must never write the user's settings.
        _graphics = null;
        try
        {
            var profile = FocusGraphics.Read(Path.Combine(LightweightPluginService.MainPluginDir, "config.ini"));
            SavedTarget.Content = $"{profile.Fps} FPS（已有）";
            SavedTarget.Visibility = profile.Fps == 120 ? Visibility.Collapsed : Visibility.Visible;
            Target.SelectedIndex = !profile.Enabled ? 0 : profile.Fps == 120 ? 1 : 2;
            Fog.Text = profile.FogOff ? "已选择" : "未选择";
            GraphicsNote.Text = !File.Exists(LightweightPluginService.MainPluginDllPath)
                ? "未检测到画面模块。目标帧率可以保存，游戏仍按自身设置运行。"
                : !ViewModel.UseInjection || App.GetService<LightweightPluginService>().IsLightweightMode
                    ? "原版画面模块未启用。这里的选择仅保存到配置文件。"
                    : "选择后自动保存。实际帧率取决于画面模块、游戏版本和设备性能。";
            _graphics = profile;
        }
        catch (Exception ex)
        {
            Target.SelectedIndex = -1;
            Fog.Text = "不可用";
            GraphicsNote.Text = "未能读取原版画面配置。";
            FocusLog.Error("read_graphics", ex);
        }
        RefreshButtons();
    }

    private void Target_SelectionChanged(object sender, SelectionChangedEventArgs e)
    {
        if (_graphics is not { } current || !Target.IsEnabled || Target.SelectedIndex < 0) return;
        var selected = Target.SelectedIndex;
        var enabled = selected != 0;
        var fps = selected == 1 ? 120 : current.Fps;
        if (enabled == current.Enabled && fps == current.Fps) return;
        try
        {
            current.Save(enabled, fps);
            FocusLog.Write($"fps_saved enabled={enabled} target={fps}",
                enabled ? $"已保存目标帧率 {fps} FPS。" : "已保存，帧率跟随游戏设置。");
        }
        catch (Exception error)
        {
            FocusLog.Error("save_fps", error);
            LastStatus.Text = "保存失败，已重新读取配置。请检查文件是否被修改或设为只读。";
        }
        ShowPreferences();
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
