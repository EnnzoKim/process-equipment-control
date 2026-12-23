using System;

namespace ControlProgram;

public enum MachineState
{
    Idle,
    Running,
    Alarm,
}

public enum ProcessStep
{
    Heating,
    Holding,
}

public static class Machine
{
    private const double MaxTemperature = 65;
    private const double AllowedTemperatureDrop = 2;

    public static MachineState State { get; private set; } = MachineState.Idle;
    public static Recipe? CurrentRecipe { get; private set; } = null;
    public static ProcessStep Step { get; private set; } = ProcessStep.Heating;
    private static long holdStartMs = 0;

    public static string AlarmReason { get; private set; } = "";
    public static bool NeedsAlarmOutputs { get; private set; } = false;

    private static int runningConnectionCount = 0;

    public static string? Start(Recipe recipe)
    {
        if (State != MachineState.Idle)
        {
            return "대기 상태에서만 시작할 수 있습니다";
        }
        DoorState door = EquipmentLink.Door();
        if (door == DoorState.Open)
        {
            return "문이 열려 있어 시작할 수 없습니다";
        }
        if (door != DoorState.Closed)
        {
            return "문 상태를 알 수 없어 시작할 수 없습니다";
        }

        double? temperature = EquipmentLink.Temperature();
        if (temperature == null)
        {
            return "온도를 알 수 없어 시작할 수 없습니다";
        }
        if (temperature > MaxTemperature)
        {
            return "온도가 너무 높아 시작할 수 없습니다";
        }

        int connectionCount = EquipmentLink.ConnectionCount();
        bool started = EquipmentLink.Send("YELLOW OFF") == CommandResult.Ok
            && EquipmentLink.Send("GREEN ON") == CommandResult.Ok
            && EquipmentLink.Send("SETPOINT " + recipe.Temperature) == CommandResult.Ok
            && EquipmentLink.Send("AUTO ON") == CommandResult.Ok;
        if (!started || EquipmentLink.ConnectionCount() != connectionCount || State != MachineState.Idle)
        {
            TurnOutputsToIdle();
            return "시작하는 중에 문제가 생겨 멈췄습니다";
        }

        runningConnectionCount = connectionCount;
        CurrentRecipe = recipe;
        Step = ProcessStep.Heating;
        State = MachineState.Running;
        return null;
    }

    public static string? Stop()
    {
        if (!TurnOutputsToIdle())
        {
            return "정지 명령에 장비가 답하지 않습니다";
        }
        State = MachineState.Idle;
        return null;
    }

    private static bool TurnOutputsToIdle()
    {
        if (EquipmentLink.Send("AUTO OFF") != CommandResult.Ok)
        {
            return false;
        }
        EquipmentLink.Send("GREEN OFF");
        EquipmentLink.Send("YELLOW ON");
        return true;
    }

    public static bool AdvanceProcess()
    {
        if (State != MachineState.Running || CurrentRecipe == null)
        {
            return false;
        }

        if (Step == ProcessStep.Heating)
        {
            if (EquipmentLink.Temperature() >= CurrentRecipe.Temperature)
            {
                holdStartMs = Environment.TickCount64;
                Step = ProcessStep.Holding;
            }
            return false;
        }
        return RemainingHoldSeconds() == 0;
    }

    public static int RemainingHoldSeconds()
    {
        if (CurrentRecipe == null)
        {
            return 0;
        }
        long elapsedSeconds = (Environment.TickCount64 - holdStartMs) / 1000;
        return (int)Math.Max(0, CurrentRecipe.HoldSeconds - elapsedSeconds);
    }

    public static bool CheckForAlarm()
    {
        string? problem = FindProblem();
        if (State == MachineState.Alarm || problem == null)
        {
            return false;
        }
        AlarmReason = problem;
        NeedsAlarmOutputs = true;
        State = MachineState.Alarm;
        return true;
    }

    private static string? FindProblem()
    {
        if (EquipmentLink.Temperature() > MaxTemperature)
        {
            return "온도가 " + MaxTemperature + "도를 넘었습니다";
        }
        if (State != MachineState.Running)
        {
            return null;
        }
        if (!EquipmentLink.IsConnected() || EquipmentLink.ConnectionCount() != runningConnectionCount)
        {
            return "운전 중에 장비와 연결이 끊겼습니다";
        }
        if (EquipmentLink.Door() == DoorState.Open)
        {
            return "운전 중에 문이 열렸습니다";
        }
        if (EquipmentLink.Setpoint() != CurrentRecipe?.Temperature)
        {
            return "운전 중에 목표 온도가 바뀌었습니다";
        }
        if (Step == ProcessStep.Holding
            && EquipmentLink.Temperature() < CurrentRecipe?.Temperature - AllowedTemperatureDrop)
        {
            return "유지 중에 온도가 떨어졌습니다";
        }
        return null;
    }

    public static bool SendAlarmOutputs()
    {
        if (EquipmentLink.Send("AUTO OFF") != CommandResult.Ok)
        {
            return false;
        }
        EquipmentLink.Send("GREEN OFF");
        EquipmentLink.Send("YELLOW OFF");
        EquipmentLink.Send("RED ON");
        NeedsAlarmOutputs = false;
        return true;
    }

    public static string? AcknowledgeAlarm()
    {
        if (State != MachineState.Alarm)
        {
            return "알람 상태가 아닙니다";
        }
        if (EquipmentLink.Temperature() > MaxTemperature)
        {
            return "온도가 아직 높습니다. 식은 뒤에 다시 눌러 주세요";
        }
        if (!TurnOutputsToIdle())
        {
            return "장비가 답하지 않아 대기로 돌아가지 못했습니다";
        }
        EquipmentLink.Send("RED OFF");
        State = MachineState.Idle;
        return null;
    }
}
