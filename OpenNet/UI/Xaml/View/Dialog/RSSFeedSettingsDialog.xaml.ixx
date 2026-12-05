module;
#include "ViewModels/RSSViewModel.h"

export module winrt.OpenNet.UI.Xaml.View.Dialog.implementation.RSSFeedSettingsDialog;

export import :Producer;
import std;
import winrt_base;

export namespace winrt::OpenNet::UI::Xaml::View::Dialog::implementation
{
	struct RSSFeedSettingsDialog : RSSFeedSettingsDialogT<RSSFeedSettingsDialog>
	{
		RSSFeedSettingsDialog();
        void MaterialLoaded_50(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void MaterialLoaded_51(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void MaterialLoaded_54(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

		void OnPrimaryButtonClick(winrt::Microsoft::UI::Xaml::Controls::ContentDialog const& sender, winrt::Microsoft::UI::Xaml::Controls::ContentDialogButtonClickEventArgs const& args);
		void SetFeed(OpenNet::ViewModels::RSSFeedViewModel const& feed);
		void SettingsEnabledToggle_Loaded(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
		void SettingsEnabledToggle_Changed(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
		void SettingsAutoDownloadToggle_Loaded(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
		void SettingsAutoDownloadToggle_Changed(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
		void WebViewPreviewToggle_Loaded(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
		void WebViewPreviewToggle_Changed(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

		winrt::hstring FeedTitle() const
		{
			return m_feedTitle;
		}
		winrt::hstring FeedUrl() const
		{
			return m_feedUrl;
		}
		winrt::hstring FeedSavePath() const
		{
			return m_feedSavePath;
		}
		std::int32_t UpdateIntervalMinutes() const
		{
			return m_updateIntervalMinutes;
		}
		bool Enabled() const
		{
			return m_enabled;
		}
		bool AutoDownload() const
		{
			return m_autoDownload;
		}
		winrt::hstring FilterPattern() const
		{
			return m_filterPattern;
		}
		std::int32_t ItemDoubleClickAction() const
		{
			return m_itemDoubleClickAction;
		}
		bool EnableWebViewPreview() const
		{
			return m_enableWebViewPreview;
		}

	private:
		bool m_loadingSwitch{};
		winrt::hstring m_feedTitle;
		winrt::hstring m_feedUrl;
		winrt::hstring m_feedSavePath;
		std::int32_t m_updateIntervalMinutes{ 30 };
		bool m_enabled{ true };
		bool m_autoDownload{ false };
		winrt::hstring m_filterPattern;
		std::int32_t m_itemDoubleClickAction{ 0 };
		bool m_enableWebViewPreview{ false };
	};
}

export namespace winrt::OpenNet::UI::Xaml::View::Dialog::factory_implementation
{
	struct RSSFeedSettingsDialog : RSSFeedSettingsDialogT<RSSFeedSettingsDialog, implementation::RSSFeedSettingsDialog>
	{
	};
}
