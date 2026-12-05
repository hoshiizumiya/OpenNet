export module winrt.OpenNet.UI.Xaml.View.Pages.SettingsPages.implementation.ProxySettingsPage;

export import :Producer;
import winrt_base;

export namespace winrt::OpenNet::UI::Xaml::View::Pages::SettingsPages::implementation
{
	struct ProxySettingsPage : ProxySettingsPageT<ProxySettingsPage>
	{
		ProxySettingsPage();
		void Apply_Click(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
		void PublicIpProxy_Changed(winrt::Windows::Foundation::IInspectable const& sender, winrt::Windows::Foundation::IInspectable const&);
		winrt::Windows::Foundation::IAsyncAction OpenWindowsProxy_Click(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

	private:
		void LoadSettings();
		void ShowStatus(winrt::hstring const& message, winrt::Microsoft::UI::Xaml::Controls::InfoBarSeverity severity);
		bool m_loading{ true };
	};
}

export namespace winrt::OpenNet::UI::Xaml::View::Pages::SettingsPages::factory_implementation
{
	struct ProxySettingsPage : ProxySettingsPageT<ProxySettingsPage, implementation::ProxySettingsPage>
	{
	};
}
