using System;

namespace ControlProgram;

// 장비가 지금 무엇을 하는 중인지.
public enum MachineState
{
    // 대기: 시작을 기다린다. 부품을 손으로 켜고 끌 수 있다.
    Idle,
    // 운전: 자동 공정 중이다. 부품을 손으로 바꿀 수 없다.
    Running,
    // 알람: 이상이 생겨서 멈췄다. 사람이 확인해야 대기로 돌아간다.
    Alarm,
}

// 운전 중에 공정의 어느 단계에 있는지. 위에서 아래로 차례로 넘어간다.
public enum ProcessStep
{
    // 데우기: 공정 온도가 될 때까지 기다린다.
    Heating,
    // 유지: 공정 온도로 정해진 시간을 보낸다.
    Holding,
}

// 장비의 상태를 기억하고 바꾼다. 어떤 상태에서 무엇을 할 수 있는지는 모두 여기서 정한다.
// 화면의 글자나 버튼은 다루지 않는다.
public static class Machine
{
    // 이보다 뜨거우면 이상으로 본다(섭씨). 목표 온도는 60도까지라서, 넘었다면 무언가 잘못된 것이다.
    private const double MaxTemperature = 65;
    // 유지하는 동안 공정 온도보다 이만큼까지는 낮아도 된다(섭씨). 온도는 정상일 때도 조금씩 오르내린다.
    private const double AllowedTemperatureDrop = 2;

    // 밖에서는 읽기만 할 수 있고, 바꾸는 것은 이 파일 안에서만 한다.
    public static MachineState State { get; private set; } = MachineState.Idle;
    // 지금 공정에 쓰는 레시피. 한 번도 시작하지 않았으면 null이다.
    public static Recipe? CurrentRecipe { get; private set; } = null;
    // 지금 공정 단계. 운전 상태에서만 뜻이 있다.
    public static ProcessStep Step { get; private set; } = ProcessStep.Heating;
    // 유지를 시작한 시각(컴퓨터가 켜진 뒤 지난 밀리초).
    private static long holdStartMs = 0;

    // 알람이 난 이유. 알람 상태에서만 뜻이 있다.
    public static string AlarmReason { get; private set; } = "";
    // 알람이 났는데 아직 히터를 끄지 못했는지. 끌 때까지 SendAlarmOutputs를 다시 부른다.
    public static bool NeedsAlarmOutputs { get; private set; } = false;

    // 운전을 시작할 때의 연결 횟수. 달라졌으면 운전 중에 연결이 끊긴 적이 있는 것이다.
    private static int runningConnectionCount = 0;

    // 레시피대로 운전을 시작한다. 시작했으면 null, 못 했으면 그 이유를 돌려준다.
    // 장비의 대답을 기다리므로 화면 스레드에서 직접 부르지 않는다.
    public static string? Start(Recipe recipe)
    {
        if (State != MachineState.Idle)
        {
            return "대기 상태에서만 시작할 수 있습니다";
        }
        // 인터락: 문이 닫힌 것을 확인했을 때만 시작한다. 모를 때도 시작하지 않는다.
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
        // 도중에 다시 연결됐으면 장비가 다시 시작해서 앞에 켠 것이 꺼져 있다.
        // 도중에 알람이 났으면 State가 Alarm으로 바뀌어 있다. 그때도 운전으로 넘어가면 안 된다.
        if (!started || EquipmentLink.ConnectionCount() != connectionCount || State != MachineState.Idle)
        {
            // 대답만 못 받고 실제로는 켜졌을 수 있으므로 끄라고 한 번 더 보낸다.
            TurnOutputsToIdle();
            return "시작하는 중에 문제가 생겨 멈췄습니다";
        }

        runningConnectionCount = connectionCount;
        CurrentRecipe = recipe;
        Step = ProcessStep.Heating;
        State = MachineState.Running;
        return null;
    }

    // 운전을 멈춘다. 멈췄으면 null, 못 했으면 그 이유를 돌려준다.
    public static string? Stop()
    {
        if (!TurnOutputsToIdle())
        {
            // 히터가 꺼졌는지 모르므로 대기로 바꾸지 않는다. 정지를 다시 누를 수 있다.
            return "정지 명령에 장비가 답하지 않습니다";
        }
        State = MachineState.Idle;
        return null;
    }

    // 히터를 끄고 램프를 대기 표시(노랑)로 바꾼다. 히터를 끄는 데 성공했으면 true를 돌려준다.
    private static bool TurnOutputsToIdle()
    {
        // 히터를 끄는 것이 가장 급하므로 먼저 보낸다. AUTO OFF는 히터도 함께 끈다.
        if (EquipmentLink.Send("AUTO OFF") != CommandResult.Ok)
        {
            return false;
        }
        EquipmentLink.Send("GREEN OFF");
        EquipmentLink.Send("YELLOW ON");
        return true;
    }

    // 다음 단계로 넘어갈 때가 됐으면 넘어간다. 마지막 단계까지 끝났으면 true를 돌려준다.
    // 운전 중에 반복해서 부른다. 기다리지 않고 지금 상황만 보고 바로 돌아온다.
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

    // 유지 단계에서 남은 시간(초). 다 지났으면 0이다.
    public static int RemainingHoldSeconds()
    {
        if (CurrentRecipe == null)
        {
            return 0;
        }
        long elapsedSeconds = (Environment.TickCount64 - holdStartMs) / 1000;
        return (int)Math.Max(0, CurrentRecipe.HoldSeconds - elapsedSeconds);
    }

    // 이상이 있는지 본다. 있으면 알람 상태로 바꾸고 true를 돌려준다.
    // 명령은 보내지 않으므로 바로 끝난다. 히터는 이어서 SendAlarmOutputs가 끈다.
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

    // 지금 알람을 내야 할 이유를 돌려준다. 이상이 없으면 null이다.
    private static string? FindProblem()
    {
        // 온도는 대기 중에도 본다. 히터를 손으로 켜 두었을 수 있다.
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
        // 손잡이로 목표를 바꾸면 정해진 온도로 공정을 할 수 없다.
        if (EquipmentLink.Setpoint() != CurrentRecipe?.Temperature)
        {
            return "운전 중에 목표 온도가 바뀌었습니다";
        }
        // 데우는 동안에는 낮은 것이 당연하므로 유지 단계에서만 본다.
        if (Step == ProcessStep.Holding
            && EquipmentLink.Temperature() < CurrentRecipe?.Temperature - AllowedTemperatureDrop)
        {
            return "유지 중에 온도가 떨어졌습니다";
        }
        return null;
    }

    // 히터를 끄고 빨간 램프를 켠다. 히터를 끄는 데 성공했으면 true를 돌려준다.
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

    // 사람이 알람을 확인했을 때 부른다. 대기로 돌아갔으면 null, 못 갔으면 그 이유를 돌려준다.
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
