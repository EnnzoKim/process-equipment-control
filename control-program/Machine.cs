namespace ControlProgram;

// 장비가 지금 무엇을 하는 중인지.
public enum MachineState
{
    // 대기: 시작을 기다린다. 부품을 손으로 켜고 끌 수 있다.
    Idle,
    // 운전: 자동 온도 조절 중이다. 부품을 손으로 바꿀 수 없다.
    Running,
}

// 장비의 상태를 기억하고 바꾼다. 어떤 상태에서 무엇을 할 수 있는지는 모두 여기서 정한다.
// 화면의 글자나 버튼은 다루지 않는다.
public static class Machine
{
    // 밖에서는 읽기만 할 수 있고, 바꾸는 것은 이 파일 안에서만 한다.
    public static MachineState State { get; private set; } = MachineState.Idle;

    // 운전을 시작한다. 시작했으면 null, 못 했으면 그 이유를 돌려준다.
    // 장비의 대답을 기다리므로 화면 스레드에서 직접 부르지 않는다.
    public static string? Start()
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

        int connectionCount = EquipmentLink.ConnectionCount();
        bool started = EquipmentLink.Send("YELLOW OFF") == CommandResult.Ok
            && EquipmentLink.Send("GREEN ON") == CommandResult.Ok
            && EquipmentLink.Send("AUTO ON") == CommandResult.Ok;
        // 도중에 다시 연결됐으면 장비가 다시 시작해서 앞에 켠 것이 꺼져 있다.
        if (!started || EquipmentLink.ConnectionCount() != connectionCount)
        {
            // 대답만 못 받고 실제로는 켜졌을 수 있으므로 끄라고 한 번 더 보낸다.
            TurnOutputsToIdle();
            return "장비가 명령에 답하지 않아 시작하지 못했습니다";
        }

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

    // 연결이 끊겼을 때 부른다. 장비가 다시 시작하면 모두 꺼져 있으므로 대기로 되돌린다.
    public static void Reset()
    {
        State = MachineState.Idle;
    }
}
