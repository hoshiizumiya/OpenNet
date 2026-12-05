export module OpenNet.UI.Xaml.View.Pages.SettingsPageTag;

import std;
import winrt_base;

export struct SettingsPageTag
{
	std::wstring_view TypeName;
	std::wstring_view Route;
	std::wstring_view TagsResourceKey;

	static std::vector<SettingsPageTag>& Registry();
};

export template<typename PageImplementation>
struct SettingsPageTagRegister
{
	SettingsPageTagRegister(
		std::wstring_view const route,
		std::wstring_view const tagsResourceKey)
	{
		SettingsPageTag::Registry().push_back({
			winrt::name_of<typename PageImplementation::class_type>(),
			route,
			tagsResourceKey });
	}
};
