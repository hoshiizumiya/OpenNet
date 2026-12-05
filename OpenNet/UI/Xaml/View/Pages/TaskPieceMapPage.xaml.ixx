export module winrt.OpenNet.UI.Xaml.View.Pages.implementation.TaskPieceMapPage;

export import :Producer;
import OpenNet.ViewModels.ObservableMixin;
import winrt_base;
import winrt.OpenNet.UI.Xaml.Control.Progress.HttpSegment;
import winrt.OpenNet.ViewModels;
import winrt.Microsoft.UI.Xaml;
import winrt.Microsoft.UI.Xaml.Controls;
import winrt.Microsoft.UI.Xaml.Data;
import std;

export namespace winrt::OpenNet::UI::Xaml::View::Pages::implementation
{
	struct TaskPieceMapPage : TaskPieceMapPageT<TaskPieceMapPage>, ::OpenNet::ViewModels::ObservableMixin<TaskPieceMapPage>
	{
		~TaskPieceMapPage();

		void OnNavigatedTo(winrt::Microsoft::UI::Xaml::Navigation::NavigationEventArgs const& args);
		void OnNavigatedFrom(winrt::Microsoft::UI::Xaml::Navigation::NavigationEventArgs const& args);
		void RefreshButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

	private:
		struct PieceMapStrings
		{
			std::array<winrt::hstring, 5> stateNames;
			winrt::hstring tooltipFormat;
			winrt::hstring hashPrefix;
			winrt::hstring hashUnavailable;
			winrt::hstring bitTorrentOnly;
			winrt::hstring metadataPending;
			winrt::hstring pieceSize;
			winrt::hstring webSeeds;
			winrt::hstring pieces;
		};

		void LoadStrings();
		void RefreshPieceMap();
		void RenderPieceMap(
			winrt::hstring const& taskId,
			winrt::hstring const& taskName,
			std::size_t pieceSize,
			std::vector<int> const& states,
			std::vector<int> const& availability,
			std::vector<std::string> const& hashes,
			std::size_t sourceCount);
		void Unsubscribe();
		void StopRefreshTimer() noexcept;
		void OnViewModelPropertyChanged(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::Data::PropertyChangedEventArgs const& args);
		void OnRefreshTimerTick(winrt::Windows::Foundation::IInspectable const& sender, winrt::Windows::Foundation::IInspectable const& args);
		static winrt::hstring FormatBytes(std::int64_t value);
		winrt::Microsoft::UI::Xaml::Controls::Border CreatePieceElement(
			std::size_t index,
			int state,
			int availability,
			winrt::hstring const& hash) const;

		PieceMapStrings m_strings;
		winrt::OpenNet::ViewModels::TasksViewModel m_viewModel{ nullptr };
		winrt::event_token m_vmPropertyChangedToken{};
		winrt::Microsoft::UI::Xaml::DispatcherTimer m_refreshTimer{ nullptr };
		winrt::event_token m_timerTickToken{};
		std::atomic_bool m_isActive{};
		bool m_unloadedHandlerRegistered{};
		winrt::hstring m_renderedTaskId;
		std::vector<int> m_renderedStates;
		std::vector<int> m_renderedAvailability;
	};
}

export namespace winrt::OpenNet::UI::Xaml::View::Pages::factory_implementation
{
	struct TaskPieceMapPage : TaskPieceMapPageT<TaskPieceMapPage, implementation::TaskPieceMapPage>
	{
	};
}
