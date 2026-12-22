using System;
using System.Windows;
using System.Windows.Threading;

namespace ControlProgram;

public partial class MainWindow : Window
{
    // 화면을 새로 고치는 간격.
    private const int RefreshIntervalMs = 500;

    // 정해진 간격마다 함수를 불러 주는 시계. 화면 스레드에서 불러 주므로 글자를 바꿔도 된다.
    private readonly DispatcherTimer refreshTimer = new DispatcherTimer();

    public MainWindow()
    {
        // MainWindow.xaml에 적은 글자와 버튼을 실제로 만든다.
        InitializeComponent();

        refreshTimer.Interval = TimeSpan.FromMilliseconds(RefreshIntervalMs);
        refreshTimer.Tick += RefreshTimer_Tick;
    }

    // "연결" 버튼을 누르면 불린다.
    private void ConnectButton_Click(object sender, RoutedEventArgs e)
    {
        if (EquipmentLink.Connect())
        {
            StatusText.Text = "연결됨";
            // 이미 연 포트를 또 열 수는 없으므로 버튼을 못 누르게 한다.
            ConnectButton.IsEnabled = false;
            refreshTimer.Start();
        }
        else
        {
            StatusText.Text = "연결 실패";
        }
    }

    // refreshTimer가 RefreshIntervalMs마다 부른다. 지금 연결 상태를 화면에 옮긴다.
    private void RefreshTimer_Tick(object? sender, EventArgs e)
    {
        if (EquipmentLink.IsConnected())
        {
            StatusText.Text = "연결됨";
        }
        else
        {
            StatusText.Text = "연결 끊김 - 다시 연결하는 중";
        }
    }
}
