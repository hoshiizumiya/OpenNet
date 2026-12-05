export module winrt.OpenNet.UI.Xaml.View.Pages.implementation.ServersPage;

export import :Producer;

export namespace winrt::OpenNet::UI::Xaml::View::Pages::implementation
{
	struct ServersPage : ServersPageT<ServersPage>
	{
		ServersPage();
	};
}

export namespace winrt::OpenNet::UI::Xaml::View::Pages::factory_implementation
{
	struct ServersPage : ServersPageT<ServersPage, implementation::ServersPage>
	{
	};
}
