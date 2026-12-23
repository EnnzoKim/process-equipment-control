using System;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls.Primitives;
using System.Windows.Threading;

namespace ControlProgram;

public partial class MainWindow : Window
{
    private const int RefreshIntervalMs = 500;
    private const int MinSetpoint = 20;
    private const int MaxSetpoint = 60;

    private readonly DispatcherTimer refreshTimer = new DispatcherTimer();

    private readonly TemperatureGraph temperatureGraph;

    private int shownConnectionCount = 0;
    private bool wasConnected = false;
    private bool isSending = false;
    private bool isStopping = false;
    private bool isSendingAlarmOutputs = false;
    private bool needsIdleLamp = false;

    public MainWindow()
    {
        InitializeComponent();
        temperatureGraph = new TemperatureGraph(GraphPlot);

        refreshTimer.Interval = TimeSpan.FromMilliseconds(RefreshIntervalMs);
        refreshTimer.Tick += RefreshTimer_Tick;
    }

    private void AddLog(string text)
    {
        LogList.Items.Insert(0, DateTime.Now.ToString("HH:mm:ss") + "  " + text);
    }

    private void ConnectButton_Click(object sender, RoutedEventArgs e)
    {
        if (EquipmentLink.Connect())
        {
            ConnectButton.IsEnabled = false;
            ShowConnectionState();
            refreshTimer.Start();
        }
        else
        {
            StatusText.Text = "연결 실패";
        }
    }

    private async void PartSwitch_Click(object sender, RoutedEventArgs e)
    {
        ToggleButton partSwitch = (ToggleButton)sender;
        bool turnOn = partSwitch.IsChecked == true;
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

    private async Task StopMachine(string successText)
    {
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
            needsIdleLamp = false;
        }
        ShowMachineResult(failure, "알람을 확인했습니다");
    }

    private async Task WatchForAlarm()
    {
        if (!isStopping && Machine.CheckForAlarm())
        {
            ShowMachineState();
            ResultText.Text = "";
            AddLog("알람: " + Machine.AlarmReason);
        }

        if (Machine.NeedsAlarmOutputs && !isSendingAlarmOutputs && EquipmentLink.IsConnected())
        {
            isSendingAlarmOutputs = true;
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

    private void ShowMachineState()
    {
        bool isConnected = EquipmentLink.IsConnected();
        bool isIdle = Machine.State == MachineState.Idle;
        bool isRunning = Machine.State == MachineState.Running;
        bool isAlarm = Machine.State == MachineState.Alarm;
        if (isAlarm)
        {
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
        AlarmButton.IsEnabled = isConnected && !Machine.NeedsAlarmOutputs;
    }

    private async void SetpointButton_Click(object sender, RoutedEventArgs e)
    {
        if (isSending)
        {
            return;
        }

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

    private async Task<CommandResult> SendAndShowResult(string command)
    {
        isSending = true;
        ResultText.Text = command + " 보내는 중...";

        CommandResult result = await Task.Run(() => EquipmentLink.Send(command));

        isSending = false;
        ShowConnectionState();
        ResultText.Text = command + " → " + result;
        return result;
    }

    private async void RefreshTimer_Tick(object? sender, EventArgs e)
    {
        ShowConnectionState();
        ShowTemperature();
        ShowDoor();
        ShowHeater();
        ShowSetpoint();
        temperatureGraph.Add(EquipmentLink.Temperature(), EquipmentLink.Setpoint());

        await WatchForAlarm();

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

    private void ShowHeater()
    {
        if (!EquipmentLink.IsConnected())
        {
            return;
        }
        ShowPartState(HeaterSwitch, EquipmentLink.HeaterOn());
        HeaterSwitch.IsEnabled = AutoSwitch.IsChecked != true;
    }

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

    private void ShowTemperature()
    {
        double? temperature = EquipmentLink.Temperature();
        if (temperature == null)
        {
            TemperatureText.Text = "온도 알 수 없음";
        }
        else
        {
            TemperatureText.Text = "온도 " + temperature.Value.ToString("F1") + " °C";
        }
    }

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
            ShowAllPartStates(false);
            ResultText.Text = "";
            shownConnectionCount = connectionCount;
            needsIdleLamp = true;
            AddLog("연결됐습니다");
        }
        ShowMachineState();
    }
}
