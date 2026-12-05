module;
#include "UI/Xaml/Control/Theme/Typography.h"

module winrt.OpenNet.UI.Xaml.View.Pages.SettingsPages.implementation.FontCustomizePage;

import std;
import winrt_base;
import winrt.Microsoft.UI;
import winrt.Microsoft.UI.Xaml;
import winrt.Windows.Foundation;

using namespace winrt;
using namespace winrt::Microsoft::UI::Xaml;

namespace winrt::OpenNet::UI::Xaml::View::Pages::SettingsPages::implementation
{
	FontCustomizePage::FontCustomizePage()
	{
		InitializeComponent();
	}
	void FontCustomizePage::Reset_Click(Windows::Foundation::IInspectable const&, RoutedEventArgs const&)
	{
		winrt::OpenNet::UI::Xaml::Control::Theme::implementation::Typography::Current().Scale(1.0);
	}
}
