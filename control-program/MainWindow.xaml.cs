using System;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls.Primitives;
using System.Windows.Threading;

namespace ControlProgram;

public partial class MainWindow : Window
{
    // 화면을 새로 고치는 간격.
    private const int RefreshIntervalMs = 500;
    // 목표 온도로 넣을 수 있는 범위(섭씨). 펌웨어의 범위와 같아야 한다.
    private const int MinSetpoint = 20;
    private const int MaxSetpoint = 60;

    // 정해진 간격마다 함수를 불러 주는 시계. 화면 스레드에서 불러 주므로 글자를 바꿔도 된다.
    private readonly DispatcherTimer refreshTimer = new DispatcherTimer();

    // 최근 온도를 그리는 그래프.
    private readonly TemperatureGraph temperatureGraph;

    // 화면에 마지막으로 반영한 연결 횟수.
    private int shownConnectionCount = 0;
    // 화면에 마지막으로 반영한 연결 상태. 끊긴 순간에만 한 번 기록하려고 기억한다.
    private bool wasConnected = false;
    // 명령을 보내고 대답을 기다리는 중인지. 그동안 누른 스위치는 무시한다.
    private bool isSending = false;
    // 정지하는 중인지. 정지 버튼이 두 번 눌리지 않게 한다.
    private bool isStopping = false;
    // 알람 때문에 히터를 끄는 명령을 보내는 중인지.
    private bool isSendingAlarmOutputs = false;
    // 대기를 나타내는 노란 램프를 켜야 하는지. 새로 연결되면 장비의 램프가 모두 꺼져 있다.
    private bool needsIdleLamp = false;

    public MainWindow()
    {
        // MainWindow.xaml에 적은 글자와 버튼을 실제로 만든다.
        InitializeComponent();
        temperatureGraph = new TemperatureGraph(GraphPlot);

        refreshTimer.Interval = TimeSpan.FromMilliseconds(RefreshIntervalMs);
        refreshTimer.Tick += RefreshTimer_Tick;
    }

    // 기록 목록의 맨 위에 지금 시각과 함께 한 줄을 넣는다.
    private void AddLog(string text)
    {
        LogList.Items.Insert(0, DateTime.Now.ToString("HH:mm:ss") + "  " + text);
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

    // 모든 부품 스위치가 함께 쓴다. sender가 눌린 스위치이고, Tag에 부품 이름("GREEN" 등)이 적혀 있다.
    private async void PartSwitch_Click(object sender, RoutedEventArgs e)
    {
        ToggleButton partSwitch = (ToggleButton)sender;
        // 누르면 스위치가 먼저 바뀐다. 바뀐 값이 사용자가 원하는 상태다.
        bool turnOn = partSwitch.IsChecked == true;
        // 장비가 받아들이기 전에는 켜졌다고 보여 주지 않으려고 원래대로 되돌려 둔다.
        partSwitch.IsChecked = !turnOn;
        if (isSending)
        {
            return;
        }

        string command = partSwitch.Tag + (turnOn ? " ON" : " OFF");
        CommandResult result = await SendAndShowResult(command);
        if (result == CommandResult.Ok)
        {
            ShowPartState(partSwitch, turnOn);
            ShowHeater();
            AddLog("수동: " + PartName(partSwitch) + (turnOn ? " 켜짐" : " 꺼짐"));
        }
        else
        {
            AddLog("수동: " + PartName(partSwitch) + (turnOn ? " 켜기 실패" : " 끄기 실패"));
        }
    }

    // 기록에 적을 부품 이름. 스위치의 Tag에는 명령에 쓰는 영어 이름이 있어서 한국어로 바꾼다.
    private string PartName(ToggleButton partSwitch)
    {
        switch (partSwitch.Tag)
        {
            case "GREEN": return "초록 램프";
            case "YELLOW": return "노랑 램프";
            case "RED": return "빨강 램프";
            case "BUZZER": return "부저";
            case "HEATER": return "히터";
            case "FAN": return "팬";
            case "AUTO": return "자동 온도 조절";
            default: return "알 수 없는 부품";
        }
    }

    private async void StartButton_Click(object sender, RoutedEventArgs e)
    {
        if (isSending)
        {
            return;
        }

        Recipe? recipe = Recipe.FromText(RecipeTemperatureInput.Text, RecipeSecondsInput.Text);
        if (recipe == null)
        {
            ResultText.Text = "공정 온도는 " + Recipe.MinTemperature + "~" + Recipe.MaxTemperature
                + ", 유지 시간은 " + Recipe.MinHoldSeconds + "~" + Recipe.MaxHoldSeconds + " 사이의 숫자로 적어 주세요";
            return;
        }

        isSending = true;
        ResultText.Text = "시작하는 중...";
        string? failure = await Task.Run(() => Machine.Start(recipe));
        isSending = false;
        ShowMachineResult(failure, "공정을 시작했습니다 (" + recipe.Temperature + " °C, " + recipe.HoldSeconds + "초)");
    }

    private async void StopButton_Click(object sender, RoutedEventArgs e)
    {
        await StopMachine("정지했습니다");
    }

    // 운전을 멈추고 결과를 적는다. 정지 버튼을 눌렀을 때와 공정이 끝났을 때 함께 쓴다.
    private async Task StopMachine(string successText)
    {
        // 정지는 다른 명령을 보내는 중이어도 무시하지 않는다. 그 명령이 끝나면 바로 이어서 나간다.
        isStopping = true;
        StopButton.IsEnabled = false;
        ResultText.Text = "정지하는 중...";
        string? failure = await Task.Run(() => Machine.Stop());
        isStopping = false;
        ShowMachineResult(failure, successText);
    }

    private async void AlarmButton_Click(object sender, RoutedEventArgs e)
    {
        if (isSending)
        {
            return;
        }

        isSending = true;
        ResultText.Text = "대기로 돌아가는 중...";
        string? failure = await Task.Run(() => Machine.AcknowledgeAlarm());
        isSending = false;
        if (failure == null)
        {
            ShowPartState(RedSwitch, false);
            // 노란 램프는 AcknowledgeAlarm이 이미 켰다.
            needsIdleLamp = false;
        }
        ShowMachineResult(failure, "알람을 확인했습니다");
    }

    // 이상이 있는지 보고, 있으면 히터를 끈다. 0.5초마다 불린다.
    private async Task WatchForAlarm()
    {
        // 정지하는 중에는 이미 히터를 끄고 있다.
        if (!isStopping && Machine.CheckForAlarm())
        {
            ShowMachineState();
            ResultText.Text = "";
            AddLog("알람: " + Machine.AlarmReason);
        }

        if (Machine.NeedsAlarmOutputs && !isSendingAlarmOutputs && EquipmentLink.IsConnected())
        {
            isSendingAlarmOutputs = true;
            // 실패하면 NeedsAlarmOutputs가 그대로라서 다음 번에 다시 보낸다.
            bool isOff = await Task.Run(() => Machine.SendAlarmOutputs());
            isSendingAlarmOutputs = false;
            if (isOff)
            {
                ShowConnectionState();
                ShowPartState(AutoSwitch, false);
                ShowPartState(GreenSwitch, false);
                ShowPartState(YellowSwitch, false);
                ShowPartState(RedSwitch, true);
                ShowHeater();
            }
        }
    }

    // 시작, 정지, 알람 확인이 끝난 뒤 화면을 맞춘다. failure가 null이면 성공이다.
    private void ShowMachineResult(string? failure, string successText)
    {
        ShowConnectionState();
        ShowHeater();
        if (failure != null)
        {
            ResultText.Text = failure;
            return;
        }

        bool isRunning = Machine.State == MachineState.Running;
        ShowPartState(GreenSwitch, isRunning);
        ShowPartState(YellowSwitch, !isRunning);
        ShowPartState(AutoSwitch, isRunning);
        ShowMachineState();
        ResultText.Text = successText;
        AddLog(successText);
    }

    // 장비 상태를 적고, 그 상태에서 할 수 있는 것만 누를 수 있게 한다.
    private void ShowMachineState()
    {
        bool isConnected = EquipmentLink.IsConnected();
        bool isIdle = Machine.State == MachineState.Idle;
        bool isRunning = Machine.State == MachineState.Running;
        bool isAlarm = Machine.State == MachineState.Alarm;
        if (isAlarm)
        {
            // 끊겨 있어도 알람은 계속 보여 준다.
            MachineStateText.Text = "상태 알람";
        }
        else if (!isConnected)
        {
            MachineStateText.Text = "상태 알 수 없음";
        }
        else
        {
            MachineStateText.Text = isRunning ? "상태 운전" : "상태 대기";
        }
        StartButton.IsEnabled = isConnected && isIdle;
        StopButton.IsEnabled = isConnected && isRunning && !isStopping;
        OutputPanel.IsEnabled = isConnected && isIdle;
        // 공정 중에는 레시피와 목표 온도를 바꿀 수 없다.
        RecipePanel.IsEnabled = !isRunning;
        SetpointPanel.IsEnabled = isConnected && !isRunning;
        ProcessText.Visibility = isRunning ? Visibility.Visible : Visibility.Collapsed;
        if (Machine.Step == ProcessStep.Heating)
        {
            ProcessText.Text = "데우는 중 (" + Machine.CurrentRecipe?.Temperature + " °C까지)";
        }
        else
        {
            ProcessText.Text = "유지 중 (남은 시간 " + Machine.RemainingHoldSeconds() + "초)";
        }
        AlarmPanel.Visibility = isAlarm ? Visibility.Visible : Visibility.Collapsed;
        AlarmText.Text = Machine.AlarmReason;
        // 히터를 끄기 전에는 확인할 수 없다.
        AlarmButton.IsEnabled = isConnected && !Machine.NeedsAlarmOutputs;
    }

    // "적용" 버튼을 누르면 불린다. 적힌 값을 확인하고 목표 온도로 보낸다.
    private async void SetpointButton_Click(object sender, RoutedEventArgs e)
    {
        if (isSending)
        {
            return;
        }

        // TryParse: 글자를 숫자로 바꿔 setpoint에 담는다. 숫자가 아니면 false를 돌려준다.
        bool isNumber = int.TryParse(SetpointInput.Text, out int setpoint);
        if (!isNumber || setpoint < MinSetpoint || setpoint > MaxSetpoint)
        {
            ResultText.Text = MinSetpoint + "에서 " + MaxSetpoint + " 사이의 소수점 없는 숫자를 적어 주세요";
            return;
        }

        CommandResult result = await SendAndShowResult("SETPOINT " + setpoint);
        ShowSetpoint();
        AddLog("수동: 목표 온도 " + setpoint + " °C" + (result == CommandResult.Ok ? "" : " 적용 실패"));
    }

    // 스위치 하나에 상태를 보여 준다. true=켜짐, false=꺼짐, null=알 수 없음
    private void ShowPartState(ToggleButton partSwitch, bool? state)
    {
        partSwitch.IsChecked = state;
        if (state == null)
        {
            partSwitch.Content = "알 수 없음";
        }
        else
        {
            partSwitch.Content = state == true ? "켜짐" : "꺼짐";
        }
    }

    private void ShowAllPartStates(bool? state)
    {
        ShowPartState(GreenSwitch, state);
        ShowPartState(YellowSwitch, state);
        ShowPartState(RedSwitch, state);
        ShowPartState(BuzzerSwitch, state);
        ShowPartState(HeaterSwitch, state);
        ShowPartState(FanSwitch, state);
        ShowPartState(AutoSwitch, state);
    }

    // 명령을 보내고 결과를 화면에 적은 뒤, 그 결과를 돌려준다.
    private async Task<CommandResult> SendAndShowResult(string command)
    {
        isSending = true;
        ResultText.Text = command + " 보내는 중...";

        // Send는 대답이 올 때까지 돌아오지 않으므로 다른 스레드에 맡긴다.
        // await에서 화면 스레드는 풀려나 창을 계속 처리하고, 대답이 오면 다음 줄부터 이어서 한다.
        CommandResult result = await Task.Run(() => EquipmentLink.Send(command));

        isSending = false;
        // 보내는 사이에 다시 연결됐을 수 있다. 먼저 반영해야 뒤에서 켜짐을 꺼짐으로 덮어쓰지 않는다.
        ShowConnectionState();
        ResultText.Text = command + " → " + result;
        return result;
    }

    // refreshTimer가 RefreshIntervalMs마다 부른다.
    private async void RefreshTimer_Tick(object? sender, EventArgs e)
    {
        ShowConnectionState();
        ShowTemperature();
        ShowDoor();
        ShowHeater();
        ShowSetpoint();
        temperatureGraph.Add(EquipmentLink.Temperature(), EquipmentLink.Setpoint());

        await WatchForAlarm();

        // 알람을 먼저 보고, 이상이 없을 때만 공정을 진행한다.
        // 시작하는 중(isSending)에는 기다린다. 시작 기록보다 유지 기록이 먼저 적히지 않게 하려는 것이다.
        if (!isStopping && !isSending)
        {
            ProcessStep stepBefore = Machine.Step;
            bool isFinished = Machine.AdvanceProcess();
            if (stepBefore == ProcessStep.Heating && Machine.Step == ProcessStep.Holding)
            {
                AddLog("유지를 시작했습니다");
            }
            if (isFinished)
            {
                await StopMachine("공정을 마쳤습니다");
            }
        }

        if (needsIdleLamp && !isSending && EquipmentLink.IsConnected() && Machine.State == MachineState.Idle)
        {
            needsIdleLamp = false;
            if (await SendAndShowResult("YELLOW ON") == CommandResult.Ok)
            {
                ShowPartState(YellowSwitch, true);
            }
        }
    }

    // 지금 목표 온도를 화면에 옮긴다. 장비의 손잡이로 바꾼 값도 여기서 반영된다.
    private void ShowSetpoint()
    {
        int? setpoint = EquipmentLink.Setpoint();
        if (setpoint == null)
        {
            SetpointText.Text = "목표 온도 알 수 없음";
        }
        else
        {
            SetpointText.Text = "목표 온도 " + setpoint + " °C";
        }
    }

    // 히터 상태를 화면에 옮긴다. 자동일 때는 장비가 스스로 바꾸므로 계속 읽어 와야 한다.
    private void ShowHeater()
    {
        if (!EquipmentLink.IsConnected())
        {
            // 끊겼을 때의 "알 수 없음"은 ShowConnectionState가 적는다.
            return;
        }
        ShowPartState(HeaterSwitch, EquipmentLink.HeaterOn());
        // 자동일 때 손으로 바꾸면 장비가 곧 다시 바꿔 버리므로 누르지 못하게 한다.
        HeaterSwitch.IsEnabled = AutoSwitch.IsChecked != true;
    }

    // 장비가 마지막으로 알려 준 문 상태를 화면에 옮긴다.
    private void ShowDoor()
    {
        DoorState door = EquipmentLink.Door();
        if (door == DoorState.Open)
        {
            DoorText.Text = "문 열림";
        }
        else if (door == DoorState.Closed)
        {
            DoorText.Text = "문 닫힘";
        }
        else
        {
            DoorText.Text = "문 알 수 없음";
        }
    }

    // 장비가 마지막으로 알려 준 온도를 화면에 옮긴다.
    private void ShowTemperature()
    {
        double? temperature = EquipmentLink.Temperature();
        if (temperature == null)
        {
            TemperatureText.Text = "온도 알 수 없음";
        }
        else
        {
            // F1: 소수점 아래 한 자리까지 적는다.
            TemperatureText.Text = "온도 " + temperature.Value.ToString("F1") + " °C";
        }
    }

    // 지금 연결 상태를 화면에 옮긴다.
    private void ShowConnectionState()
    {
        bool isConnected = EquipmentLink.IsConnected();
        if (!isConnected)
        {
            StatusText.Text = "연결 끊김 - 다시 연결하는 중";
            if (wasConnected)
            {
                AddLog("연결이 끊겼습니다");
                wasConnected = false;
            }
            // 끊긴 동안에는 장비를 볼 수 없으므로 켜짐이나 꺼짐이라고 적지 않는다.
            ShowAllPartStates(null);
            ResultText.Text = "";
            ShowMachineState();
            return;
        }

        StatusText.Text = "연결됨";
        wasConnected = true;
        int connectionCount = EquipmentLink.ConnectionCount();
        if (connectionCount != shownConnectionCount)
        {
            // 연결할 때마다 Uno가 다시 시작하고, 시작하면 모든 부품은 꺼져 있다.
            ShowAllPartStates(false);
            ResultText.Text = "";
            shownConnectionCount = connectionCount;
            needsIdleLamp = true;
            AddLog("연결됐습니다");
        }
        ShowMachineState();
    }
}
