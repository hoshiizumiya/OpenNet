export module winrt.OpenNet.UI.Xaml.View.Pages.SettingsPages.implementation.DownloadSettingsPage;

export import :Producer;
import winrt_base;
import OpenNet.Core.TorrentSettings;

export namespace winrt::OpenNet::UI::Xaml::View::Pages::SettingsPages::implementation
{
	struct DownloadSettingsPage : DownloadSettingsPageT<DownloadSettingsPage>
	{
		DownloadSettingsPage();
        void MaterialLoaded_207(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void MaterialLoaded_208(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void MaterialLoaded_209(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void MaterialLoaded_210(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void MaterialLoaded_211(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

		// Unified change handler
		void OnSettingChanged(winrt::Windows::Foundation::IInspectable const& sender, winrt::Windows::Foundation::IInspectable const& args);
		void MaterialToggle_Loaded(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

		// Folder browse handlers
		winrt::fire_and_forget BrowseSavePathButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		winrt::fire_and_forget BrowseMovePathButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

	private:
		void LoadSettings();
		void PopulateFromSettings(::OpenNet::Core::TorrentSettings const& s);
		void SaveSettings();
		winrt::Windows::Foundation::IAsyncAction PickFolder(winrt::Microsoft::UI::Xaml::Controls::TextBox target);

		bool m_loading{ true };
		bool m_preallocateStorage{};
		bool m_autoStartDownloads{};
		bool m_recheckBeforeResume{};
		bool m_moveCompleted{};
		bool m_httpP2PPreferred{ true };
	};
}

export namespace winrt::OpenNet::UI::Xaml::View::Pages::SettingsPages::factory_implementation
{
	struct DownloadSettingsPage : DownloadSettingsPageT<DownloadSettingsPage, implementation::DownloadSettingsPage>
	{
	};
}
