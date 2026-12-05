module;
#include "ViewModels/NatMappingViewModel.h"

export module winrt.OpenNet.UI.Xaml.View.Pages.implementation.NatToolsPage;

export import :Producer;
import OpenNet.Core.NetworkDetector;
import std;
import winrt_base;

export namespace winrt::OpenNet::UI::Xaml::View::Pages::implementation
{
	struct NatToolsPage : NatToolsPageT<NatToolsPage>
	{
		NatToolsPage();
		~NatToolsPage();
		winrt::OpenNet::ViewModels::NatMappingViewModel ViewModel() const { return m_viewModel; }

		winrt::Windows::Foundation::IAsyncAction DetectNat_Click(
			winrt::Windows::Foundation::IInspectable const& sender,
			winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

		winrt::Windows::Foundation::IAsyncAction TestPort_Click(
			winrt::Windows::Foundation::IInspectable const& sender,
			winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

	private:
		::OpenNet::Core::NetworkDetector m_detector;
		winrt::OpenNet::ViewModels::NatMappingViewModel m_viewModel{ nullptr };

		// Auto-refresh timer for libtorrent session stats
		winrt::Microsoft::UI::Xaml::DispatcherTimer m_refreshTimer{ nullptr };
		winrt::event_token m_timerToken{};

		// Perform individual STUN binding test and return mapped IP:port and latency
		struct StunTestResult
		{
			bool success{ false };
			winrt::hstring mappedAddress;
			int latencyMs{ 0 };
		};
		winrt::Windows::Foundation::IAsyncAction PerformStunTest(
			winrt::hstring const& server, std::uint16_t port, std::shared_ptr<StunTestResult> outResult);
		void UpdateLibtorrentStatus();
	};
}

export namespace winrt::OpenNet::UI::Xaml::View::Pages::factory_implementation
{
	struct NatToolsPage : NatToolsPageT<NatToolsPage, implementation::NatToolsPage>
	{
	};
}
