export module winrt.OpenNet.UI.Xaml.View.Pages.implementation.TaskHttpLogPage;

export import :Producer;
import std;
import winrt_base;
import winrt.OpenNet.ViewModels;

export namespace winrt::OpenNet::UI::Xaml::View::Pages::implementation
{
	struct TaskHttpLogPage : TaskHttpLogPageT<TaskHttpLogPage>
	{
		~TaskHttpLogPage();
		void InitializeComponent();
		void OnNavigatedTo(winrt::Microsoft::UI::Xaml::Navigation::NavigationEventArgs const& args);
		void OnNavigatedFrom(winrt::Microsoft::UI::Xaml::Navigation::NavigationEventArgs const& args);

	private:
		void Refresh();
		void StopRefreshTimer() noexcept;
		winrt::OpenNet::ViewModels::TasksViewModel m_viewModel{ nullptr };
		winrt::Microsoft::UI::Xaml::DispatcherTimer m_timer{ nullptr };
		winrt::event_token m_tickToken{};
		std::atomic_bool m_isActive{};
		winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_entries{ nullptr };
	};
}

export namespace winrt::OpenNet::UI::Xaml::View::Pages::factory_implementation
{
	struct TaskHttpLogPage : TaskHttpLogPageT<TaskHttpLogPage, implementation::TaskHttpLogPage>
	{
	};
}
