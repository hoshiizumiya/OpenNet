export module winrt.OpenNet.UI.Xaml.View.Pages.implementation.FilesPage;

export import :Producer;

export namespace winrt::OpenNet::UI::Xaml::View::Pages::implementation
{
    struct FilesPage : FilesPageT<FilesPage>
    {
        FilesPage();
    };
}

export namespace winrt::OpenNet::UI::Xaml::View::Pages::factory_implementation
{
    struct FilesPage : FilesPageT<FilesPage, implementation::FilesPage>
    {
    };
}
