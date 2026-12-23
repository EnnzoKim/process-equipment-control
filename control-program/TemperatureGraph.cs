using System;
using ScottPlot;
using ScottPlot.Plottables;
using ScottPlot.WPF;

namespace ControlProgram;

public class TemperatureGraph
{
    private const int ShownSeconds = 120;

    private readonly WpfPlot plot;
    private readonly DataLogger temperatureLine;
    private readonly DataLogger targetLine;
    private readonly DateTime startTime = DateTime.Now;

    public TemperatureGraph(WpfPlot plot)
    {
        this.plot = plot;
        plot.UserInputProcessor.Disable();
        plot.Plot.Font.Set("맑은 고딕");
        plot.Plot.XLabel("시간 (초)");
        plot.Plot.YLabel("온도 (°C)");

        temperatureLine = plot.Plot.Add.DataLogger();
        temperatureLine.LineWidth = 2;
        temperatureLine.ViewSlide(ShownSeconds);

        targetLine = plot.Plot.Add.DataLogger();
        targetLine.Color = Colors.Gray;
        targetLine.LinePattern = LinePattern.Dashed;
        targetLine.ViewSlide(ShownSeconds);
    }

    public void Add(double? temperature, int? target)
    {
        double seconds = (DateTime.Now - startTime).TotalSeconds;
        AddValue(temperatureLine, seconds, temperature);
        AddValue(targetLine, seconds, target);
        plot.Refresh();
    }

    private void AddValue(DataLogger line, double seconds, double? value)
    {
        if (value == null && line.Data.Coordinates.Count == 0)
        {
            return;
        }
        line.Add(seconds, value ?? double.NaN);
    }
}
