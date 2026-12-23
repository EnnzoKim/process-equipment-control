using System.Runtime.InteropServices;
using System.Threading;

namespace ControlProgram;

// 명령을 보낸 결과. 숫자는 C++의 SendCommand가 돌려주는 값과 같아야 한다.
public enum CommandResult
{
    Ok = 0,
    Error = 1,
    Timeout = 2,
    Disconnected = 3,
}

// 문 상태. 숫자는 C++의 DOOR_UNKNOWN, DOOR_OPEN, DOOR_CLOSED와 같아야 한다.
public enum DoorState
{
    Unknown = 0,
    Open = 1,
    Closed = 2,
}

// C++로 만든 통신 라이브러리(comm_library.dll)를 부르는 곳.
// 화면 쪽은 DLL을 직접 다루지 않고 여기 있는 함수만 쓴다.
public static class EquipmentLink
{
    // DLL 안에 있는 함수의 이름과 모양. 내용은 C++의 comm_api.cpp에 있다.
    [DllImport("comm_library.dll")]
    private static extern int ConnectEquipment();

    [DllImport("comm_library.dll")]
    private static extern void UpdateEquipmentLink();

    [DllImport("comm_library.dll")]
    private static extern int IsEquipmentConnected();

    [DllImport("comm_library.dll")]
    private static extern int SendCommand(string command);

    [DllImport("comm_library.dll")]
    private static extern int GetConnectionCount();

    [DllImport("comm_library.dll")]
    private static extern double GetTemperature();

    [DllImport("comm_library.dll")]
    private static extern int GetDoorState();

    [DllImport("comm_library.dll")]
    private static extern int IsHeaterOn();

    [DllImport("comm_library.dll")]
    private static extern int GetSetpoint();

    // 장비와 연결한다. 연결했으면 true를 돌려준다.
    // 연결되면 그때부터 뒤에서 연결을 지키는 일도 시작한다.
    public static bool Connect()
    {
        if (ConnectEquipment() != 1)
        {
            return false;
        }

        // 화면과 따로 움직이는 흐름(스레드)을 하나 만들어 KeepLink를 맡긴다.
        // 화면 쪽에서 직접 반복하면 창이 멈춰서 버튼도 눌리지 않는다.
        Thread linkThread = new Thread(KeepLink);
        // 창을 닫으면 이 흐름도 함께 끝나게 한다. 없으면 창을 닫아도 프로그램이 계속 남는다.
        linkThread.IsBackground = true;
        linkThread.Start();
        return true;
    }

    // 지금 연결돼 있으면 true, 끊겨서 다시 연결하는 중이면 false를 돌려준다.
    public static bool IsConnected()
    {
        return IsEquipmentConnected() == 1;
    }

    // 지금까지 연결한 횟수. 값이 늘었으면 그 사이에 장비가 다시 시작한 것이다.
    public static int ConnectionCount()
    {
        return GetConnectionCount();
    }

    // 장비가 마지막으로 알려 준 온도(섭씨). 아직 모르거나 끊겨 있으면 null이다.
    public static double? Temperature()
    {
        double value = GetTemperature();
        if (double.IsNaN(value))
        {
            return null;
        }
        return value;
    }

    // 장비가 마지막으로 알려 준 문 상태. 아직 모르거나 끊겨 있으면 Unknown이다.
    public static DoorState Door()
    {
        return (DoorState)GetDoorState();
    }

    // 히터가 켜져 있으면 true. 장비가 스스로 켜고 끈 것도 반영된다.
    public static bool HeaterOn()
    {
        return IsHeaterOn() == 1;
    }

    // 지금 목표 온도(섭씨). 아직 모르거나 끊겨 있으면 null이다.
    public static int? Setpoint()
    {
        int value = GetSetpoint();
        if (value < 0)
        {
            return null;
        }
        return value;
    }

    // 명령 하나를 보내고 결과를 돌려준다. 예: Send("GREEN ON")
    // 대답이 올 때까지(최대 약 5초) 돌아오지 않는다.
    public static CommandResult Send(string command)
    {
        return (CommandResult)SendCommand(command);
    }

    // 뒤에서 끝없이 돌면서 연결을 지킨다. 화면이 아니라 linkThread가 실행한다.
    private static void KeepLink()
    {
        while (true)
        {
            UpdateEquipmentLink();
        }
    }
}
