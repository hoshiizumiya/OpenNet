module;

module winrt.OpenNet.Controls.SpeedGraph.implementation.SpeedGraph;

import std;
import OpenNet.Core.DataGraph.ReadableUnitConverter;
import winrt_base;
import winrt.Microsoft.UI;
import winrt.Windows.Foundation;
import winrt.Windows.UI;
import winrt.Microsoft.UI.Xaml.Media.Animation;

using namespace winrt;
using namespace Microsoft::UI::Xaml;

// To learn more about WinUI, the WinUI project structure,
// and more about our project templates, see: http://aka.ms/winui-project-info.

namespace winrt::OpenNet::Controls::SpeedGraph::implementation
{
	winrt::Microsoft::UI::Xaml::Media::PointCollection SpeedGraph::Points()
	{
		return m_graphData.Points();
	}

	void SpeedGraph::SetSpeed(double percent, uint64_t speed)
	{
		auto const actualSize = ActualSize();
		if (actualSize.x <= 0.0f || actualSize.y <= 0.0f)
		{
			m_pendingPercent = percent;
			m_pendingSpeed = speed;
			m_hasPendingSample = true;
			return;
		}
		if (!m_pendingHistory.empty())
		{
			auto samples = std::move(m_pendingHistory);
			m_pendingHistory.clear();
			RestoreHistory(samples);
		}
		m_hasPendingSample = false;
		m_graphData.NewSize(winrt::Windows::Foundation::Size{ actualSize.x, actualSize.y });
		m_graphData.Points();

		auto const [newScaleRatio, needAnimation] = m_graphData.SetSpeed(percent, speed);

		if (newScaleRatio != 1.0f)
			resizeGraphPoint(newScaleRatio);

		if (needAnimation)
		{
			AverageSpeedText().Text(ReadableUnitConverter::Speed::ToString<wchar_t>(speed).data());
			makeAnimation();
		}

		auto const hasRenderablePoints = m_graphData.Points().Size() >= 2;
		if (!m_hasData && hasRenderablePoints)
		{
			GraphGrid().Visibility(winrt::Microsoft::UI::Xaml::Visibility::Visible);
			SpeedGraphNoDataAvailableText().Visibility(winrt::Microsoft::UI::Xaml::Visibility::Collapsed);
			//m_graphData.NewSize(ActualSize());
			m_hasData = true;
		}
	}

	void SpeedGraph::RestoreHistory(
		std::vector<std::pair<double, std::uint64_t>> const& samples)
	{
		if (samples.empty()) return;
		auto const actualSize = ActualSize();
		if (actualSize.x <= 0.0f || actualSize.y <= 0.0f)
		{
			m_pendingHistory = samples;
			return;
		}
		m_pendingHistory.clear();
		m_graphData.NewSize(winrt::Windows::Foundation::Size{ actualSize.x, actualSize.y });
		m_graphData.Points();
		for (auto const& [percent, speed] : samples)
		{
			auto const [ratio, animation] = m_graphData.SetSpeed(percent, speed);
			(void)animation;
			if (ratio != 1.0f) m_graphData.SetRatio(ratio);
		}
		GraphScale().ScaleY(m_graphData.GetRatio());
		AverageSpeedText().Text(
			ReadableUnitConverter::Speed::ToString<wchar_t>(samples.back().second).data());
		if (m_graphData.Points().Size() >= 2)
		{
			GraphGrid().Visibility(winrt::Microsoft::UI::Xaml::Visibility::Visible);
			SpeedGraphNoDataAvailableText().Visibility(winrt::Microsoft::UI::Xaml::Visibility::Collapsed);
			m_hasData = true;
		}
	}
	void SpeedGraph::resizeGraphPoint(float ratio)
	{
		m_graphData.SetRatio(ratio);
		ScaleDownAnimation().To(m_graphData.GetRatio());
		ScaleDown().Begin();
	}

	void SpeedGraph::makeAnimation(float y)
	{
		winrt::Microsoft::UI::Xaml::Media::Animation::Storyboard speedLineAndTextAnimation;

		winrt::Microsoft::UI::Xaml::Media::Animation::DoubleAnimation lineTranslate;
		winrt::Microsoft::UI::Xaml::Media::Animation::DoubleAnimation textTranslate;

		winrt::Microsoft::UI::Xaml::Media::Animation::Storyboard::SetTarget(lineTranslate, LineTranslate());
		winrt::Microsoft::UI::Xaml::Media::Animation::Storyboard::SetTargetProperty(lineTranslate, L"Y");
		winrt::Microsoft::UI::Xaml::Media::Animation::Storyboard::SetTarget(textTranslate, TextTranslate());
		winrt::Microsoft::UI::Xaml::Media::Animation::Storyboard::SetTargetProperty(textTranslate, L"Y");

		lineTranslate.Duration(speedLineAndTextAnimationDuration);
		textTranslate.Duration(speedLineAndTextAnimationDuration);

		winrt::Microsoft::UI::Xaml::Media::Animation::ExponentialEase ease;
		ease.Exponent(7);
		ease.EasingMode(winrt::Microsoft::UI::Xaml::Media::Animation::EasingMode::EaseOut);
		lineTranslate.EasingFunction(ease);
		textTranslate.EasingFunction(ease);


		lineTranslate.To(y);
		textTranslate.To(y);
		speedLineAndTextAnimation.Children().ReplaceAll({ lineTranslate, textTranslate });
		speedLineAndTextAnimation.Begin();
	}

	void SpeedGraph::makeAnimation()
	{
		auto const p = m_graphData.GetLastPoint();
		auto const y = m_graphData.Height() - ((m_graphData.Height() - p.Y) * m_graphData.GetRatio());
		makeAnimation(y);
	}

	void SpeedGraph::CanvasControl_Draw(winrt::Microsoft::Graphics::Canvas::UI::Xaml::CanvasControl const& sender, winrt::Microsoft::Graphics::Canvas::UI::Xaml::CanvasDrawEventArgs const& args)
	{
		auto drawingSession = args.DrawingSession();

		auto const width = sender.ActualWidth();
		auto const height = sender.ActualHeight();
		auto const color = ActualTheme() == winrt::Microsoft::UI::Xaml::ElementTheme::Light ?
			winrt::Windows::UI::ColorHelper::FromArgb(32, 0, 0, 0) :
			winrt::Windows::UI::ColorHelper::FromArgb(32, 255, 255, 255);

		for (int i = 0; i < width; i += BackgroundCircleDistance)
		{
			for (int j = 0; j < height; j += BackgroundCircleDistance)
			{
				drawingSession.FillCircle(i, j, 1, color);
			}
		}
	}

	void SpeedGraph::CanvasControl_ActualThemeChanged(winrt::Microsoft::UI::Xaml::FrameworkElement const& sender, winrt::Windows::Foundation::IInspectable const&)
	{
		sender.as<winrt::Microsoft::Graphics::Canvas::UI::Xaml::CanvasControl>().Invalidate();
	}

	void SpeedGraph::Pause()
	{
		winrt::Microsoft::UI::Xaml::VisualStateManager::GoToState(*this, L"Pause", false);
	}

	void SpeedGraph::Error()
	{
		winrt::Microsoft::UI::Xaml::VisualStateManager::GoToState(*this, L"Error", false);
	}

	void SpeedGraph::Reset()
	{
		// Reset the graph data to initial state
		m_graphData.Reset();
		GraphScale().ScaleY(1.0);
		m_hasData = false;
		m_hasPendingSample = false;
		m_pendingHistory.clear();

		// Reset the size for the new data
		auto const actualSize = ActualSize();
		m_graphData.NewSize(winrt::Windows::Foundation::Size{ actualSize.x, actualSize.y });

		// Update visual state to show "no data" text
		GraphGrid().Visibility(winrt::Microsoft::UI::Xaml::Visibility::Collapsed);
		SpeedGraphNoDataAvailableText().Visibility(winrt::Microsoft::UI::Xaml::Visibility::Visible);

		// Go back to normal visual state
		winrt::Microsoft::UI::Xaml::VisualStateManager::GoToState(*this, L"Normal", false);
	}

	void winrt::OpenNet::Controls::SpeedGraph::implementation::SpeedGraph::UserControl_SizeChanged(
		winrt::Windows::Foundation::IInspectable const&,
		winrt::Microsoft::UI::Xaml::SizeChangedEventArgs const& e)
	{
		m_graphData.Resize(e.NewSize());
		if (!m_pendingHistory.empty())
		{
			auto samples = std::move(m_pendingHistory);
			m_pendingHistory.clear();
			RestoreHistory(samples);
		}
		if (m_hasPendingSample)
		{
			auto const percent = m_pendingPercent;
			auto const speed = m_pendingSpeed;
			SetSpeed(percent, speed);
		}
		else if (m_hasData)
		{
			makeAnimation();
		}
	}


}
