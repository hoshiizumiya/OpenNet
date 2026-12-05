export module winrt.OpenNet.UI.Xaml.View.Windows.implementation.InfoOverlayWindow;

export import :Producer;
import OpenNet.Helpers.WindowExBase;
import winrt.Microsoft.UI.Dispatching;

export namespace winrt::OpenNet::UI::Xaml::View::Windows::implementation
{
	struct InfoOverlayWindow : InfoOverlayWindowT<InfoOverlayWindow>, WindowExBase<InfoOverlayWindow>
	{
		InfoOverlayWindow();
		void OverlayRoot_Loaded(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

	private:
		void RefreshStatistics();
		winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer m_refreshTimer{ nullptr };
	};
}

export namespace winrt::OpenNet::UI::Xaml::View::Windows::factory_implementation
{
	struct InfoOverlayWindow : InfoOverlayWindowT<InfoOverlayWindow, implementation::InfoOverlayWindow>
	{
	};
}
