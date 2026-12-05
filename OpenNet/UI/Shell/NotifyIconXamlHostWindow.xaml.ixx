export module winrt.OpenNet.UI.Shell.implementation.NotifyIconXamlHostWindow;

export import :Producer;
import winrt_base;

export namespace winrt::OpenNet::UI::Shell::implementation
{
	struct NotifyIconXamlHostWindow : NotifyIconXamlHostWindowT<NotifyIconXamlHostWindow>
	{
		NotifyIconXamlHostWindow();
		void InitializeComponent();
		// Static GUID for system tray icon
		static winrt::guid IconGuid();

		void ShowMainWindow();
		void Show();
		void Remove();

	private:
		bool m_removed{ false };
	};
}

export namespace winrt::OpenNet::UI::Shell::factory_implementation
{
	struct NotifyIconXamlHostWindow : NotifyIconXamlHostWindowT<NotifyIconXamlHostWindow, implementation::NotifyIconXamlHostWindow>
	{
	};
}
