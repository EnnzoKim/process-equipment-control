namespace ControlProgram;

public class Recipe
{
    public const int MinTemperature = 20;
    public const int MaxTemperature = 60;
    public const int MinHoldSeconds = 1;
    public const int MaxHoldSeconds = 600;

    public int Temperature { get; }
    public int HoldSeconds { get; }

    private Recipe(int temperature, int holdSeconds)
    {
        Temperature = temperature;
        HoldSeconds = holdSeconds;
    }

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
