using System.Runtime.InteropServices;
using System.Threading;

namespace ControlProgram;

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

    // 뒤에서 끝없이 돌면서 연결을 지킨다. 화면이 아니라 linkThread가 실행한다.
    private static void KeepLink()
    {
        while (true)
        {
            UpdateEquipmentLink();
        }
    }
}
