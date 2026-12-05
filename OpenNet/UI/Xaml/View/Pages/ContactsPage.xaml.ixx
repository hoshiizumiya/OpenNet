export module winrt.OpenNet.UI.Xaml.View.Pages.implementation.ContactsPage;

export import :Producer;

export namespace winrt::OpenNet::UI::Xaml::View::Pages::implementation
{
    struct ContactsPage : ContactsPageT<ContactsPage>
    {
        ContactsPage();

    };
}

export namespace winrt::OpenNet::UI::Xaml::View::Pages::factory_implementation
{
    struct ContactsPage : ContactsPageT<ContactsPage, implementation::ContactsPage>
    {
    };
}
