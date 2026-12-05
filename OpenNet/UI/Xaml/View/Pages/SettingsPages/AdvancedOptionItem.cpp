import std;
import winrt_base;
import winrt.Microsoft.UI.Xaml;
import winrt.Windows.UI;

#include "AdvancedOptionItem.h"
#include "UI/Xaml/View/Pages/SettingsPages/AdvancedOptionItem.g.cpp"

namespace winrt::OpenNet::UI::Xaml::View::Pages::SettingsPages::implementation
{
	AdvancedOptionItem::AdvancedOptionItem(winrt::hstring optionName, winrt::hstring optionValue, bool isBoldOption)
		: m_name(optionName), m_value(optionValue), m_originalValue(optionValue), m_isBold(isBoldOption)
	{
	}

	winrt::Windows::UI::Text::FontWeight AdvancedOptionItem::FontWeight() const
	{
		if (m_isBold)
		{
			return winrt::Windows::UI::Text::FontWeights::Bold();
		}
		return winrt::Windows::UI::Text::FontWeights::Normal();
	}
}
