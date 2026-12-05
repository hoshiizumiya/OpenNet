module;
#include <Windows.h>

module winrt.OpenNet.UI.Xaml.View.Windows.implementation.DevWindow;

import winrt.OpenNet.UI.Xaml.View.Windows.implementation.LiveGraphTestWindow;
import std;
import winrt_base;
import winrt.Microsoft.UI;
import winrt.Microsoft.UI.Windowing;
import winrt.Microsoft.UI.Xaml;
import OpenNet.Factory.OperationProgressDialog;
import OpenNet.Helpers.WindowHelper;
import OpenNet.Core.Utils.Message;
import OpenNet.Core.Notification.HttpToastNotification;
import OpenNet.Service.Notification.InfoBarService;
import winrt.Windows.Foundation;

using namespace winrt;
using namespace winrt::Microsoft::UI::Xaml;

namespace winrt::OpenNet::UI::Xaml::View::Windows::implementation
{
	DevWindow::DevWindow()
	{
		InitializeWindowExBase();
		Closed([this](auto const&, auto const&)
		{
			::OpenNet::Helpers::WinUIWindowHelper::PlacementRestoration::Save(AppWindow());
		});
	}

	void DevWindow::Root_Loaded(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&)
	{
		ExtendsContentIntoTitleBar(true);
		SetTitleBar(devWindowTitleBar());
	}

	void DevWindow::OpenLiveGraphTestWindow_Click(winrt::Windows::Foundation::IInspectable const&, RoutedEventArgs const&)
	{
		winrt::make<LiveGraphTestWindow>().Activate();
	}

	void DevWindow::TriggerXamlException_Click(winrt::Windows::Foundation::IInspectable const&, RoutedEventArgs const&)
	{
		throw hresult_error(
			E_FAIL,
			ResourceGetString(L"DevWindowManualXamlException"));
	}

	void DevWindow::SendAppNotify_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args)
	{
		const bool submitted = ::OpenNet::Core::Notification::ShowTestNotification();
		NotificationTestInfoBar().Title(submitted
										? L"Notification submitted" : L"Notification failed");
		NotificationTestInfoBar().Message(submitted
										  ? L"Check Windows notifications for the OpenNet test message."
										  : L"Windows rejected the notification request. Check the debug output.");
		NotificationTestInfoBar().Severity(submitted
										   ? winrt::Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success
										   : winrt::Microsoft::UI::Xaml::Controls::InfoBarSeverity::Error);
		NotificationTestInfoBar().IsOpen(true);
		::OpenNet::Service::Notification::InfoBarService::Instance().Show(
			submitted
			? ::OpenNet::Service::Notification::InfoBarMessage::Success(L"DevWindow notification test")
			: ::OpenNet::Service::Notification::InfoBarMessage::Error(L"DevWindow notification request failed"));
	}

	fire_and_forget DevWindow::OpenOperationProgressDialog_Click(winrt::Windows::Foundation::IInspectable const&, RoutedEventArgs const&)
	{
		auto progressDialog = ::OpenNet::Factory::ContentDialog::OperationProgressDialog(
			ResourceGetString(L"DevWindowOperationInProgress"),
			ResourceGetString(L"DevWindowOperationPleaseWait"),
			this->XamlRoot());
		co_await progressDialog.ShowAsync();
	}
}
