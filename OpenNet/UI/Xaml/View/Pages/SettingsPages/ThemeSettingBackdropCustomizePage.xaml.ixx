export module winrt.OpenNet.UI.Xaml.View.Pages.SettingsPages.implementation.ThemeSettingBackdropCustomizePage;

export import :Producer;

export namespace winrt::OpenNet::UI::Xaml::View::Pages::SettingsPages::implementation
{
    struct ThemeSettingBackdropCustomizePage : ThemeSettingBackdropCustomizePageT<ThemeSettingBackdropCustomizePage>
    {
        ThemeSettingBackdropCustomizePage();
        void TintOpacitySliderMaterialLoaded(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void LuminosityOpacitySliderMaterialLoaded(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void MaterialLoaded_249(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

        void Page_Loaded(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void BackdropValueChanged(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void BackdropValueChanged(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::Controls::ColorChangedEventArgs const& e);
        void BackdropValueChanged(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::Controls::Primitives::RangeBaseValueChangedEventArgs const& e);
        void MaterialControl_Loaded(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);

    private:
        void LoadFromSettings();
        void SaveToSettings();
        void SyncFromCurrentBackdrop();
        void ApplyToCurrentBackdrop();
        void UpdateMaterialControls();

        bool m_isUpdatingUI{ false };
        double m_luminosityOpacity{ 0.8 };
        double m_tintOpacity{ 0.8 };
        bool m_enableWhenInactive{ true };
    };
}

export namespace winrt::OpenNet::UI::Xaml::View::Pages::SettingsPages::factory_implementation
{
    struct ThemeSettingBackdropCustomizePage : ThemeSettingBackdropCustomizePageT<ThemeSettingBackdropCustomizePage, implementation::ThemeSettingBackdropCustomizePage>
    {
    };
}
