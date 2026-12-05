export module winrt.OpenNet.UI.Xaml.View.Windows.implementation.TrackerLogWindow;

export import :Producer;
import winrt_base;
import OpenNet.Helpers.WindowExBase;
import winrt.Microsoft.UI.Xaml;
import winrt.Windows.Foundation.Collections;

export namespace winrt::OpenNet::UI::Xaml::View::Windows::implementation
{
	struct TrackerLogWindow : TrackerLogWindowT<TrackerLogWindow>, WindowExBase<TrackerLogWindow>
	{
		TrackerLogWindow();
        void MaterialLoaded_399(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
		TrackerLogWindow(
			winrt::hstring const& taskId,
			winrt::hstring const& taskName,
			winrt::hstring const& trackerUrl);

		void AlwaysOnTopToggle_Changed(
			winrt::Windows::Foundation::IInspectable const&,
			winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
		void AlwaysOnTopToggle_Loaded(
			winrt::Windows::Foundation::IInspectable const&,
			winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

	private:
		void InitializeWindow();
		void RefreshLog();
		winrt::hstring m_taskId;
		winrt::hstring m_trackerUrl;
		winrt::Microsoft::UI::Xaml::DispatcherTimer m_refreshTimer{ nullptr };
		winrt::event_token m_timerToken{};
		bool m_loadingAlwaysOnTop{};
		winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_entries{ nullptr };
	};
}

export namespace winrt::OpenNet::UI::Xaml::View::Windows::factory_implementation
{
	struct TrackerLogWindow : TrackerLogWindowT<TrackerLogWindow, implementation::TrackerLogWindow>
	{
	};
}
