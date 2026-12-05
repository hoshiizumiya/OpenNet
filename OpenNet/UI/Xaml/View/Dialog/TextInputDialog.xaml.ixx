export module winrt.OpenNet.UI.Xaml.View.Dialog.implementation.TextInputDialog;

export import :Producer;
import winrt_base;

export namespace winrt::OpenNet::UI::Xaml::View::Dialog::implementation
{
	struct TextInputDialog : TextInputDialogT<TextInputDialog>
	{
		TextInputDialog();
		void Configure(winrt::hstring const& title, winrt::hstring const& header, winrt::hstring const& text, winrt::hstring const& placeholder, winrt::hstring const& primaryButtonText, winrt::hstring const& closeButtonText, bool multiline);
		winrt::hstring InputText();
	};
}

export namespace winrt::OpenNet::UI::Xaml::View::Dialog::factory_implementation
{
	struct TextInputDialog : TextInputDialogT<TextInputDialog, implementation::TextInputDialog>
	{
	};
}
