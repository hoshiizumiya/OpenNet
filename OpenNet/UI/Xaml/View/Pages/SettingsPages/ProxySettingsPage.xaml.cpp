module;
#include "UI/Xaml/Control/Theme/MaterialSwitch.h"

module winrt.OpenNet.UI.Xaml.View.Pages.SettingsPages.implementation.ProxySettingsPage;

import OpenNet.UI.Xaml.View.Pages.SettingsPageTag;
import std;
import winrt_base;
import winrt.Microsoft.UI;
import winrt.WinUI.LiquidGlass;
import winrt.Windows.Foundation;
import winrt.Windows.UI.Xaml.Interop;
import OpenNet.Core.P2PManager;
import OpenNet.Core.Setting.LocalSetting;
import OpenNet.Core.Setting.SettingKeys;
import OpenNet.Core.TorrentSettings;
import OpenNet.Core.Utils.Message;
import winrt.Microsoft.UI.Xaml.Controls;
import winrt.Windows.System;

using namespace winrt;
using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;
using namespace winrt::Windows::Foundation;
using ::OpenNet::Core::ProxyType;
using ::OpenNet::Core::TorrentSettings;
using ::OpenNet::Core::TorrentSettingsManager;
using ::OpenNet::Core::Setting::LocalSetting;
using ::OpenNet::Core::Setting::SettingKeys::PublicIpUseSystemProxy;

namespace
{
	auto ProxyFields(TorrentSettings const& s)
	{
		return std::tie(s.proxyType, s.proxyHostname, s.proxyPort, s.proxyUsername,
						s.proxyPassword, s.proxyPeerConnections, s.proxyTrackerConnections,
						s.proxySendHostInConnect, s.enableI2p, s.i2pHostname, s.i2pPort,
						s.allowI2pMixed, s.i2pInboundQuantity, s.i2pOutboundQuantity,
						s.i2pInboundLength, s.i2pOutboundLength, s.i2pInboundLengthVariance,
						s.i2pOutboundLengthVariance);
	}

	std::string ReadHost(hstring const& value)
	{
		auto const text = std::wstring_view{ value };
		auto const first = text.find_first_not_of(L" \t\r\n");
		if (first == std::wstring_view::npos)
			return {};
		auto const last = text.find_last_not_of(L" \t\r\n");
		return winrt::to_string(text.substr(first, last - first + 1));
	}

	bool IsValidEndpoint(std::string const& host, double port)
	{
		return !host.empty() && host.find_first_of(" \t\r\n") == std::string::npos
			&& port >= 1 && port <= 65535 && std::trunc(port) == port;
	}

	int ReadNumber(double value, int previous)
	{
		return std::isfinite(value) ? static_cast<int>(value) : previous;
	}
}

namespace winrt::OpenNet::UI::Xaml::View::Pages::SettingsPages::implementation
{
	static SettingsPageTagRegister<ProxySettingsPage> s_tags{
		L"proxy", L"SettingsProxySearchTags" };

	ProxySettingsPage::ProxySettingsPage()
	{
		InitializeComponent();
		Loaded([this](IInspectable const&, RoutedEventArgs const&)
		{
			LoadSettings();
		});
	}

	void ProxySettingsPage::LoadSettings()
	{
		auto& manager = TorrentSettingsManager::Instance();
		manager.Load();
		auto const s = manager.Get();
		m_loading = true;
		PublicIpUseSystemProxyToggle().IsOn(LocalSetting::Get<bool>(PublicIpUseSystemProxy));
		ProxyTypeComboBox().SelectedIndex(static_cast<int>(s.proxyType));
		ProxyHostnameTextBox().Text(winrt::to_hstring(s.proxyHostname));
		ProxyPortNumberBox().Value(s.proxyPort);
		ProxyUsernameTextBox().Text(winrt::to_hstring(s.proxyUsername));
		ProxyPasswordBox().Password(winrt::to_hstring(s.proxyPassword));
		ProxyPeerConnectionsToggle().IsOn(s.proxyPeerConnections);
		ProxyTrackerConnectionsToggle().IsOn(s.proxyTrackerConnections);
		ProxySendHostInConnectToggle().IsOn(s.proxySendHostInConnect);
		EnableI2pToggle().IsOn(s.enableI2p);
		I2pHostnameTextBox().Text(winrt::to_hstring(s.i2pHostname));
		I2pPortNumberBox().Value(s.i2pPort);
		AllowI2pMixedToggle().IsOn(s.allowI2pMixed);
		I2pInboundQuantityNumberBox().Value(s.i2pInboundQuantity);
		I2pOutboundQuantityNumberBox().Value(s.i2pOutboundQuantity);
		I2pInboundLengthNumberBox().Value(s.i2pInboundLength);
		I2pOutboundLengthNumberBox().Value(s.i2pOutboundLength);
		I2pInboundVarianceNumberBox().Value(s.i2pInboundLengthVariance);
		I2pOutboundVarianceNumberBox().Value(s.i2pOutboundLengthVariance);
		m_loading = false;
	}

	void ProxySettingsPage::PublicIpProxy_Changed(IInspectable const& sender, IInspectable const&)
	{
		::OpenNet::UI::PrepareMaterialSwitchEvent(sender);
		if (m_loading || !IsLoaded())
			return;

		auto const checked = PublicIpUseSystemProxyToggle().IsOn();
		try
		{
			LocalSetting::Set(PublicIpUseSystemProxy, checked);
		}
		catch (...)
		{
			m_loading = true;
			PublicIpUseSystemProxyToggle().IsOn(!checked);
			m_loading = false;
			ShowStatus(ResourceGetString(L"ProxySettingsSaveFailed"), InfoBarSeverity::Error);
		}
	}

	IAsyncAction ProxySettingsPage::OpenWindowsProxy_Click(IInspectable const&, RoutedEventArgs const&)
	{
		auto lifetime = get_strong();
		WindowsProxyStatusInfoBar().IsOpen(false);
		try
		{
			if (co_await winrt::Windows::System::Launcher::LaunchUriAsync(Uri{ L"ms-settings:network-proxy" }))
				co_return;
		}
		catch (...)
		{
		}
		WindowsProxyStatusInfoBar().IsOpen(true);
	}

	void ProxySettingsPage::Apply_Click(IInspectable const&, RoutedEventArgs const&)
	{
		auto& manager = TorrentSettingsManager::Instance();
		auto const previous = manager.Get();
		auto s = previous;
		auto const selected = ProxyTypeComboBox().SelectedIndex();
		if (selected < 0)
			return;

		s.proxyType = static_cast<ProxyType>(selected);
		s.proxyHostname = ReadHost(ProxyHostnameTextBox().Text());
		auto const proxyPort = ProxyPortNumberBox().Value();
		s.i2pHostname = ReadHost(I2pHostnameTextBox().Text());
		auto const i2pPort = I2pPortNumberBox().Value();
		s.enableI2p = EnableI2pToggle().IsOn();
		if (s.proxyType != ProxyType::None && s.proxyType != ProxyType::I2pProxy
			&& !IsValidEndpoint(s.proxyHostname, proxyPort))
		{
			ShowStatus(ResourceGetString(L"ProxySettingsInvalidEndpoint"), InfoBarSeverity::Error);
			return;
		}
		if ((s.enableI2p || s.proxyType == ProxyType::I2pProxy)
			&& !IsValidEndpoint(s.i2pHostname, i2pPort))
		{
			ShowStatus(ResourceGetString(L"ProxySettingsInvalidI2pEndpoint"), InfoBarSeverity::Error);
			return;
		}

		s.proxyPort = ReadNumber(proxyPort, s.proxyPort);
		s.proxyUsername = winrt::to_string(ProxyUsernameTextBox().Text());
		s.proxyPassword = winrt::to_string(ProxyPasswordBox().Password());
		s.proxyPeerConnections = ProxyPeerConnectionsToggle().IsOn();
		s.proxyTrackerConnections = ProxyTrackerConnectionsToggle().IsOn();
		s.proxySendHostInConnect = ProxySendHostInConnectToggle().IsOn();
		s.i2pPort = ReadNumber(i2pPort, s.i2pPort);
		s.allowI2pMixed = AllowI2pMixedToggle().IsOn();
		s.i2pInboundQuantity = ReadNumber(I2pInboundQuantityNumberBox().Value(), s.i2pInboundQuantity);
		s.i2pOutboundQuantity = ReadNumber(I2pOutboundQuantityNumberBox().Value(), s.i2pOutboundQuantity);
		s.i2pInboundLength = ReadNumber(I2pInboundLengthNumberBox().Value(), s.i2pInboundLength);
		s.i2pOutboundLength = ReadNumber(I2pOutboundLengthNumberBox().Value(), s.i2pOutboundLength);
		s.i2pInboundLengthVariance = ReadNumber(I2pInboundVarianceNumberBox().Value(), s.i2pInboundLengthVariance);
		s.i2pOutboundLengthVariance = ReadNumber(I2pOutboundVarianceNumberBox().Value(), s.i2pOutboundLengthVariance);

		try
		{
			if (ProxyFields(s) != ProxyFields(previous))
			{
				manager.Set(s);
				auto* core = ::OpenNet::Core::P2PManager::Instance().TorrentCore();
				if (core && core->IsRunning())
					core->ReloadSettings();
			}
			ShowStatus(ResourceGetString(L"ProxySettingsSaved"), InfoBarSeverity::Success);
		}
		catch (...)
		{
			ShowStatus(ResourceGetString(L"ProxySettingsSaveFailed"), InfoBarSeverity::Error);
		}
	}

	void ProxySettingsPage::ShowStatus(hstring const& message, InfoBarSeverity severity)
	{
		ProxyStatusInfoBar().Message(message);
		ProxyStatusInfoBar().Severity(severity);
		ProxyStatusInfoBar().IsOpen(true);
	}
}
