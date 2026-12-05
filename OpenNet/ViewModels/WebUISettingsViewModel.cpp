
import OpenNet.Core.WebUI;
import std;
import winrt_base;
import OpenNet.Core.AppSettingsDatabase;

#include "WebUISettingsViewModel.h"
#include "ViewModels/WebUISettingsViewModel.g.cpp"


namespace winrt::OpenNet::ViewModels::implementation
{
    void WebUISettingsViewModel::Load()
    {
        auto& database = ::OpenNet::Core::AppSettingsDatabase::Instance();
        database.Initialize();

        Enabled(database.GetBool("webui_host", "enabled").value_or(true));
        ApiKey(winrt::to_hstring(
            database.GetString("webui_http", "api_key").value_or("")));
        RefreshRuntimeState();
    }

    void WebUISettingsViewModel::RefreshRuntimeState()
    {
        SetProperty(
            m_isRunning,
            ::OpenNet::Core::WebUI::IsWebUIRunning(),
            L"IsRunning");
    }
}
