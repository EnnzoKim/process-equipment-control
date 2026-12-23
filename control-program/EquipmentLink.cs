using System.Runtime.InteropServices;
using System.Threading;

namespace ControlProgram;

public enum CommandResult
{
    Ok = 0,
    Error = 1,
    Timeout = 2,
    Disconnected = 3,
}

public enum DoorState
{
    Unknown = 0,
    Open = 1,
    Closed = 2,
}

public static class EquipmentLink
{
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

    public static bool Connect()
    {
        if (ConnectEquipment() != 1)
        {
            return false;
        }

        Thread linkThread = new Thread(KeepLink);
        linkThread.IsBackground = true;
        linkThread.Start();
        return true;
    }

    public static bool IsConnected()
    {
        return IsEquipmentConnected() == 1;
    }

    public static int ConnectionCount()
    {
        return GetConnectionCount();
    }

    public static double? Temperature()
    {
        double value = GetTemperature();
        if (double.IsNaN(value))
        {
            return null;
        }
        return value;
    }

    public static DoorState Door()
    {
        return (DoorState)GetDoorState();
    }

    public static bool HeaterOn()
    {
        return IsHeaterOn() == 1;
    }

    public static int? Setpoint()
    {
        int value = GetSetpoint();
        if (value < 0)
        {
            return null;
        }
        return value;
    }

    public static CommandResult Send(string command)
    {
        return (CommandResult)SendCommand(command);
    }

    private static void KeepLink()
    {
        while (true)
        {
            UpdateEquipmentLink();
        }
    }
}
