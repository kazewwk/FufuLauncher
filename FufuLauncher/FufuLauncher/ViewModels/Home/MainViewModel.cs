/*
Copyright (c) FufuLauncher Dev Team. All rights reserved.
Licensed under the MIT License.
*/

using System.Diagnostics;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using CommunityToolkit.Mvvm.Messaging;
using FufuLauncher.Activation;
using FufuLauncher.Contracts.Services;
using FufuLauncher.Messages;
using FufuLauncher.Models;
using FufuLauncher.Services;
using FufuLauncher.Services.Background;
using FufuLauncher.Services.MiHoYo.DailyNote;
using Microsoft.UI.Dispatching;
using FufuLauncher.Helpers;

namespace FufuLauncher.ViewModels
{
    public partial class MainViewModel : ObservableRecipient
    {
        #region 服务字段

        private readonly IHoyoverseContentService _contentService;
        private readonly IBackgroundRenderer _backgroundRenderer;
        private readonly IDevBuildDetectionService _devBuildDetectionService;
        private readonly ILocalSettingsService _localSettingsService;
        private readonly IHoyoverseCheckinService _checkinService;
        private readonly IUnifiedCheckinService _unifiedCheckinService;
        private readonly IGameLauncherService _gameLauncherService;
        private readonly INotificationService _notificationService;
        private readonly DailyNoteCardService _dailyNoteCardService;
        private readonly GameSessionService _gameSessionService;
        private readonly DispatcherQueue _dispatcherQueue;

        #endregion

        #region 构造函数与消息订阅

        public MainViewModel(
            IHoyoverseBackgroundService backgroundService,
            IHoyoverseContentService contentService,
            IBackgroundRenderer backgroundRenderer,
            IDevBuildDetectionService devBuildDetectionService,
            ILocalSettingsService localSettingsService,
            IHoyoverseCheckinService checkinService,
            IUnifiedCheckinService unifiedCheckinService,
            IGameLauncherService gameLauncherService,
            ILauncherService launcherService,
            INavigationService navigationService,
            INotificationService notificationService,
            DailyNoteCardService dailyNoteCardService,
            GameSessionService gameSessionService)
        {
            _contentService = contentService;
            _backgroundRenderer = backgroundRenderer;
            _devBuildDetectionService = devBuildDetectionService;
            _localSettingsService = localSettingsService;
            _checkinService = checkinService;
            _unifiedCheckinService = unifiedCheckinService;
            _gameLauncherService = gameLauncherService;
            _notificationService = notificationService;
            _dailyNoteCardService = dailyNoteCardService;
            _gameSessionService = gameSessionService;
            _dispatcherQueue = App.MainWindow.DispatcherQueue;

            _bannerTimer = _dispatcherQueue.CreateTimer();
            _bannerTimer.Interval = TimeSpan.FromSeconds(5);
            _bannerTimer.Tick += (s, e) => RotateBanner();

            LoadBackgroundCommand = new AsyncRelayCommand(LoadBackgroundAsync);
            TogglePanelCommand = new RelayCommand(() => IsPanelExpanded = !IsPanelExpanded);
            ToggleInfoCardCommand = new RelayCommand(ToggleInfoCard);
            ToggleBackgroundTypeCommand = new RelayCommand(ToggleBackgroundType);
            ExecuteCheckinCommand = new AsyncRelayCommand(ExecuteCheckinAsync);
            LaunchGameCommand =
                new AsyncRelayCommand(() => LaunchGameAsync(false), AsyncRelayCommandOptions.AllowConcurrentExecutions);
            HomeGameCommand =
                new AsyncRelayCommand(() => LaunchGameAsync(true), AsyncRelayCommandOptions.AllowConcurrentExecutions);
            OpenScreenshotFolderCommand = new AsyncRelayCommand(OpenScreenshotFolderAsync);
            SelectSpecificBackgroundCommand = new AsyncRelayCommand<BackgroundUrlInfo>(SelectSpecificBackgroundAsync);

            OpenPresetManagerCommand = new AsyncRelayCommand(OpenPresetManagerAsync);
            QuickSwitchPresetCommand = new RelayCommand<PresetModel>(QuickSwitchPreset);
            SelectInjectionModuleCommand = new RelayCommand<InjectionModuleInfo>(SelectInjectionModule);

            InitializeInjectionModules();

            WeakReferenceMessenger.Default.Register<GamePathChangedMessage>(this, (r, m) =>
            {
                _dispatcherQueue?.TryEnqueue(() =>
                {
                    UpdateLaunchButtonState();
                });
            });

            _gameMonitoringCts = new CancellationTokenSource();
            _ = StartGameMonitoringLoopAsync(_gameMonitoringCts.Token);

            WeakReferenceMessenger.Default.Register<PanelOpacityChangedMessage>(this, (r, m) =>
            {
                _dispatcherQueue.TryEnqueue(() =>
                {
                    _panelOpacityValue = m.Value;
                    UpdatePanelBackgroundBrush();
                });
            });
        }

        #endregion

        #region 生命周期

        public async Task InitializeAsync()
        {
            var getInjectionTask = _gameLauncherService.GetUseInjectionAsync();

            UseInjection = await getInjectionTask;
            await LoadInjectionModuleAsync();

            await ForceRefreshGameStateAsync();
            UpdateLaunchButtonState();
        }

        public Task OnPageReturnedAsync() => ForceRefreshGameStateAsync();

        private async Task RefreshSettingsAsync()
        {
            _cachedProcessNames = null;
            var isInternationalObj = await _localSettingsService.ReadSettingAsync("IsInternationalAccount");
            _isInternationalAccount = isInternationalObj != null && isInternationalObj.ToString().ToLower() == "true";
            DebugLog.Info("MainViewModel", $"[MainViewModel] Config refresh: {_isInternationalAccount}");
        }

        public void Cleanup()
        {
            _bannerTimer?.Stop();
            try
            {
                _gameMonitoringCts?.Cancel();
                _gameMonitoringCts?.Dispose();
            }
            catch
            {
            }

            if (BackgroundVideoPlayer != null)
            {
                try
                {
                    BackgroundVideoPlayer.Pause();
                    BackgroundVideoPlayer = null;
                }
                catch
                {
                }
            }

            WeakReferenceMessenger.Default.UnregisterAll(this);
        }

        #endregion

        #region UI 线程调度

        private Task UpdateUI(Action uiAction)
        {
            if (_dispatcherQueue == null)
            {
                uiAction();
                return Task.CompletedTask;
            }

            return _dispatcherQueue.EnqueueAsync(() => uiAction());
        }

        #endregion
    }
}