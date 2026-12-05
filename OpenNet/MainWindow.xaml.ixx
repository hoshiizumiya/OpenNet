module;
#include "ViewModels/MainViewModel.h"

export module winrt.OpenNet.implementation.MainWindow;

export import :Producer;
import winrt_base;
import winrt.OpenNet.UI.Xaml.View.Pages;
import winrt.OpenNet.UI.Xaml.View;
import OpenNet.Helpers.WindowExBase;

export namespace winrt::OpenNet::implementation
{
	struct MainWindow : MainWindowT<MainWindow>, WindowExBase<MainWindow>
	{
	public:
		MainWindow();
		void InitializeComponent();

		void InvertAppThemeButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
		// ViewModel (delegated to MainContentView)
		winrt::OpenNet::ViewModels::MainViewModel ViewModel();

		// Navigation (delegated to MainContentView)
		void Navigate(winrt::Windows::UI::Xaml::Interop::TypeName const& pageType);
		winrt::Windows::Foundation::IAsyncAction ShowAddTaskDialogAsync(
			winrt::hstring const& kind,
			winrt::hstring const& initialValue = {});

		// Event handlers (XAML wired)
		void AppTitleBar_BackRequested(winrt::Microsoft::UI::Xaml::Controls::TitleBar const&, winrt::Windows::Foundation::IInspectable const&);

		void Grid_Loaded(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
		void RootGrid_PointerPressed(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::Input::PointerRoutedEventArgs const& e);

		Microsoft::UI::Xaml::Visibility IsDebug();
	private:
		void InitWindowStyle();
		void UpdateBackgroundPlaybackState();
		void RootGridXamlRoot_Changed(winrt::Microsoft::UI::Xaml::XamlRoot sender, winrt::Microsoft::UI::Xaml::XamlRootChangedEventArgs args);
		winrt::event_token m_canGoBackChangedToken{};
		winrt::event_token m_appWindowChangedToken{};
	};
}

export namespace winrt::OpenNet::factory_implementation
{
	struct MainWindow : MainWindowT<MainWindow, implementation::MainWindow>
	{
	};
}
