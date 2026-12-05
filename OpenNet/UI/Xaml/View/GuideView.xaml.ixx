module;
#include "mvvm_framework/view.h"

export module winrt.OpenNet.UI.Xaml.View.implementation.GuideView;

export import :Producer;
import std;
import winrt_base;
import winrt.Microsoft.UI.Composition;
import winrt.OpenNet.Models;
import winrt.OpenNet.ViewModels.Guide;

export namespace winrt::OpenNet::UI::Xaml::View::implementation
{
	struct GuideView;
	using GuideViewMvvmBase = ::mvvm::view<GuideView, winrt::OpenNet::ViewModels::Guide::GuideViewModel>;

	struct GuideView :
		GuideViewT<GuideView>,
		GuideViewMvvmBase
	{
		GuideView();
		void InitializeComponent();
		winrt::OpenNet::ViewModels::Guide::GuideViewModel ViewModel();
		void ViewModel(winrt::OpenNet::ViewModels::Guide::GuideViewModel const& value);
		std::int32_t StateIndex();
		std::int32_t StateIndexFromState(std::uint32_t value);
		winrt::hstring AllCulturesWelcomeText();
		winrt::hstring WebView2VersionText();
		winrt::hstring DataFolderPath();
		winrt::Windows::Foundation::Collections::IObservableVector<winrt::OpenNet::Models::NameCultureInfoValue> Cultures();
		winrt::OpenNet::Models::NameCultureInfoValue SelectedCulture();
		void SelectedCulture(winrt::OpenNet::Models::NameCultureInfoValue const& value);
		bool AgreementUseGrid();
		winrt::hstring AgreementCopyTarget();
		bool IsTermOfServiceAgreed();
		void IsTermOfServiceAgreed(bool value);
		bool IsPrivacyPolicyAgreed();
		void IsPrivacyPolicyAgreed(bool value);
		bool IsIssueReportAgreed();
		void IsIssueReportAgreed(bool value);
		bool IsOpenSourceLicenseAgreed();
		void IsOpenSourceLicenseAgreed(bool value);
		bool IsAgreementCopyAgreed();
		void IsAgreementCopyAgreed(bool value);
		void GuideMaterialStyleSelector_SelectionChanged(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::Controls::SelectionChangedEventArgs const& e);
		void MaterialPreview_Loaded(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
		void MaterialPreview_Unloaded(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
		void NextOrComplete(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
		winrt::event_token Completed(
			winrt::Windows::Foundation::EventHandler<
			winrt::Windows::Foundation::IInspectable> const& handler);
		void Completed(winrt::event_token const& token) noexcept;

	private:
		bool SaveWebUISettings();
		void SaveGuiSettings();
		winrt::Windows::Foundation::Collections::IObservableVector<winrt::OpenNet::Models::NameCultureInfoValue> m_cultures;
		winrt::hstring m_allCulturesWelcomeText;
		winrt::event<winrt::Windows::Foundation::EventHandler<
			winrt::Windows::Foundation::IInspectable>> m_completed;
		bool m_isMaterialInitializing{ true };
		winrt::Microsoft::UI::Composition::SpriteVisual m_materialBackdropVisual{ nullptr };
		winrt::Microsoft::UI::Composition::CompositionColorGradientStop m_materialGradientStop{ nullptr };
	};
}

export namespace winrt::OpenNet::UI::Xaml::View::factory_implementation
{
	struct GuideView : GuideViewT<GuideView, implementation::GuideView>
	{
	};
}
