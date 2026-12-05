export module winrt.OpenNet.UI.Xaml.View.Dialog.implementation.CloseToTrayDialog;

export import :Producer;

export namespace winrt::OpenNet::UI::Xaml::View::Dialog::implementation
{
    struct CloseToTrayDialog : CloseToTrayDialogT<CloseToTrayDialog>
    {
        CloseToTrayDialog();

        bool RememberChoice();
    };
}

export namespace winrt::OpenNet::UI::Xaml::View::Dialog::factory_implementation
{
    struct CloseToTrayDialog : CloseToTrayDialogT<CloseToTrayDialog, implementation::CloseToTrayDialog>
    {
    };
}
