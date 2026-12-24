/*
Copyright (c) FufuLauncher Dev Team. All rights reserved.
Licensed under the MIT License.
*/

using System.ComponentModel;
using System.Diagnostics;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using CommunityToolkit.Mvvm.Messaging;
using FufuLauncher.Contracts.Services;
using FufuLauncher.Helpers;
using FufuLauncher.Messages;
using FufuLauncher.Models;
using FufuLauncher.Views;
using Microsoft.UI.Xaml;

namespace FufuLauncher.ViewModels;

public partial class MainViewModel
{
    #region 游戏启动与进程监控

    [ObservableProperty] private bool _isGameNotLaunching;

    [ObservableProperty] private string _launchButtonText = "LaunchBtn_SelectPath".GetLocalized();
    [ObservableProperty] private bool _isLaunchButtonEnabled = true;
    [ObservableProperty] private bool _isGameLaunching;

    [ObservableProperty] private bool _isGameRunning;
    private const string UpdateGameGlyph = "\uE896";

    [ObservableProperty]
    [NotifyPropertyChangedFor(nameof(LaunchButtonIconSize))]
    private string _launchButtonIcon = "\uE768";

    public double LaunchButtonIconSize => LaunchButtonIcon == UpdateGameGlyph ? 18 : 20;

    private List<string> _cachedProcessNames;

    private CancellationTokenSource _gameMonitoringCts;
    private bool _cachedGameRunning;
    private DateTimeOffset _lastGameProcessCheck = DateTimeOffset.MinValue;

    private CancellationTokenSource _launchCts;
    private DateTime _lastLaunchButtonPressTime = DateTime.MinValue;
    private static readonly TimeSpan LaunchButtonCooldown = TimeSpan.FromSeconds(1);

    partial void OnIsGameLaunchingChanged(bool value) => IsGameNotLaunching = !value;

    public IAsyncRelayCommand LaunchGameCommand
    {
        get;
    }

    public IAsyncRelayCommand HomeGameCommand { get; }

    private async Task<List<string>> GetTargetProcessNamesAsync()
    {
        if (_cachedProcessNames == null)
        {
            var exeNames = await FufuLauncher.Helpers.GameExeManager.GetExeNamesAsync();
            _cachedProcessNames = exeNames.Select(System.IO.Path.GetFileNameWithoutExtension).ToList();
        }

        return _cachedProcessNames;
    }

    public void UpdateLaunchButtonState()
    {
        var savedPath = _gameLauncherService.GetGamePath();

        var hasPath = !string.IsNullOrEmpty(savedPath) &&
                      Directory.Exists(savedPath.Trim('"').Trim());

        if (IsGameRunning)
        {
            LaunchButtonText = "游戏运行中";
            LaunchButtonIcon = "\uE711";
        }
        else
        {
            LaunchButtonText = (hasPath ? "LaunchBtn_StartGame" : "LaunchBtn_SelectPath").GetLocalized();
            LaunchButtonIcon = "\uE768";
        }

        OnPropertyChanged(nameof(LaunchButtonText));
        OnPropertyChanged(nameof(LaunchButtonIcon));

        IsLaunchButtonEnabled = true;
    }

    private async Task LaunchGameAsync()
    {
        var now = DateTime.UtcNow;
        if (now - _lastLaunchButtonPressTime <= LaunchButtonCooldown)
        {
            return;
        }

        _lastLaunchButtonPressTime = now;

        if (IsGameLaunching)
        {
            return;
        }

        await ForceRefreshGameStateAsync();

        if (IsGameRunning)
        {
            FocusLog.Write("start_rejected reason=already_running", "原神已在运行。");
            return;
        }
        if (!_gameLauncherService.IsGamePathSelected())
        {
            FocusLog.Write("start_rejected reason=invalid_path", "游戏路径失效，请重新选择游戏程序。");
            return;
        }

        IsGameLaunching = true;
        LaunchButtonText = "LaunchBtn_Launching".GetLocalized();
        OnPropertyChanged(nameof(LaunchButtonText));
        _launchCts = new CancellationTokenSource();

        try
        {
            var result = await _gameLauncherService.LaunchGameAsync(_launchCts.Token);

            if (!result.Success && !result.Cancelled)
                FocusLog.Write("launch_unsuccessful", "启动未成功，请查看提示和本机日志。");
            if (result.Cancelled)
            {
                _notificationService.Show("LaunchCancelled_Title".GetLocalized(), "LaunchCancelled_Msg".GetLocalized(),
                    NotificationType.Information, 3000);
                return;
            }

            if (result.Success)
            {
                await ForceRefreshGameStateAsync();
                // Stay alive to record the eventual game exit.
            }
            else if (result.PluginDllConflicts.Count > 0)
            {
                if (!await PluginDllConflictDialog.ShowAsync(result.PluginDllConflicts))
                {
                    _notificationService.Show("LaunchErr_LaunchFailed".GetLocalized(), result.ErrorMessage,
                        NotificationType.Error, 0);
                }
            }
            else
            {
                _notificationService.Show("LaunchErr_LaunchFailed".GetLocalized(), result.ErrorMessage,
                    NotificationType.Error, 0);
            }
        }
        finally
        {
            _launchCts.Dispose();
            IsGameLaunching = false;
            IsLaunchButtonEnabled = true;
            await ForceRefreshGameStateAsync();
            UpdateLaunchButtonState();
        }
    }

    private async Task ForceRefreshGameStateAsync()
    {
        bool actualState = await CheckGameProcessRunningAsync(forceRefresh: true);
        if (actualState != IsGameRunning)
        {
            await SetGameRunningStateAsync(actualState);
        }
    }

    private async Task<bool> CheckGameProcessRunningAsync(bool forceRefresh = false)
    {
        var now = DateTimeOffset.UtcNow;
        var currentInterval = TimeSpan.FromSeconds(1);

        if (!forceRefresh && now - _lastGameProcessCheck < currentInterval)
        {
            return _cachedGameRunning;
        }

        try
        {
            var processNames = await GetTargetProcessNamesAsync();
            _cachedGameRunning = processNames.Any(HasRunningProcess);
        }
        catch
        {
            _cachedGameRunning = false;
        }

        _lastGameProcessCheck = now;
        return _cachedGameRunning;
    }

    private static bool HasRunningProcess(string processName) =>
        GameProcessHelper.HasRunningProcess(processName);

    private async Task SetGameRunningStateAsync(bool isRunning, string temporaryText = null)
    {
        bool stateChanged = IsGameRunning != isRunning;

        await UpdateUI(() =>
        {
            IsGameRunning = isRunning;
            LaunchButtonIcon = isRunning ? "\uE711" : "\uE768";

            if (temporaryText != null)
            {
                LaunchButtonText = temporaryText;
            }
            else
            {
                UpdateLaunchButtonState();
            }

            OnPropertyChanged(nameof(LaunchButtonText));
            OnPropertyChanged(nameof(LaunchButtonIcon));
            OnPropertyChanged(nameof(IsGameRunning));
        });

        if (stateChanged)
        {
            WeakReferenceMessenger.Default.Send(new GameRunningStateChangedMessage(isRunning));
        }
    }

    private async Task StartGameMonitoringLoopAsync(CancellationToken token)
    {
        while (!token.IsCancellationRequested)
        {
            try
            {
                bool currentState = await CheckGameProcessRunningAsync();

                if (currentState != IsGameRunning)
                {
                    await SetGameRunningStateAsync(currentState);
                }

            }
            catch (Exception ex)
            {
                DebugLog.Info("MainViewModel.Game", $"Process monitor error: {ex.Message}");
            }

            await Task.Delay(1000, token);
        }
    }

    #endregion
}