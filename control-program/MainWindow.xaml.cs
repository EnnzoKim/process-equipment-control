using System.Windows;

namespace ControlProgram;

public partial class MainWindow : Window
{
    public MainWindow()
    {
        // MainWindow.xaml에 적은 글자와 버튼을 실제로 만든다.
        InitializeComponent();
    }

    // "연결" 버튼을 누르면 불린다.
    private void ConnectButton_Click(object sender, RoutedEventArgs e)
    {
        if (EquipmentLink.Connect())
        {
            StatusText.Text = "연결됨";
            // 이미 연 포트를 또 열 수는 없으므로 버튼을 못 누르게 한다.
            ConnectButton.IsEnabled = false;
        }
        else
        {
            StatusText.Text = "연결 실패";
        }
    }
}
