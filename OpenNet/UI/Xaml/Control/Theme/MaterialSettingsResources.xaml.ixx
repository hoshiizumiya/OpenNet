export module winrt.OpenNet.UI.Xaml.Control.Theme.implementation.MaterialSettingsResources;

export import :Producer;

export namespace winrt::OpenNet::UI::Xaml::Control::Theme::implementation
{
    struct MaterialSettingsResources : MaterialSettingsResourcesT<MaterialSettingsResources>
    {
        MaterialSettingsResources();
    };
}
export namespace winrt::OpenNet::UI::Xaml::Control::Theme::factory_implementation
{
    struct MaterialSettingsResources : MaterialSettingsResourcesT<MaterialSettingsResources, implementation::MaterialSettingsResources> {};
}
