using System.Windows;

namespace ControlProgram;

public partial class MainWindow : Window
{
    public MainWindow()
    {
        // MainWindow.xaml에 적은 글자와 버튼을 실제로 만든다.
        InitializeComponent();
    }

    // "연결" 버튼을 누르면 불린다. 아직 장비와 잇지 않아서 글자만 바꾼다.
    private void ConnectButton_Click(object sender, RoutedEventArgs e)
    {
        StatusText.Text = "버튼이 눌렸습니다";
    }
}
