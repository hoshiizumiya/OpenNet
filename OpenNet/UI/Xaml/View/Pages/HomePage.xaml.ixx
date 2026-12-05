export module winrt.OpenNet.UI.Xaml.View.Pages.implementation.HomePage;

export import :Producer;

export namespace winrt::OpenNet::UI::Xaml::View::Pages::implementation
{
	struct HomePage : HomePageT<HomePage>
	{
		HomePage();
	};
}

export namespace winrt::OpenNet::UI::Xaml::View::Pages::factory_implementation
{
	struct HomePage : HomePageT<HomePage, implementation::HomePage>
	{
	};
}
