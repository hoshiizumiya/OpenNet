export module winrt.OpenNet.UI.Xaml.View.Pages.SettingsPages.implementation.ClientFilterSettingsPage;

export import :Producer;
import std;
import winrt_base;
import OpenNet.Core.ClientFilter.ClientFilterManager;
import winrt.Microsoft.UI.Dispatching;

export namespace winrt::OpenNet::UI::Xaml::View::Pages::SettingsPages::implementation
{
	struct ClientFilterSettingsPage :
		ClientFilterSettingsPageT<ClientFilterSettingsPage>
	{
		ClientFilterSettingsPage();
        void MaterialLoaded_187(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void MaterialLoaded_192(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

		void OnEnableToggled(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		void EnableFilterToggle_Loaded(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		void CaseSensitiveToggle_Loaded(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		void CaseSensitiveToggle_Changed(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		void OnAddRuleClick(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		void OnTestClick(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		void OnRefreshClick(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		void OnRuleSearchTextChanged(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::Controls::TextChangedEventArgs const& args);
		void OnRuleSelectionChanged(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::Controls::SelectionChangedEventArgs const& args);
		void OnToggleRuleClick(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		winrt::fire_and_forget OnEditRuleClick(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		winrt::fire_and_forget OnDeleteRuleClick(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		winrt::fire_and_forget OnImportClick(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		winrt::fire_and_forget OnExportClick(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		winrt::fire_and_forget OnClearRulesClick(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		void OnClearHistoryClick(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

	private:
		winrt::fire_and_forget LoadState();
		winrt::fire_and_forget RefreshSnapshot();
		void RebuildRuleItems();
		void RebuildHistoryItems();
		void UpdateSelectionButtons();
		void ShowStatus(
			winrt::hstring const& message,
			winrt::Microsoft::UI::Xaml::Controls::InfoBarSeverity severity);
		std::optional<::OpenNet::Core::ClientFilterRule> SelectedRule();

		bool m_loading{};
		bool m_caseSensitive{};
		std::uint64_t m_refreshGeneration{};
		std::vector<::OpenNet::Core::ClientFilterRule> m_allRules;
		std::vector<::OpenNet::Core::ClientFilterRule> m_visibleRules;
		std::vector<::OpenNet::Core::ClientFilterHit> m_hits;
		winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_ruleItems{ nullptr };
		winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_hitItems{ nullptr };
		winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer m_refreshTimer{ nullptr };
	};
}

export namespace winrt::OpenNet::UI::Xaml::View::Pages::SettingsPages::factory_implementation
{
	struct ClientFilterSettingsPage :
		ClientFilterSettingsPageT<ClientFilterSettingsPage,
		implementation::ClientFilterSettingsPage>
	{
	};
}
