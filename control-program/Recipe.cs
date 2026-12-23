namespace ControlProgram;

// 레시피: 공정을 어떻게 할지 정해 둔 값. 한 번 만들면 바뀌지 않는다.
public class Recipe
{
    // 정할 수 있는 범위. 온도(섭씨)는 펌웨어가 받아 주는 목표 온도의 범위와 같아야 한다.
    public const int MinTemperature = 20;
    public const int MaxTemperature = 60;
    public const int MinHoldSeconds = 1;
    public const int MaxHoldSeconds = 600;

    // 데울 온도(섭씨)와 그 온도를 유지할 시간(초).
    public int Temperature { get; }
    public int HoldSeconds { get; }

    private Recipe(int temperature, int holdSeconds)
    {
        Temperature = temperature;
        HoldSeconds = holdSeconds;
    }

    // 화면에 적힌 글자로 레시피를 만든다. 숫자가 아니거나 범위를 벗어나면 null을 돌려준다.
    public static Recipe? FromText(string temperatureText, string holdSecondsText)
    {
        if (!int.TryParse(temperatureText, out int temperature)
            || temperature < MinTemperature || temperature > MaxTemperature)
        {
            return null;
        }
        if (!int.TryParse(holdSecondsText, out int holdSeconds)
            || holdSeconds < MinHoldSeconds || holdSeconds > MaxHoldSeconds)
        {
            return null;
        }
        return new Recipe(temperature, holdSeconds);
    }
}
