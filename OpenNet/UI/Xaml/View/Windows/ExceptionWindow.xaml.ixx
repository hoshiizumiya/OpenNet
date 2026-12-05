export module winrt.OpenNet.UI.Xaml.View.Windows.implementation.ExceptionWindow;

export import :Producer;
import std;
import winrt_base;
import OpenNet.Helpers.WindowExBase;
import winrt.WinUI3Package;

export namespace winrt::OpenNet::UI::Xaml::View::Windows::implementation
{
	struct ExceptionWindow : ExceptionWindowT<ExceptionWindow>, WindowExBase<ExceptionWindow>
	{
		ExceptionWindow(hstring const& sentryId, hstring const& exception);

		void InitializeComponent();

		hstring TraceId();
		hstring Exception();
		hstring Comment();
		void Comment(hstring const& value);

		void ViewWindowExceptionCloseButton_Click(
			winrt::Windows::Foundation::IInspectable const& sender,
			winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);

		static void Show(
			hstring const& sentryId,
			hstring const& exception);

	private:
		void InitializeWindow();
		winrt::fire_and_forget CloseWindowAsync();

		hstring m_sentryId;
		hstring m_exception;
		hstring m_comment;
		std::atomic_bool m_closeStarted{ false };
		bool m_allowClose{ false };
	};
}

export namespace winrt::OpenNet::UI::Xaml::View::Windows::factory_implementation
{
	struct ExceptionWindow : ExceptionWindowT<ExceptionWindow, implementation::ExceptionWindow>
	{
	};
}
