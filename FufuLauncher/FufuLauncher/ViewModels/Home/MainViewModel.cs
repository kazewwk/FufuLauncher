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

        private readonly ILocalSettingsService _localSettingsService;
        private readonly IGameLauncherService _gameLauncherService;
        private readonly INotificationService _notificationService;
        private readonly DispatcherQueue _dispatcherQueue;

        #endregion

        #region 构造函数与消息订阅

        public MainViewModel(
            ILocalSettingsService localSettingsService,
            IGameLauncherService gameLauncherService,
            INotificationService notificationService)
        {
            _localSettingsService = localSettingsService;
            _gameLauncherService = gameLauncherService;
            _notificationService = notificationService;
            _dispatcherQueue = App.MainWindow.DispatcherQueue;

            HomeGameCommand = new AsyncRelayCommand(LaunchGameAsync);
            LaunchGameCommand = HomeGameCommand;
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

        public void Cleanup()
        {
            try
            {
                _gameMonitoringCts?.Cancel();
                _gameMonitoringCts?.Dispose();
            }
            catch
            {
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