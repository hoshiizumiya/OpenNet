export module OpenNet.Helpers.ScopedButtonDisabler;

import winrt.Microsoft.UI.Xaml.Controls.Primitives;
import winrt.Windows.Foundation;

namespace OpenNet::Helpers
{
	export class ScopedButtonDisabler
	{
	public:
		explicit ScopedButtonDisabler(winrt::Windows::Foundation::IInspectable const& sender)
			: m_button(sender.as<winrt::Microsoft::UI::Xaml::Controls::Primitives::ButtonBase>())
		{
			m_button.IsEnabled(false);
		}

		~ScopedButtonDisabler()
		{
			m_button.IsEnabled(true);
		}

		ScopedButtonDisabler(ScopedButtonDisabler const&) = delete;
		ScopedButtonDisabler& operator=(ScopedButtonDisabler const&) = delete;

	private:
		winrt::Microsoft::UI::Xaml::Controls::Primitives::ButtonBase m_button;
	};
}
