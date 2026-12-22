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

    // 화면에 마지막으로 반영한 연결 횟수.
    private int shownConnectionCount = 0;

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
            // 이미 연 포트를 또 열 수는 없으므로 버튼을 못 누르게 한다.
            ConnectButton.IsEnabled = false;
            ShowConnectionState();
            refreshTimer.Start();
        }
        else
        {
            StatusText.Text = "연결 실패";
        }
    }

    private void GreenOnButton_Click(object sender, RoutedEventArgs e)
    {
        if (SendAndShowResult("GREEN ON") == CommandResult.Ok)
        {
            GreenStateText.Text = "초록 램프: 켜짐";
        }
    }

    private void GreenOffButton_Click(object sender, RoutedEventArgs e)
    {
        if (SendAndShowResult("GREEN OFF") == CommandResult.Ok)
        {
            GreenStateText.Text = "초록 램프: 꺼짐";
        }
    }

    // 명령을 보내고 결과를 화면에 적은 뒤, 그 결과를 돌려준다.
    private CommandResult SendAndShowResult(string command)
    {
        CommandResult result = EquipmentLink.Send(command);
        // 보내는 사이에 다시 연결됐을 수 있다. 먼저 반영해야 뒤에서 켜짐을 꺼짐으로 덮어쓰지 않는다.
        ShowConnectionState();
        ResultText.Text = command + " → " + result;
        return result;
    }

    // refreshTimer가 RefreshIntervalMs마다 부른다.
    private void RefreshTimer_Tick(object? sender, EventArgs e)
    {
        ShowConnectionState();
    }

    // 지금 연결 상태를 화면에 옮긴다.
    private void ShowConnectionState()
    {
        bool isConnected = EquipmentLink.IsConnected();
        LampPanel.IsEnabled = isConnected;
        if (!isConnected)
        {
            StatusText.Text = "연결 끊김 - 다시 연결하는 중";
            // 끊긴 동안에는 장비를 볼 수 없으므로 켜짐이나 꺼짐이라고 적지 않는다.
            GreenStateText.Text = "초록 램프: 알 수 없음";
            ResultText.Text = "";
            return;
        }

        StatusText.Text = "연결됨";
        int connectionCount = EquipmentLink.ConnectionCount();
        if (connectionCount != shownConnectionCount)
        {
            // 연결할 때마다 Uno가 다시 시작하고, 시작하면 램프는 꺼져 있다.
            GreenStateText.Text = "초록 램프: 꺼짐";
            ResultText.Text = "";
            shownConnectionCount = connectionCount;
        }
    }
}
