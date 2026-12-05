module;
// 解析 BitmapImage 的构造函数实现
// 用于解析字符串为整数
#include <Shlwapi.h>   // UrlCreateFromPathW

#include <windows.h>

#include "UI/Xaml/Control/Theme/MaterialSwitch.h"

module winrt.OpenNet.UI.Xaml.View.Pages.SettingsPages.implementation.SettingsPage;

import OpenNet.Service.Update.UpdateService;
import OpenNet.UI.Xaml.View.Pages.SettingsPageTag;
import std;
import OpenNet.Helpers.PageMemoryDiagnostics;
import winrt.OpenNet.UI.Xaml.View.Pages;
import winrt_base;
import winrt.Microsoft.UI;
import winrt.WinUI.LiquidGlass;
import winrt.Windows.Foundation;
import winrt.Windows.UI.Xaml.Interop;
import winrt.XamlToolkit.Labs.WinUI;
import winrt.XamlToolkit.WinUI;
import OpenNet.Core.Utils.Message;
import winrt.OpenNet.UI.Xaml.Control.Theme;
import OpenNet.Core.AppSettingsDatabase;
import OpenNet.Core.Setting.LocalSetting;
import OpenNet.Core.Setting.SettingKeys;
import OpenNet.Helpers.ThemeHelper;
import OpenNet.Helpers.MaterialTheme;
import OpenNet.Helpers.WindowHelper;
import winrt.Windows.UI;
import winrt.Windows.System;
import winrt.Microsoft.UI.Xaml.Media.Imaging;
import winrt.Microsoft.UI.Xaml.Media.Animation;
import winrt.Microsoft.UI.Dispatching;
import winrt.Microsoft.Windows.Storage;
import winrt.Microsoft.Windows.AppLifecycle;
import winrt.Microsoft.Windows.Globalization;
import winrtplus_coroutine;

using namespace winrt;
using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;
using namespace winrt::Microsoft::UI::Xaml::Media;
using namespace winrt::Microsoft::UI::Xaml::Media::Imaging;
using namespace winrt::Microsoft::UI::Xaml::Media::Animation;
using namespace ::winrt::Windows::Globalization;
using namespace Microsoft::Windows::ApplicationModel::Resources;
using namespace winrt::Windows::Foundation::Collections;

namespace winrt::OpenNet::UI::Xaml::View::Pages::SettingsPages::implementation
{
	static SettingsPageTagRegister<SettingsPage> s_tags{
		L"general", L"SettingsGeneralSearchTags" };
	namespace
	{
		winrt::hstring CurrentLocalDateTimeText()
		{
			SYSTEMTIME value{};
			::GetLocalTime(&value);
			return winrt::hstring{ std::format(
				L"{:04}-{:02}-{:02} {:02}:{:02}",
				value.wYear,
				value.wMonth,
				value.wDay,
				value.wHour,
				value.wMinute) };
		}
	}

	winrt::Microsoft::UI::Xaml::Controls::Primitives::ButtonBase SettingsPage::CreateRestartActionButton(std::int32_t material)
	{
		winrt::Microsoft::UI::Xaml::Controls::Button button = material == 1
			? winrt::WinUI::LiquidGlass::LiquidGlassButton().as<winrt::Microsoft::UI::Xaml::Controls::Button>()
			: winrt::Microsoft::UI::Xaml::Controls::Button{};
		// MRT addresses XAML property resources through a slash-separated path.
		button.Content(winrt::box_value(ResourceGetString(L"RestartToApplyLanguageButton/Content")));
		button.Click([weak = get_weak()](auto const& sender, auto const& args)
		{
			if (auto self = weak.get()) self->RestartToApplyLanguage_Click(sender, args);
		});
		if (material == 1) winrt::OpenNet::UI::Xaml::Control::Theme::MaterialControlState::SetIsManaged(button, true);
		return button;
	}

	// 正确定义类静态成员（不要使用文件作用域的 static 关键字）
	SettingsPage* SettingsPage::s_current = nullptr;

	SettingsPage::SettingsPage()
	{
		s_current = this;
		m_dispatcher = winrt::Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread();

		// Defer all UI element initialization to Loaded event per C++/WinRT guidelines
		Loaded([this](IInspectable const& sender, RoutedEventArgs const& e)
		{
			m_loadAction = OnSettingsPageLoadedAsync(sender, e);
		});

	}
	SettingsPage::~SettingsPage()
	{
		if (m_loadAction)
		{
			m_loadAction.Cancel();
			m_loadAction = nullptr;
		}
		if (m_updateCheckAction)
		{
			m_updateCheckAction.Cancel();
			m_updateCheckAction = nullptr;
		}
		if (m_updateLaunchAction)
		{
			m_updateLaunchAction.Cancel();
			m_updateLaunchAction = nullptr;
		}
		if (s_current == this)
		{
			s_current = nullptr;
		}
	}
	std::int32_t SettingsPage::MaterialStyleIndex() const
	{
		return static_cast<std::int32_t>(::OpenNet::Helpers::MaterialTheme::Current());
	}

	void SettingsPage::SoftLanguageCombobox_SelectionChanged(winrt::Windows::Foundation::IInspectable const& sender, Microsoft::UI::Xaml::Controls::SelectionChangedEventArgs const& /*args*/)
	{
		auto combo = sender.try_as<ComboBox>();
		if (!combo) return;

		auto idx = combo.SelectedIndex();
		if (idx < 0) return;

		// Read the ComboBoxItem.Tag as the language tag (we stored it as boxed hstring)
		winrt::hstring target;
		auto sel = combo.SelectedItem().try_as<ComboBoxItem>();
		if (sel)
		{
			auto boxed = sel.Tag();
			if (boxed)
			{
				// Tag was stored as boxed hstring
				target = unbox_value_or<hstring>(boxed, hstring(L""));
			}
		}

		// Show/Hide restart banner depending on if it differs from initial
		m_pendingLanguageOverride = target;
		m_hasPendingLangChange = (m_pendingLanguageOverride != m_initialLanguageOverride);
		RestartLanguageInfoBar().IsOpen(m_hasPendingLangChange);

		// Map empty tag to auto behavior (follow system)
		if (target.empty())
		{
			// Apply override with empty string to follow system
			ApplicationLanguages::PrimaryLanguageOverride(L"");
			return;
		}

		// If already set, no-op
		if (ApplicationLanguages::PrimaryLanguageOverride() == target)
		{
			return;
		}

		// Apply language override
		ApplicationLanguages::PrimaryLanguageOverride(target);

		// Don't restart automatically; let user choose via InfoBar, there may cause task stop or data loss...
		// Recreate main window to reload XAML resources with new language
		// This way is not work, because the app must close.
		//auto oldWindow = ::OpenNet::Helpers::WinUIWindowHelper::WindowHelper::GetWindowForElement(*this);
		//auto newWindow = winrt::make<winrt::OpenNet::implementation::MainWindow>();
		//::OpenNet::Helpers::WinUIWindowHelper::WindowHelper::TrackWindow(newWindow);
		//oldWindow.Close();
		//newWindow.Activate();
		//winrt::Microsoft::Windows::AppLifecycle::AppInstance::Restart(L"/safemode");

		//Future : use json/xml to define language option to aviod can not change back.
	}

	void SettingsPage::RestartToApplyLanguage_Click(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&)
	{
		winrt::Microsoft::Windows::AppLifecycle::AppInstance::Restart(L"");
	}

	SettingsPage* SettingsPage::Current()
	{
		return s_current;
	}

	void SettingsPage::SoftBackgroundCombobox_SelectionChanged(winrt::Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::Controls::SelectionChangedEventArgs const&)
	{
		// No-op placeholder
	}

	void SettingsPage::StartPageCombobox_SelectionChanged(winrt::Windows::Foundation::IInspectable const&, Microsoft::UI::Xaml::Controls::SelectionChangedEventArgs const&)
	{
		if (m_isStartPageLoading)
			return;

		auto combo = StartPageCombobox();

		auto sel = combo.SelectedItem().try_as<ComboBoxItem>();
		if (!sel) return;

		if (!sel.Tag()) return;
		auto const pageType = sel.Tag().as<winrt::Windows::UI::Xaml::Interop::TypeName>();

		try
		{
			auto localSettings = winrt::Microsoft::Windows::Storage::ApplicationData::GetDefault().LocalSettings();
			localSettings.Values().Insert(L"StartPage", box_value(pageType.Name));
		}
		catch (...)
		{
		}
	}

	void SettingsPage::themeMode_SelectionChanged(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::Controls::SelectionChangedEventArgs const& /*e*/)
	{
		// Read selected theme from ComboBoxItem.Tag
		hstring tag;
		if (auto combo = sender.try_as<ComboBox>())
		{
			if (auto sel = combo.SelectedItem().try_as<ComboBoxItem>())
			{
				auto boxed = sel.Tag();
				if (boxed) tag = unbox_value_or<hstring>(boxed, L"");
			}
		}

		if (tag.empty()) return;

		// Convert tag to ElementTheme
		ElementTheme desired = ElementTheme::Default;
		if (tag == L"Light") desired = ElementTheme::Light;
		else if (tag == L"Dark") desired = ElementTheme::Dark;
		else desired = ElementTheme::Default;

		// Update and persist the theme. ThemeHelper refreshes every tracked
		// native Window and WindowEx content root.
		::OpenNet::Helpers::ThemeHelper::RootTheme(desired);
	}

	void SettingsPage::GuiRefreshIntervalBox_ValueChanged(
		NumberBox const& sender,
		NumberBoxValueChangedEventArgs const&)
	{
		if (m_isRefreshIntervalLoading || std::isnan(sender.Value()))
			return;
		auto const value = std::clamp<std::int64_t>(
			static_cast<std::int64_t>(sender.Value()), 100, 60000);
		if (sender.Value() != static_cast<double>(value))
			sender.Value(static_cast<double>(value));
		auto& database = ::OpenNet::Core::AppSettingsDatabase::Instance();
		database.Initialize();
		database.SetInt("ui", "refresh_interval_ms", value);
	}

	void SettingsPage::MemoryDiagnosticsSwitch_Toggled(IInspectable const& sender, RoutedEventArgs const&)
	{
		::OpenNet::UI::PrepareMaterialSwitchEvent(sender);
		if (m_isMemoryDiagnosticsLoading) return;
		if (!::OpenNet::UI::IsMaterialSwitch(sender)) return;
		auto& database = ::OpenNet::Core::AppSettingsDatabase::Instance();
		database.Initialize();
		database.SetBool("ui", "memory_diagnostics_enabled", ::OpenNet::UI::ReadMaterialSwitch(sender));
		::OpenNet::Helpers::PageMemoryDiagnostics::SetEnabled(::OpenNet::UI::ReadMaterialSwitch(sender));
	}

	winrt::Windows::Foundation::IAsyncAction SettingsPage::SetDesktopBackground()
	{
		// 在 UI 线程获取控件引用（调用者已确保在 UI 线程）
		auto img = DesktopBackgroundImage();
		auto border = DesktopBackgroundBorder();

		// 切换到后台线程执行所有 Windows API 调用和阻塞操作
		co_await winrt::resume_background();

		try
		{
			// ========== 后台线程执行：获取壁纸路径 ==========
			WCHAR wallpaperPathBuf[MAX_PATH]{};
			std::wstring wallpaperPath;
			bool hasWallpaper = false;

			if (SystemParametersInfoW(SPI_GETDESKWALLPAPER, MAX_PATH, wallpaperPathBuf, 0))
			{
				wallpaperPath = wallpaperPathBuf;

				// 判断文件是否存在
				if (!wallpaperPath.empty())
				{
					auto attrs = GetFileAttributesW(wallpaperPath.c_str());
					if (attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY))
					{
						hasWallpaper = true;
					}
				}
			}

			// 如果有壁纸，构造 URI（URL 编码）
			std::wstring imageUri;
			if (hasWallpaper)
			{
				constexpr DWORD kMaxUrlLen = 2083;
				WCHAR encodedUrl[kMaxUrlLen]{};
				DWORD urlLen = kMaxUrlLen;
				HRESULT hr = UrlCreateFromPathW(wallpaperPath.c_str(), encodedUrl, &urlLen, 0);
				if (SUCCEEDED(hr))
				{
					imageUri = encodedUrl;
				}
				else
				{
					// Fallback: manual construction
					imageUri = L"file:///" + wallpaperPath;
					std::replace(imageUri.begin(), imageUri.end(), L'\\', L'/');
				}
			}

			// ========== 后台线程执行：读取纯色背景（备选方案） ==========
			std::wstring colorString;
			WCHAR colorBuf[128]{};
			DWORD bufSize = sizeof(colorBuf);
			LSTATUS status = RegGetValueW(HKEY_CURRENT_USER,
										  L"Control Panel\\Colors",
										  L"Background",
										  RRF_RT_REG_SZ,
										  nullptr,
										  colorBuf,
										  &bufSize);
			if (status == ERROR_SUCCESS)
			{
				colorString = colorBuf;
			}

			// ========== 回到 UI 线程更新控件 ==========
			co_await winrtplus::resume_foreground(m_dispatcher);

			// 优先设置壁纸（如果获取成功）
			if (hasWallpaper && img)
			{
				try
				{
					BitmapImage bitmap;
					bitmap.ImageFailed([](winrt::Windows::Foundation::IInspectable const&,
										  winrt::Microsoft::UI::Xaml::ExceptionRoutedEventArgs const& args)
					{
						OutputDebugStringW((L"SetDesktopBackground ImageFailed: " + args.ErrorMessage() + L"\n").c_str());
					});
					bitmap.UriSource(winrt::Windows::Foundation::Uri{ imageUri });
					img.Source(bitmap);
					OutputDebugStringW(L"壁纸已更改！\n");
					co_return;
				}
				catch (...)
				{
					OutputDebugStringW(L"SetDesktopBackground: BitmapImage creation failed\n");
				}
			}

			// 如果没有壁纸或加载失败，尝试设置纯色背景
			if (!colorString.empty() && border)
			{
				int r = 0, g = 0, b = 0;
				std::wistringstream iss(colorString);
				if ((iss >> r >> g >> b))
				{
					::winrt::Windows::UI::Color color{};
					color.A = 255;
					color.R = static_cast<uint8_t>(std::clamp(r, 0, 255));
					color.G = static_cast<uint8_t>(std::clamp(g, 0, 255));
					color.B = static_cast<uint8_t>(std::clamp(b, 0, 255));

					auto brush = SolidColorBrush(color);
					border.Background(brush);
					OutputDebugStringW(L"纯色背景已设置！\n");
				}
			}
		}
		catch (...)
		{
			OutputDebugStringW(L"SetDesktopBackground: Unexpected exception\n");
		}

		co_return;
	}

	winrt::Windows::Foundation::IAsyncAction SettingsPage::OnSettingsPageLoadedAsync(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e)
	{
		auto weak = get_weak();

		// ========== 后台线程：执行所有非 UI 操作 ==========
		co_await winrt::resume_background();

		try
		{
			m_initialLanguageOverride = ApplicationLanguages::PrimaryLanguageOverride();

			if (m_initialLanguageOverride.empty())
			{
				OutputDebugStringW(L"PrimaryLanguageOverride is empty(NOT SET)\n");
			}
		}
		catch (const winrt::hresult_error& e)
		{
#ifdef _DEBUG
			std::wstring msg = L"WinRT Exception: ";
			msg += e.message().c_str();
			msg += L"\n";
			OutputDebugStringW(msg.c_str());
#endif
		}
#ifdef _DEBUG
		OutputDebugStringW((m_initialLanguageOverride + L"\n").c_str());
#endif

		// ========== 回到 UI 线程：执行所有 UI 初始化 ==========
		co_await winrtplus::resume_foreground(m_dispatcher);

		auto strong = weak.get();
		if (!strong) co_return;

		try
		{
			(void)ViewModel().LoadServerEndpointsAsync();
			// Initialize SoftLanguageCombobox with supported languages
			if (auto comboLang = SoftLanguageCombobox())
			{
				comboLang.Items().Clear();

				// App clearfies languages
				auto supported = winrt::Microsoft::Windows::Globalization::ApplicationLanguages::ManifestLanguages();
				int32_t index = 0;
				int32_t selectedIndex = 0;

				auto autoItem = ComboBoxItem();

				autoItem.Content(box_value(ResourceGetString(L"ViewComboBoxSystemLang")));
				autoItem.Tag(box_value(hstring(L"")));
				comboLang.Items().Append(autoItem);
				index = 1;

				for (auto const& langTag : supported)
				{
					winrt::Windows::Globalization::Language lang{ langTag };
					auto display = lang.NativeName() + L" (" + lang.DisplayName() + L")";
					auto item = ComboBoxItem();
					item.Content(box_value(display));
					item.Tag(box_value(langTag));
					comboLang.Items().Append(item);

					if (ApplicationLanguages::PrimaryLanguageOverride() == langTag)
					{
						selectedIndex = index;
					}
					++index;
				}

				auto current = ApplicationLanguages::PrimaryLanguageOverride();
				comboLang.SelectedIndex(current.empty() ? 0 : selectedIndex);
			}

			co_await SetDesktopBackground();

			m_hasPendingLangChange = false;
			if (auto infoBar = RestartLanguageInfoBar())
			{
				infoBar.IsOpen(false);
			}

			m_isRefreshIntervalLoading = true;
			{
				auto& database =
					::OpenNet::Core::AppSettingsDatabase::Instance();
				database.Initialize();
				m_isMemoryDiagnosticsLoading = true;
				MemoryDiagnosticsSwitch().IsOn(database.GetBool("ui", "memory_diagnostics_enabled").value_or(false));
				m_isMemoryDiagnosticsLoading = false;
				GuiRefreshIntervalBox().Value(static_cast<double>(
					std::clamp<std::int64_t>(
						database.GetInt("ui", "refresh_interval_ms")
						.value_or(1000),
						100,
						60000)));
			}
			m_isRefreshIntervalLoading = false;

			// Load current theme from ThemeHelper
			ElementTheme currentTheme = ::OpenNet::Helpers::ThemeHelper::RootTheme();

			// Set ComboBox selection based on saved theme
			if (auto combo = themeMode())
			{
				switch (currentTheme)
				{
					case ElementTheme::Light:  combo.SelectedIndex(0); break;
					case ElementTheme::Dark:   combo.SelectedIndex(1); break;
					default:                   combo.SelectedIndex(2); break;
				}
			}

			// Load saved start page and set ComboBox selection
			{
				m_isStartPageLoading = true;
				winrt::hstring savedPageName = xaml_typename<winrt::OpenNet::UI::Xaml::View::Pages::TasksPage>().Name;
				try
				{
					auto localSettings = winrt::Microsoft::Windows::Storage::ApplicationData::GetDefault().LocalSettings();
					auto values = localSettings.Values();
					if (values.HasKey(L"StartPage"))
					{
						savedPageName = unbox_value_or<hstring>(values.Lookup(L"StartPage"), savedPageName);
					}
					if (!savedPageName.starts_with(L"OpenNet.UI.Xaml.View.Pages."))
					{
						savedPageName = xaml_typename<winrt::OpenNet::UI::Xaml::View::Pages::TasksPage>().Name;
					}
				}
				catch (...)
				{
					savedPageName = xaml_typename<winrt::OpenNet::UI::Xaml::View::Pages::TasksPage>().Name;
				}

				if (auto combo = StartPageCombobox())
				{
					for (int32_t i = 0; i < static_cast<int32_t>(combo.Items().Size()); ++i)
					{
						if (auto item = combo.Items().GetAt(i).try_as<ComboBoxItem>())
						{
							if (item.Tag() && item.Tag().as<winrt::Windows::UI::Xaml::Interop::TypeName>().Name == savedPageName)
							{
								combo.SelectedIndex(i);
								break;
							}
						}
					}
				}
				m_isStartPageLoading = false;
			}

			m_isInitializingUpdateSettings = true;
			bool const autoCheck =
				::OpenNet::Core::Setting::LocalSetting::Get<bool>(
					::OpenNet::Core::Setting::SettingKeys::AutoCheckUpdate,
					true);
			AutoCheckUpdateCheckbox().IsChecked(autoCheck);
			UpdateStatusControl().LastUpdateCheckDate(
				::OpenNet::Core::Setting::LocalSetting::Get<hstring>(
					::OpenNet::Core::Setting::SettingKeys::LastUpdateCheckDate,
					L"Never"));
			m_isInitializingUpdateSettings = false;

			if (autoCheck)
			{
				m_updateCheckAction = CheckForUpdatesAsync(false);
			}
		}
		catch (...)
		{
		}

		m_loadAction = nullptr;
		co_return;
	}

	void SettingsPage::AppUpdateCheckButton_Click(
		winrt::Windows::Foundation::IInspectable const&,
		winrt::Microsoft::UI::Xaml::RoutedEventArgs const&)
	{
		if (!m_isCheckingForUpdate)
		{
			m_updateCheckAction = CheckForUpdatesAsync(true);
		}
	}

	void SettingsPage::UpdateStatusControl_Click(
		winrt::Windows::Foundation::IInspectable const&,
		winrt::Microsoft::UI::Xaml::RoutedEventArgs const&)
	{
		m_updateLaunchAction = LaunchAvailableUpdateAsync();
	}

	void SettingsPage::AutoCheckUpdateCheckbox_Checked(
		winrt::Windows::Foundation::IInspectable const&,
		winrt::Microsoft::UI::Xaml::RoutedEventArgs const&)
	{
		if (!m_isInitializingUpdateSettings)
		{
			::OpenNet::Core::Setting::LocalSetting::Set(
				::OpenNet::Core::Setting::SettingKeys::AutoCheckUpdate,
				true);
		}
	}

	void SettingsPage::AutoCheckUpdateCheckbox_Unchecked(
		winrt::Windows::Foundation::IInspectable const&,
		winrt::Microsoft::UI::Xaml::RoutedEventArgs const&)
	{
		if (!m_isInitializingUpdateSettings)
		{
			::OpenNet::Core::Setting::LocalSetting::Set(
				::OpenNet::Core::Setting::SettingKeys::AutoCheckUpdate,
				false);
		}
	}

	winrt::Windows::Foundation::IAsyncAction SettingsPage::CheckForUpdatesAsync(
		bool showSuccess)
	{
		auto weak = get_weak();
		m_isCheckingForUpdate = true;
		AppUpdateCheckButton().IsEnabled(false);
		AppUpdateCheckButton().Content(box_value(ResourceGetString(L"ViewSettingsPageCheckingForUpdates")));
		AppUpdateStatusInfoBar().IsOpen(false);

		auto result =
			std::make_shared<::OpenNet::Service::Update::CheckUpdateResult>();
		co_await m_updateService.CheckUpdateAsync(result);

		auto strong = weak.get();
		if (!strong)
		{
			co_return;
		}

		m_isCheckingForUpdate = false;
		AppUpdateCheckButton().IsEnabled(true);
		AppUpdateCheckButton().Content(box_value(ResourceGetString(L"ViewSettingsPageCheckUpdate")));
		m_updateResult = result;

		using ::OpenNet::Service::Update::CheckUpdateResultKind;
		if (result->Kind == CheckUpdateResultKind::UpdateAvailable
			|| result->Kind == CheckUpdateResultKind::AlreadyUpdated)
		{
			auto const checkedAt = CurrentLocalDateTimeText();
			UpdateStatusControl().LastUpdateCheckDate(checkedAt);
			::OpenNet::Core::Setting::LocalSetting::Set(
				::OpenNet::Core::Setting::SettingKeys::LastUpdateCheckDate,
				checkedAt);
		}

		switch (result->Kind)
		{
			case CheckUpdateResultKind::UpdateAvailable:
				UpdateStatusControl().IsUpdateAvailable(true);
				UpdateStatusControl().UpdateAvailableVersion(result->Package.Version);
				AppUpdateStatusInfoBar().Title(ResourceGetString(L"ViewSettingsPageUpdateAvailable"));
				AppUpdateStatusInfoBar().Message(
					result->Package.ReleaseNotes.empty()
					? hstring{ L"Select the update card to open the preferred download mirror." }
				: result->Package.ReleaseNotes);
				AppUpdateStatusInfoBar().Severity(InfoBarSeverity::Success);
				AppUpdateStatusInfoBar().IsOpen(true);
				break;

			case CheckUpdateResultKind::AlreadyUpdated:
			{
				UpdateStatusControl().IsUpdateAvailable(false);
				UpdateStatusControl().UpdateAvailableVersion(L"");
				UpdateStatusControl().UpdateNotAvailableTitle(
					box_value(ResourceGetString(L"ViewSettingsPageUpToDate")));
				if (showSuccess)
				{
					AppUpdateStatusInfoBar().Title(ResourceGetString(L"ViewSettingsPageUpToDate"));
					AppUpdateStatusInfoBar().Message(ResourceGetString(L"ViewSettingsPageNoNewerRelease"));
					AppUpdateStatusInfoBar().Severity(InfoBarSeverity::Informational);
					AppUpdateStatusInfoBar().IsOpen(true);
				}
				break;
			}

			default:
				UpdateStatusControl().IsUpdateAvailable(false);
				UpdateStatusControl().UpdateNotAvailableTitle(
					box_value(ResourceGetString(L"ViewSettingsPageUnableToCheckUpdates")));
				AppUpdateStatusInfoBar().Title(ResourceGetString(L"ViewSettingsPageUpdateCheckFailed"));
				AppUpdateStatusInfoBar().Message(
					result->ErrorMessage.empty()
					? ResourceGetString(L"ViewSettingsPageInvalidUpdateResponse")
					: result->ErrorMessage);
				AppUpdateStatusInfoBar().Severity(InfoBarSeverity::Error);
				AppUpdateStatusInfoBar().IsOpen(true);
				break;
		}

		m_updateCheckAction = nullptr;
	}

	winrt::Windows::Foundation::IAsyncAction SettingsPage::LaunchAvailableUpdateAsync()
	{
		if (!m_updateResult)
		{
			co_return;
		}

		if (!co_await m_updateService.TriggerUpdateAsync(*m_updateResult))
		{
			AppUpdateStatusInfoBar().Title(ResourceGetString(L"ViewSettingsPageUnableToOpenUpdate"));
			AppUpdateStatusInfoBar().Message(ResourceGetString(L"ViewSettingsPageNoValidUpdateMirror"));
			AppUpdateStatusInfoBar().Severity(InfoBarSeverity::Error);
			AppUpdateStatusInfoBar().IsOpen(true);
		}
		m_updateLaunchAction = nullptr;
	}
}
