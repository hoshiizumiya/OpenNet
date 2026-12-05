module OpenNet.UI.Xaml.View.Pages.SettingsPageTag;

std::vector<SettingsPageTag>& SettingsPageTag::Registry()
{
	static std::vector<SettingsPageTag> registry;
	return registry;
}
