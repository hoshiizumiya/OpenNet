export module winrt.OpenNet.UI.Xaml.View.Windows.implementation.DevWindow;

export import :Producer;
import winrt_base;
import OpenNet.Helpers.WindowExBase;
import winrt.WinUI3Package;

export namespace winrt::OpenNet::UI::Xaml::View::Windows::implementation
{
	struct DevWindow : DevWindowT<DevWindow>, WindowExBase<DevWindow>
	{
		DevWindow();

		void Root_Loaded(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

		void OpenLiveGraphTestWindow_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		void TriggerXamlException_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		void SendAppNotify_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		winrt::fire_and_forget OpenOperationProgressDialog_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
	};
}

export namespace winrt::OpenNet::UI::Xaml::View::Windows::factory_implementation
{
	struct DevWindow : DevWindowT<DevWindow, implementation::DevWindow>
	{
	};
}
