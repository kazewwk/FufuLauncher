// SPDX-License-Identifier: MIT
using System.Runtime.InteropServices.WindowsRuntime;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Media.Imaging;
using Windows.Graphics;
using Windows.Graphics.Imaging;
using Windows.Storage.Streams;

namespace FufuLauncher.Preview
{
    public partial class App : Application
    {
        private Window? _window;
        public App()
        {
            UnhandledException += (_, e) => Fail(e.Exception);
            InitializeComponent();
        }

        private static void Fail(Exception error)
        {
            File.WriteAllText("render-error.txt", error.ToString());
            Environment.Exit(1);
        }

        protected override async void OnLaunched(LaunchActivatedEventArgs args)
        {
            try
            {
                var home = new Views.MainPage();
                _window = new Window { Content = home };
                _window.Activate();
                _window.AppWindow.ResizeClient(new SizeInt32(1360, 768));
                await Task.Delay(2400);
                await Capture(home, "Focus-120.png");
                _window.AppWindow.ResizeClient(new SizeInt32(700, 600));
                await Task.Delay(900);
                await Capture(home, "Focus-compact.png");
                Environment.Exit(0);
            }
            catch (Exception e) { Fail(e); }
        }

        private static async Task Capture(UIElement root, string path)
        {
            var image = new RenderTargetBitmap();
            await image.RenderAsync(root);
            var pixels = (await image.GetPixelsAsync()).ToArray();
            if (image.PixelWidth < 300 || image.PixelHeight < 300 || pixels.All(b => b == 0))
                throw new InvalidDataException("Empty WinUI render");
            using var stream = new InMemoryRandomAccessStream();
            var encoder = await BitmapEncoder.CreateAsync(BitmapEncoder.PngEncoderId, stream);
            encoder.SetPixelData(BitmapPixelFormat.Bgra8, BitmapAlphaMode.Premultiplied,
                (uint)image.PixelWidth, (uint)image.PixelHeight, 96, 96, pixels);
            await encoder.FlushAsync();
            stream.Seek(0);
            using var file = File.Create(path);
            await stream.AsStreamForRead().CopyToAsync(file);
        }
    }
}

namespace FufuLauncher.Views
{
    // Compile the production XAML against sample data without launching the game or reading user settings.
    public sealed partial class MainPage : Page
    {
        public MainPage() => InitializeComponent();

        private void Page_Loaded(object sender, RoutedEventArgs e)
        {
            GameFile.Text = @"C:\Games\Genshin Impact Game";
            Executable.Text = @"\YuanShen.exe";
            Region.Text = "国服";
            Target.SelectedIndex = 1;
            Target.IsEnabled = true;
            TargetState.Text = "仅保存";
            Fog.Text = "已关闭";
            FogButton.Content = "开启";
            FogButton.IsEnabled = true;
            GraphicsNote.Text = "未安装画面模块，120 FPS 和远景去雾均未生效。";
            LaunchButton.IsEnabled = true;
            ActionText.Text = "启动游戏";
            LastStatus.Text = "游戏运行时请保持启动器打开，可最小化。";
        }

        private void Page_Unloaded(object sender, RoutedEventArgs e) { }
        private void Browse_Click(object sender, RoutedEventArgs e) { }
        private void Launch_Click(object sender, RoutedEventArgs e) { }
        private void Fog_Click(object sender, RoutedEventArgs e) { }
        private void OpenLogs_Click(object sender, RoutedEventArgs e) { }
        private void Target_SelectionChanged(object sender, SelectionChangedEventArgs e) { }
    }
}
