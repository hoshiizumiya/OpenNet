export module winrt.OpenNet.UI.Xaml.View.Pages.implementation.TaskFilesPage;

export import :Producer;
import std;
import winrt_base;
import winrt.OpenNet.ViewModels;
import winrt.XamlToolkit.Labs.WinUI;
import OpenNet.ViewModels.ObservableMixin;
import winrt.OpenNet.UI.Xaml.Control.Progress.Storage;

export namespace winrt::OpenNet::UI::Xaml::View::Pages::implementation
{
	struct TaskFilesPage : TaskFilesPageT<TaskFilesPage>, ::OpenNet::ViewModels::ObservableMixin<TaskFilesPage>
	{
		TaskFilesPage();
		~TaskFilesPage();
		winrt::OpenNet::ViewModels::DataTableSortViewModel SortState() const { return m_sortState; }
		void InitializeComponent();
		winrt::Windows::Foundation::Collections::IObservableVector<winrt::OpenNet::ViewModels::FileDisplayItem> FileTree() const { return m_fileItems; }

		void OnNavigatedTo(winrt::Microsoft::UI::Xaml::Navigation::NavigationEventArgs const& e);
		void OnNavigatedFrom(winrt::Microsoft::UI::Xaml::Navigation::NavigationEventArgs const& e);

		// ComboBox selection changed for file priority
		void FilePriority_SelectionChanged(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::Controls::SelectionChangedEventArgs const& args);
		void DataTable_Loaded(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
		void ColumnHeader_RightTapped(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::Input::RightTappedRoutedEventArgs const& args);
		void ColumnMenu_Opening(winrt::Windows::Foundation::IInspectable const& sender, winrt::Windows::Foundation::IInspectable const& args);
		void AutoSizeSelectedColumn_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		void AutoSizeAllColumns_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		void ColumnVisibility_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		void ResetColumns_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		void FileDataRow_Loaded(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		void FilesListView_RightTapped(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::Input::RightTappedRoutedEventArgs const& args);
		void FilesListView_DoubleTapped(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::Input::DoubleTappedRoutedEventArgs const& args);
		void FileContextMenu_Opening(winrt::Windows::Foundation::IInspectable const& sender, winrt::Windows::Foundation::IInspectable const& args);
		void OpenFile_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		void PlayFile_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		void OpenFileLocation_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		winrt::Windows::Foundation::IAsyncAction RenameFile_ClickAsync(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

	private:
		std::uint64_t m_memoryVisit{};
		winrt::OpenNet::ViewModels::TasksViewModel m_viewModel{ nullptr };
		winrt::weak_ref<winrt::OpenNet::ViewModels::TasksViewModel> m_navigationViewModel;
		winrt::event_token m_vmPropertyChangedToken{};

		winrt::Microsoft::UI::Xaml::DispatcherTimer m_refreshTimer{ nullptr };
		winrt::event_token m_timerTickToken{};
		std::atomic_bool m_isActive{};
		winrt::Windows::Foundation::Collections::IObservableVector<winrt::OpenNet::ViewModels::FileDisplayItem> m_fileItems{ nullptr };
		winrt::OpenNet::ViewModels::FileDisplayItem m_selectedFile{ nullptr };
		winrt::hstring m_displayedTaskKey;

		// Suppress priority change events during list refresh
		bool m_isRefreshing{ false };
		winrt::OpenNet::ViewModels::DataTableSortViewModel m_sortState{ L"Files" };
		winrt::XamlToolkit::Labs::WinUI::DataColumn m_contextColumn{ nullptr };

		void Unsubscribe();
		void Subscribe(winrt::OpenNet::ViewModels::TasksViewModel const& viewModel);
		void StartRefreshTimer();
		void ReleaseFileState();
		void StopRefreshTimer() noexcept;
		void OnViewModelPropertyChanged(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::Data::PropertyChangedEventArgs const& args);
		void RefreshFileList();
		void OnRefreshTimerTick(winrt::Windows::Foundation::IInspectable const& sender, winrt::Windows::Foundation::IInspectable const& args);
		void UpdateSortHeaders();
		void AutoSizeColumn(winrt::XamlToolkit::Labs::WinUI::DataColumn const& column);
		winrt::XamlToolkit::Labs::WinUI::DataColumn ColumnForTag(winrt::hstring const& tag);
		void SynchronizeFileRows();
		void SelectFileFromSource(winrt::Windows::Foundation::IInspectable const& source);

		struct SelectedFileContext
		{
			std::string taskId;
			int fileIndex{};
			std::filesystem::path relativePath;
			std::filesystem::path fullPath;
		};
		std::optional<SelectedFileContext> GetSelectedFileContext();
		bool LaunchSelectedFile(wchar_t const* verb);
	};
}

export namespace winrt::OpenNet::UI::Xaml::View::Pages::factory_implementation
{
	struct TaskFilesPage : TaskFilesPageT<TaskFilesPage, implementation::TaskFilesPage>
	{
	};
}
