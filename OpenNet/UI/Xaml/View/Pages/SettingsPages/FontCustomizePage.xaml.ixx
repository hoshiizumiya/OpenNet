module;
#include "UI/Xaml/Control/Theme/Typography.h"

export module winrt.OpenNet.UI.Xaml.View.Pages.SettingsPages.implementation.FontCustomizePage;

export import :Producer;

export namespace winrt::OpenNet::UI::Xaml::View::Pages::SettingsPages::implementation
{
    struct FontCustomizePage : FontCustomizePageT<FontCustomizePage>
    {
        FontCustomizePage();
        void Reset_Click(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
    };
}

export namespace winrt::OpenNet::UI::Xaml::View::Pages::SettingsPages::factory_implementation
{
    struct FontCustomizePage : FontCustomizePageT<FontCustomizePage, implementation::FontCustomizePage>
    {
    };
}
