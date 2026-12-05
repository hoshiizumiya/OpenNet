export module winrt.OpenNet.UI.Xaml.View.Windows.implementation.GuideWindow;

export import :Producer;
import OpenNet.Helpers.WindowExBase;
import winrt.OpenNet.UI.Xaml.View;

export namespace winrt::OpenNet::UI::Xaml::View::Windows::implementation
{
	struct GuideWindow : GuideWindowT<GuideWindow>, WindowExBase<GuideWindow>
	{
		GuideWindow();
		void InitializeComponent();
		void OnGuideCompleted(winrt::Windows::Foundation::IInspectable const&, winrt::Windows::Foundation::IInspectable const&);
	};
}

export namespace winrt::OpenNet::UI::Xaml::View::Windows::factory_implementation
{
	struct GuideWindow : GuideWindowT<GuideWindow, implementation::GuideWindow>
	{
	};
}
