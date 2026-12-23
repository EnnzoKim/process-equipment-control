using System;
using ScottPlot;
using ScottPlot.Plottables;
using ScottPlot.WPF;

namespace ControlProgram;

// 최근 온도를 선 그래프로 보여 준다. 그리는 일은 ScottPlot 라이브러리가 한다.
public class TemperatureGraph
{
    // 그래프에 보여 줄 시간(초).
    private const int ShownSeconds = 120;

    private readonly WpfPlot plot;
    // DataLogger: 값을 하나씩 더하면 모아 두고, 최근 것이 보이게 화면을 밀어 주는 선.
    private readonly DataLogger temperatureLine;
    private readonly DataLogger targetLine;
    private readonly DateTime startTime = DateTime.Now;

    public TemperatureGraph(WpfPlot plot)
    {
        this.plot = plot;
        // 늘 최근 온도를 따라가므로 마우스로 옮기거나 확대하는 기능은 끈다.
        plot.UserInputProcessor.Disable();
        // 기본 글꼴에는 한글이 없다. 한국어 윈도우에서는 영어 이름(Malgun Gothic)으로 적으면 찾지 못한다.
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

    // 지금 온도와 목표를 더하고 다시 그린다. 모르는 값은 null로 준다.
    public void Add(double? temperature, int? target)
    {
        double seconds = (DateTime.Now - startTime).TotalSeconds;
        AddValue(temperatureLine, seconds, temperature);
        AddValue(targetLine, seconds, target);
        plot.Refresh();
    }

    private void AddValue(DataLogger line, double seconds, double? value)
    {
        // 연결하고 몇 초는 값을 모른다. 첫 값부터 NaN이면 ScottPlot이 세로 범위를 맞추지 못하므로 넣지 않는다.
        if (value == null && line.Data.Coordinates.Count == 0)
        {
            return;
        }
        // NaN은 "숫자가 아님"이라는 뜻의 값이다. 그 자리에서는 선이 끊긴다.
        line.Add(seconds, value ?? double.NaN);
    }
}
