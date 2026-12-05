module winrt.OpenNet.UI.Xaml.View.Dialog.implementation.CloseToTrayDialog;

import std;
import winrt.Windows.Foundation;
import winrt_base;
import winrt.Microsoft.UI;
import OpenNet.Helpers.ThemeHelper;
import winrt.Microsoft.UI.Xaml;

using namespace winrt;
using namespace winrt::Microsoft::UI::Xaml;

namespace winrt::OpenNet::UI::Xaml::View::Dialog::implementation
{
	CloseToTrayDialog::CloseToTrayDialog()
	{
		this->Style(Application::Current().Resources().Lookup(winrt::box_value(L"DefaultContentDialogStyle")).as<Microsoft::UI::Xaml::Style>());
		RequestedTheme(::OpenNet::Helpers::ThemeHelper::RootTheme());
	}

	bool CloseToTrayDialog::RememberChoice()
	{
		return ChkRemember().IsChecked().GetBoolean();
	}
}