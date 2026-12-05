import std;
import winrt_base;
import winrt.Microsoft.UI;
import winrt.Microsoft.UI.Xaml;
import winrt.Windows.Globalization;

#include "CultureOptions.h"
#include "Service/CultureOptions.g.cpp"


using namespace winrt;
using namespace winrt::Microsoft::UI::Xaml;

namespace winrt::OpenNet::Service::implementation
{
	hstring CultureOptions::CultureInfo()
	{
		throw hresult_not_implemented();
	}
	void CultureOptions::CultureInfo(hstring const& value)
	{
		throw hresult_not_implemented();
	}

}
