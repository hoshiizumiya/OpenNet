module winrt.OpenNet.UI.Xaml.View.Dialog.implementation.AddRSSFeedDialog;

import std;
import winrt.Windows.Foundation;
import winrt_base;
import winrt.Microsoft.UI;
import winrt.Microsoft.UI.Xaml;
import OpenNet.Helpers.ThemeHelper;

using namespace winrt;
using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

namespace winrt::OpenNet::UI::Xaml::View::Dialog::implementation
{
	AddRSSFeedDialog::AddRSSFeedDialog()
	{
		this->Style(Application::Current().Resources().Lookup(winrt::box_value(L"DefaultContentDialogStyle")).as<Microsoft::UI::Xaml::Style>());
		RequestedTheme(::OpenNet::Helpers::ThemeHelper::RootTheme());
	}

	void AddRSSFeedDialog::OnPrimaryButtonClick(ContentDialog const& /*sender*/, ContentDialogButtonClickEventArgs const& args)
	{
		auto url = FeedUrlTextBox().Text();
		if (url.empty())
		{
			UrlErrorInfoBar().IsOpen(true);
			args.Cancel(true);
			return;
		}

		UrlErrorInfoBar().IsOpen(false);
		m_feedUrl = url;
		m_feedName = FeedNameTextBox().Text();
		m_feedSavePath = FeedSavePathTextBox().Text();
	}
}
