#include "XamlWorkaround.h"
#include "HttpDownloadDialog.xaml.h"
#if __has_include("UI/Xaml/View/Dialog/HttpDownloadDialog.g.cpp")
#include "UI/Xaml/View/Dialog/HttpDownloadDialog.g.cpp"
#endif

import Core.Utils.Misc;
import OpenNet.Helpers.ThemeHelper;
import OpenNet.Helpers.WindowHelper;
import OpenNet.Core.DownloadManager;
import OpenNet.Core.Aria2.Aria2Models;
import OpenNet.Core.AppSettingsDatabase;
import OpenNet.Core.TorrentSettings;
import OpenNet.Core.Utils.Message;
import winrt.Microsoft.UI.Xaml.Controls;
import winrt.Microsoft.UI.Content;
import winrt.Windows.ApplicationModel.DataTransfer;
import winrt.Windows.Web.Http;
import winrt.Microsoft.Windows.Storage.Pickers;

using namespace winrt;
using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

namespace winrt::OpenNet::UI::Xaml::View::Dialog::implementation
{
	HttpDownloadDialog::HttpDownloadDialog()
	{
		Style(Application::Current().Resources().Lookup(box_value(L"DefaultContentDialogStyle")).as<Microsoft::UI::Xaml::Style>());
		m_fileSizeText = ResourceGetString(L"HttpDownloadSizeUnknown");
		m_resumeSupportText = ResourceGetString(L"HttpDownloadResumeUnknown");
		m_errorTitle = ResourceGetString(L"HttpDownloadInvalidUrlTitle");
		m_errorMessage = ResourceGetString(L"HttpDownloadInvalidUrlMessage");
		m_saveDir = winrt::hstring{ ::OpenNet::Core::TorrentSettingsManager::Instance().Get().defaultSavePath };

		auto& database =
			::OpenNet::Core::AppSettingsDatabase::Instance();
		database.Initialize();
		m_connectionsPerServer = static_cast<std::int32_t>(
			std::clamp<std::int64_t>(
				database.GetInt(
					::OpenNet::Core::AppSettingsDatabase::CAT_DOWNLOAD,
					"aria2_connections_per_server",
					8),
				1,
				16));
		m_useP2PAcceleration = database.GetBool(
			::OpenNet::Core::AppSettingsDatabase::CAT_DOWNLOAD,
			"http_p2p_preferred",
			true).value_or(true);

		UpdateDiskSpace();
	}

	void HttpDownloadDialog::InitializeComponent()
	{
		HttpDownloadDialogT::InitializeComponent();
		RequestedTheme(::OpenNet::Helpers::ThemeHelper::RootTheme());
	}

	void HttpDownloadDialog::ConfigureProperties(std::string recordId, ::OpenNet::Core::HttpDownloadProperties const& properties)
	{
		m_recordId = std::move(recordId);
		m_propertiesEditable = properties.canEdit;
		auto const& options = properties.options;
		if (!options.Uris.empty()) Url(winrt::to_hstring(options.Uris.front()));
		SaveDirectory(winrt::to_hstring(options.Dir));
		FileName(winrt::to_hstring(options.OutFileName));
		ConnectionsPerServer(options.ConnectionsPerServer);
		MaximumDownloadRate(static_cast<double>(options.MaximumDownloadRate) / 1024.0);
		UseP2PAcceleration(options.TransferMode == ::OpenNet::Core::Aria2::HttpTransferMode::P2PPreferred);
		Referer(winrt::to_hstring(options.Referer));
		UserAgent(winrt::to_hstring(options.UserAgent));
		Cookie(winrt::to_hstring(options.Cookie));
		Username(winrt::to_hstring(options.Username));
		Password(winrt::to_hstring(options.Password));
		Checksum(winrt::to_hstring(options.Checksum));
		Description(winrt::to_hstring(options.Description));
		auto joinLines = [](auto first, auto last)
		{
			std::string text;
			for (; first != last; ++first)
			{
				if (!text.empty()) text += '\n';
				text += *first;
			}
			return winrt::to_hstring(text);
		};
		Headers(joinLines(options.Headers.begin(), options.Headers.end()));
		if (!options.Uris.empty()) Mirrors(joinLines(options.Uris.begin() + 1, options.Uris.end()));
		if (properties.totalLength > 0)
			SetProperty(m_fileSizeText, Core::Utils::Misc::friendlyUnit(static_cast<std::int64_t>(properties.totalLength)), L"FileSizeText");

		Title(box_value(ResourceGetString(L"HttpDownloadPropertiesTitle")));
		PrimaryButtonText(properties.canEdit ? ResourceGetString(L"HttpDownloadSaveAndResume") : hstring{});
		SecondaryButtonText(properties.canEdit ? ResourceGetString(L"HttpDownloadSavePaused") : hstring{});
		CloseButtonText(ResourceGetString(properties.canEdit ? L"CommonCancel" : L"CommonClose"));
		PropertiesHint().Text(ResourceGetString(properties.canEdit ? L"HttpDownloadPropertiesEditHint" : L"HttpDownloadPropertiesReadOnlyHint"));
		PropertiesHint().Visibility(Visibility::Visible);
		BrowseDirButton().Visibility(Visibility::Collapsed);
		FetchMetadataButton().Visibility(Visibility::Collapsed);
		PasteUrlButton().IsEnabled(properties.canEdit);
		FileNameBox().IsReadOnly(true);
		P2PAccelerationToggle().IsEnabled(false);
		bool const readOnly = !properties.canEdit;
		UrlBox().IsReadOnly(readOnly);
		RefererBox().IsReadOnly(readOnly);
		UserAgentBox().IsReadOnly(readOnly);
		CookieBox().IsReadOnly(readOnly);
		HeadersBox().IsReadOnly(readOnly);
		UsernameBox().IsReadOnly(readOnly);
		PasswordBox().IsEnabled(!readOnly);
		MirrorsBox().IsReadOnly(readOnly);
		ChecksumBox().IsReadOnly(readOnly);
		DescriptionBox().IsReadOnly(readOnly);
		ConnectionsNumberBox().IsEnabled(!readOnly);
		MaximumRateNumberBox().IsEnabled(!readOnly);
	}

	// ------------------------------------------------------------------
	//  Properties
	// ------------------------------------------------------------------

	winrt::hstring HttpDownloadDialog::Url() const
	{
		return m_url;
	}
	void HttpDownloadDialog::Url(hstring const& value)
	{
		auto text = std::wstring_view{ value };
		auto const first = text.find_first_not_of(L" \t\r\n");
		auto const last = text.find_last_not_of(L" \t\r\n");
		auto normalized = first == std::wstring_view::npos
			? hstring{}
		: hstring{ text.substr(first, last - first + 1) };
		if (!normalized.empty() && !Core::Utils::Misc::isHttpDownloadUrl(normalized))
		{
			auto const candidate = std::wstring_view{ normalized };
			if (candidate.find(L' ') == std::wstring_view::npos
				&& candidate.find(L'.') != std::wstring_view::npos
				&& candidate.find(L"://") == std::wstring_view::npos)
			{
				normalized = L"https://" + normalized;
			}
		}
		if (!SetProperty(m_url, normalized, L"Url")) return;
		m_resourceFinalUrl.clear();
		m_resourceStrongETag.clear();
		m_resourceContentLength = 0;
		m_resourceSupportsByteRanges = false;
		m_isUrlValid = Core::Utils::Misc::isHttpDownloadUrl(m_url);
		RaisePropertyChanged(L"IsUrlValid");
		RaisePropertyChanged(L"CanFetchMetadata");
		m_isErrorOpen = !m_url.empty() && !m_isUrlValid;
		RaisePropertyChanged(L"IsErrorOpen");
	}
	winrt::hstring HttpDownloadDialog::SaveDirectory() const
	{
		return m_saveDir;
	}
	void HttpDownloadDialog::SaveDirectory(hstring const& value)
	{
		if (SetProperty(m_saveDir, value, L"SaveDirectory")) UpdateDiskSpace();
	}
	winrt::hstring HttpDownloadDialog::FileName() const
	{
		return m_fileName;
	}
	void HttpDownloadDialog::FileName(hstring const& value)
	{
		SetProperty(m_fileName, value, L"FileName");
	}
	bool HttpDownloadDialog::IsUrlValid() const
	{
		return m_isUrlValid;
	}
	double HttpDownloadDialog::ConnectionsPerServer() const
	{
		return static_cast<double>(m_connectionsPerServer);
	}
	void HttpDownloadDialog::ConnectionsPerServer(double const value)
	{
		if (!std::isfinite(value)) return;
		SetProperty(m_connectionsPerServer, static_cast<int32_t>(std::clamp(value, 1.0, 16.0)), L"ConnectionsPerServer");
	}
	double HttpDownloadDialog::MaximumDownloadRate() const
	{
		return static_cast<double>(m_maximumDownloadRate);
	}
	void HttpDownloadDialog::MaximumDownloadRate(double const value)
	{
		if (!std::isfinite(value)) return;
		SetProperty(m_maximumDownloadRate, static_cast<int64_t>(std::clamp(value, 0.0, 1048576.0)), L"MaximumDownloadRate");
	}
	bool HttpDownloadDialog::UseP2PAcceleration() const
	{
		return m_useP2PAcceleration;
	}
	void HttpDownloadDialog::UseP2PAcceleration(bool const value)
	{
		SetProperty(m_useP2PAcceleration, value, L"UseP2PAcceleration");
	}
	bool HttpDownloadDialog::StartPaused() const
	{
		return m_startPaused;
	}
	winrt::hstring HttpDownloadDialog::Referer() const
	{
		return m_referer;
	}
	void HttpDownloadDialog::Referer(hstring const& value)
	{
		SetProperty(m_referer, value, L"Referer");
	}
	winrt::hstring HttpDownloadDialog::UserAgent() const
	{
		return m_userAgent;
	}
	void HttpDownloadDialog::UserAgent(hstring const& value)
	{
		SetProperty(m_userAgent, value, L"UserAgent");
	}
	winrt::hstring HttpDownloadDialog::Cookie() const
	{
		return m_cookie;
	}
	void HttpDownloadDialog::Cookie(hstring const& value)
	{
		SetProperty(m_cookie, value, L"Cookie");
	}
	winrt::hstring HttpDownloadDialog::Headers() const
	{
		return m_headers;
	}
	void HttpDownloadDialog::Headers(hstring const& value)
	{
		SetProperty(m_headers, value, L"Headers");
	}
	winrt::hstring HttpDownloadDialog::Mirrors() const
	{
		return m_mirrors;
	}
	void HttpDownloadDialog::Mirrors(hstring const& value)
	{
		SetProperty(m_mirrors, value, L"Mirrors");
	}
	winrt::hstring HttpDownloadDialog::Checksum() const
	{
		return m_checksum;
	}
	void HttpDownloadDialog::Checksum(hstring const& value)
	{
		SetProperty(m_checksum, value, L"Checksum");
	}
	winrt::hstring HttpDownloadDialog::Description() const
	{
		return m_description;
	}
	void HttpDownloadDialog::Description(hstring const& value)
	{
		SetProperty(m_description, value, L"Description");
	}
	winrt::hstring HttpDownloadDialog::Username() const
	{
		return m_username;
	}
	void HttpDownloadDialog::Username(hstring const& value)
	{
		SetProperty(m_username, value, L"Username");
	}
	winrt::hstring HttpDownloadDialog::Password() const
	{
		return m_password;
	}
	void HttpDownloadDialog::Password(hstring const& value)
	{
		SetProperty(m_password, value, L"Password");
	}
	winrt::hstring HttpDownloadDialog::ClipboardPreviewText() const
	{
		return m_clipboardPreviewText;
	}
	Visibility HttpDownloadDialog::ClipboardPreviewVisibility() const
	{
		return m_clipboardPreviewVisibility;
	}
	winrt::hstring HttpDownloadDialog::FileSizeText() const
	{
		return m_fileSizeText;
	}
	winrt::hstring HttpDownloadDialog::DiskSpaceText() const
	{
		return m_diskSpaceText;
	}
	winrt::hstring HttpDownloadDialog::ResumeSupportText() const
	{
		return m_resumeSupportText;
	}
	bool HttpDownloadDialog::IsMetadataLoading() const
	{
		return m_isMetadataLoading;
	}
	bool HttpDownloadDialog::CanFetchMetadata() const
	{
		return !m_isMetadataLoading && m_isUrlValid;
	}
	winrt::hstring HttpDownloadDialog::ErrorTitle() const
	{
		return m_errorTitle;
	}
	winrt::hstring HttpDownloadDialog::ErrorMessage() const
	{
		return m_errorMessage;
	}
	bool HttpDownloadDialog::IsErrorOpen() const
	{
		return m_isErrorOpen;
	}

	// ------------------------------------------------------------------
	//  URL validation
	// ------------------------------------------------------------------


	// ------------------------------------------------------------------
	//  XAML event handlers
	// ------------------------------------------------------------------

	fire_and_forget HttpDownloadDialog::DialogRoot_Loaded(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e)
	{
		(void)sender;
		(void)e;
		if (!m_recordId.empty()) co_return;
		// preview clipboard content whether it's a valid URL
		try
		{
			auto weak = this->get_weak();
			m_event_revoker = winrt::Windows::ApplicationModel::DataTransfer::Clipboard::ContentChanged(winrt::auto_revoke, [weak](auto&&, auto&&) -> winrt::fire_and_forget
			{
				auto self = weak.get();
				auto strong = self ? self->get_strong() : nullptr;
				if (strong == nullptr)
				{
					co_return;
				}
				auto const text = co_await Core::Utils::Misc::getCurrentClipboardText();
				strong->SetProperty(strong->m_clipboardPreviewText, text, L"ClipboardPreviewText");
				strong->m_clipboardPreviewVisibility = text.empty() ? Visibility::Collapsed : Visibility::Visible;
				strong->RaisePropertyChanged(L"ClipboardPreviewVisibility");
			});

			auto clipboardContent =
				winrt::Windows::ApplicationModel::DataTransfer::Clipboard::
					GetContent();
			if (clipboardContent.Contains(
					winrt::Windows::ApplicationModel::DataTransfer::
						StandardDataFormats::Text()))
			{
				auto const text = co_await clipboardContent.GetTextAsync();
				SetProperty(
					m_clipboardPreviewText,
					text,
					L"ClipboardPreviewText");
				m_clipboardPreviewVisibility =
					text.empty()
						? Visibility::Collapsed
						: Visibility::Visible;
				RaisePropertyChanged(L"ClipboardPreviewVisibility");

				// Tray clipboard capture supplies a validated snapshot before
				// ShowAsync(). Do not overwrite it by sampling the clipboard a
				// second time after the main window becomes visible.
				if (m_url.empty() && Core::Utils::Misc::isHttpDownloadUrl(text))
				{
					Url(text);
					co_await FetchMetadataAsync();
				}
			}
		}
		catch (...)
		{
			// Clipboard access may fail
		}
		if (m_isUrlValid && m_fileSizeText == ResourceGetString(L"HttpDownloadSizeUnknown"))
		{
			co_await FetchMetadataAsync();
		}
	}

	void HttpDownloadDialog::CaptureValues(bool const startPaused)
	{
		m_startPaused = startPaused;
	}

	void HttpDownloadDialog::UpdateDiskSpace()
	{
		if (m_saveDir.empty()) return;
		std::error_code error;
		auto const space = std::filesystem::space(std::filesystem::path{ m_saveDir.c_str() }, error);
		auto const text = error
			? hstring{}
			: ResourceGetString(L"HttpDownloadFreePrefix") +
				hstring{ std::format(L"{:.1f}", static_cast<double>(space.available) / 1073741824.0) } +
				ResourceGetString(L"HttpDownloadGiB");
		SetProperty(m_diskSpaceText, text, L"DiskSpaceText");
	}

	void HttpDownloadDialog::SetError(hstring const& title, hstring const& message)
	{
		SetProperty(m_errorTitle, title, L"ErrorTitle");
		SetProperty(m_errorMessage, message, L"ErrorMessage");
		if (!m_isErrorOpen)
		{
			m_isErrorOpen = true;
			RaisePropertyChanged(L"IsErrorOpen");
		}
	}

	void HttpDownloadDialog::OnPrimaryButtonClick(ContentDialog const&, ContentDialogButtonClickEventArgs const& args)
	{
		args.Cancel(true);
		StartDownloadAsync(false);
	}

	void HttpDownloadDialog::OnSecondaryButtonClick(ContentDialog const&, ContentDialogButtonClickEventArgs const& args)
	{
		args.Cancel(true);
		StartDownloadAsync(true);
	}

	void HttpDownloadDialog::AppendLines(std::vector<std::string>& destination, winrt::hstring const& text)
	{
		std::wistringstream lines{ text.c_str() };
		for (std::wstring line; std::getline(lines, line);)
		{
			auto const first = line.find_first_not_of(L" \t\r");
			if (first == std::wstring::npos) continue;
			auto const last = line.find_last_not_of(L" \t\r");
			destination.push_back(winrt::to_string(winrt::hstring{ line.substr(first, last - first + 1) }));
		}
	}

	winrt::fire_and_forget HttpDownloadDialog::StartDownloadAsync(bool const startPaused)
	{
		auto lifetime = get_strong();
		if (!m_recordId.empty() && !m_propertiesEditable) co_return;
		if (!Core::Utils::Misc::isHttpDownloadUrl(m_url))
		{
			SetError(ResourceGetString(L"HttpDownloadInvalidUrlTitle"), ResourceGetString(L"HttpDownloadInvalidUrlMessage"));
			co_return;
		}
		IsPrimaryButtonEnabled(false);
		IsSecondaryButtonEnabled(false);
		CaptureValues(startPaused);
		::OpenNet::Core::Aria2::HttpDownloadOptions options;
		options.Uris.push_back(winrt::to_string(m_url));
		AppendLines(options.Uris, m_mirrors);
		AppendLines(options.Headers, m_headers);
		options.Dir = winrt::to_string(m_saveDir);
		options.OutFileName = winrt::to_string(m_fileName);
		options.ConnectionsPerServer = static_cast<std::uint32_t>(m_connectionsPerServer);
		options.MaximumDownloadRate = static_cast<std::uint64_t>(m_maximumDownloadRate) * 1024;
		options.StartPaused = m_startPaused;
		options.Referer = winrt::to_string(m_referer);
		options.UserAgent = winrt::to_string(m_userAgent);
		options.Cookie = winrt::to_string(m_cookie);
		options.Username = winrt::to_string(m_username);
		options.Password = winrt::to_string(m_password);
		options.Description = winrt::to_string(m_description);
		options.TransferMode = m_useP2PAcceleration
			? ::OpenNet::Core::Aria2::HttpTransferMode::P2PPreferred
			: ::OpenNet::Core::Aria2::HttpTransferMode::Aria2Only;
		options.ResourceFinalUrl = winrt::to_string(m_resourceFinalUrl);
		options.ResourceStrongETag = winrt::to_string(m_resourceStrongETag);
		options.ResourceContentLength = m_resourceContentLength;
		options.ResourceSupportsByteRanges = m_resourceSupportsByteRanges;
		auto checksum = winrt::to_string(m_checksum);
		std::erase_if(checksum, [](unsigned char value)
		{
			return std::isspace(value);
		});
		if (!checksum.empty() && !checksum.contains('='))
		{
			if (checksum.size() == 32) checksum = "md5=" + checksum;
			else if (checksum.size() == 40) checksum = "sha-1=" + checksum;
			else if (checksum.size() == 64) checksum = "sha-256=" + checksum;
			else if (checksum.size() == 128) checksum = "sha-512=" + checksum;
		}
		options.Checksum = std::move(checksum);
		auto dispatcher = DispatcherQueue();
		auto weak = get_weak();
		auto const recordId = m_recordId;
		co_await winrt::resume_background();
		if (!recordId.empty())
		{
			winrt::hstring error;
			try
			{
				::OpenNet::Core::DownloadManager::Instance().UpdateHttpDownloadProperties(recordId, options);
			}
			catch (...)
			{
				error = winrt::hresult_error(winrt::to_hresult(), winrt::take_ownership_from_abi).message();
			}
			dispatcher.TryEnqueue([weak, error = std::move(error)]()
			{
				if (auto self = weak.get())
				{
					if (error.empty()) self->Hide();
					else
					{
						self->IsPrimaryButtonEnabled(true);
						self->IsSecondaryButtonEnabled(true);
						self->SetError(ResourceGetString(L"HttpDownloadPropertiesSaveFailed"), error);
					}
				}
			});
			co_return;
		}
		auto gid = ::OpenNet::Core::DownloadManager::Instance().AddHttpDownload(options);
		dispatcher.TryEnqueue([weak, gid = std::move(gid)]()
		{
			if (auto self = weak.get())
			{
				if (!gid.empty()) self->Hide();
				else
				{
					self->IsPrimaryButtonEnabled(true);
					self->IsSecondaryButtonEnabled(true);
					self->SetError(ResourceGetString(L"HttpDownloadAddFailedTitle"), ResourceGetString(L"HttpDownloadAddFailedMessage"));
				}
			}
		});
	}

	winrt::Windows::Foundation::IAsyncAction HttpDownloadDialog::FetchMetadataButton_Click(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&)
	{
		co_await FetchMetadataAsync();
	}

	winrt::Windows::Foundation::IAsyncAction HttpDownloadDialog::FetchMetadataAsync()
	{
		auto lifetime = get_strong();
		if (!Core::Utils::Misc::isHttpDownloadUrl(m_url))
		{
			SetError(ResourceGetString(L"HttpDownloadInvalidUrlTitle"), ResourceGetString(L"HttpDownloadInvalidUrlMessage"));
			co_return;
		}
		m_isMetadataLoading = true;
		RaisePropertyChanged(L"IsMetadataLoading");
		RaisePropertyChanged(L"CanFetchMetadata");
		try
		{
			winrt::Windows::Web::Http::HttpClient client;
			auto uri = winrt::Windows::Foundation::Uri{ m_url };
			if (uri.SchemeName() == L"ftp")
			{
				SetProperty(m_fileSizeText, ResourceGetString(L"HttpDownloadSizeDeterminedByAria2"), L"FileSizeText");
				SetProperty(m_resumeSupportText, ResourceGetString(L"HttpDownloadResumeDeterminedByServer"), L"ResumeSupportText");
				if (m_fileName.empty())
				{
					auto const path = std::wstring_view{ uri.Path() };
					auto const slash = path.find_last_of(L'/');
					if (slash != std::wstring_view::npos && slash + 1 < path.size())
					{
						FileName(winrt::Windows::Foundation::Uri::UnescapeComponent(hstring{ path.substr(slash + 1) }));
					}
				}
				m_isMetadataLoading = false;
				RaisePropertyChanged(L"IsMetadataLoading");
				RaisePropertyChanged(L"CanFetchMetadata");
				co_return;
			}
			winrt::Windows::Web::Http::HttpRequestMessage request{ winrt::Windows::Web::Http::HttpMethod::Head(), uri };
			auto response = co_await client.SendRequestAsync(request, winrt::Windows::Web::Http::HttpCompletionOption::ResponseHeadersRead);
			if (!response.IsSuccessStatusCode() || !response.Content().Headers().ContentLength())
			{
				request = winrt::Windows::Web::Http::HttpRequestMessage{ winrt::Windows::Web::Http::HttpMethod::Get(), uri };
				request.Headers().TryAppendWithoutValidation(L"Range", L"bytes=0-0");
				response = co_await client.SendRequestAsync(request, winrt::Windows::Web::Http::HttpCompletionOption::ResponseHeadersRead);
			}
			if (!response.IsSuccessStatusCode()) throw winrt::hresult_error(E_FAIL, L"HTTP " + winrt::to_hstring(static_cast<int>(response.StatusCode())));

			// BEP 19 routing requires observed byte-range behavior. An
			// Accept-Ranges advertisement is useful for UI, but it is not
			// sufficient to let libtorrent depend on this origin as a URL seed.
			bool rangeVerified =
				response.StatusCode()
					== winrt::Windows::Web::Http::HttpStatusCode::PartialContent
				&& static_cast<bool>(
					response.Content().Headers().ContentRange());
			if (!rangeVerified)
			{
				try
				{
					auto const finalUri =
						response.RequestMessage().RequestUri();
					winrt::Windows::Web::Http::HttpRequestMessage rangeRequest{
						winrt::Windows::Web::Http::HttpMethod::Get(),
						finalUri };
					rangeRequest.Headers().TryAppendWithoutValidation(
						L"Range", L"bytes=0-0");
					auto rangeResponse = co_await client.SendRequestAsync(
						rangeRequest,
						winrt::Windows::Web::Http::HttpCompletionOption::ResponseHeadersRead);
					if (rangeResponse.StatusCode()
							== winrt::Windows::Web::Http::HttpStatusCode::PartialContent
						&& static_cast<bool>(
							rangeResponse.Content().Headers().ContentRange()))
					{
						rangeVerified = true;
						// This probe only proves BEP 19 range capability.
						// Preserve the original metadata response because a
						// 206 response is not required to repeat ETag,
						// Content-Disposition, or other useful headers.
					}
				}
				catch (...)
				{
					// HEAD metadata may still be useful. Only the canonical
					// URL-seed route is disabled when this active probe fails.
				}
			}

			std::uint64_t length{};
			if (auto contentLength = response.Content().Headers().ContentLength()) length = contentLength.Value();
			if (auto contentRange = response.Content().Headers().ContentRange())
			{
				if (auto rangeLength = contentRange.Length()) length = rangeLength.Value();
			}
			SetProperty(m_fileSizeText, length > 0
				? ResourceGetString(L"HttpDownloadSizePrefix") + hstring{ std::format(L"{:.2f}", static_cast<double>(length) / 1048576.0) } + ResourceGetString(L"HttpDownloadMiB")
				: ResourceGetString(L"HttpDownloadSizeUnknown"), L"FileSizeText");

			m_resourceFinalUrl =
				response.RequestMessage().RequestUri().AbsoluteUri();
			m_resourceContentLength = length;
			m_resourceStrongETag.clear();
			for (auto const& header : response.Headers())
			{
				if (_wcsicmp(header.Key().c_str(), L"ETag") == 0)
				{
					auto value = header.Value();
					auto view = std::wstring_view{ value };
					auto const first = view.find_first_not_of(L" \t\r\n");
					if (first != std::wstring_view::npos)
					{
						auto const last = view.find_last_not_of(L" \t\r\n");
						auto trimmed = hstring{
							view.substr(first, last - first + 1) };
						if (!std::wstring_view{ trimmed }.starts_with(L"W/")
							&& !std::wstring_view{ trimmed }.starts_with(L"w/"))
							m_resourceStrongETag = trimmed;
					}
					break;
				}
			}

			bool resumable = rangeVerified;
			for (auto const& header : response.Headers())
			{
				if (header.Key() == L"Accept-Ranges"
					&& std::wstring_view{ header.Value() }.find(L"bytes")
						!= std::wstring_view::npos)
				{
					resumable = true;
					break;
				}
			}
			// Hybrid routing is stricter than the UI hint: only a successful
			// active 206 + Content-Range probe enables BEP 19 URL-seed use.
			m_resourceSupportsByteRanges = rangeVerified;
			SetProperty(m_resumeSupportText, resumable ? ResourceGetString(L"HttpDownloadResumeYes") : ResourceGetString(L"HttpDownloadResumeNo"), L"ResumeSupportText");
			if (m_fileName.empty())
			{
				if (auto disposition = response.Content().Headers().ContentDisposition())
				{
					auto suggestedName = disposition.FileNameStar();
					if (suggestedName.empty()) suggestedName = disposition.FileName();
					if (!suggestedName.empty())
					{
						if (suggestedName.size() >= 2 && suggestedName.front() == L'\"' && suggestedName.back() == L'\"')
						{
							suggestedName = hstring{ std::wstring_view{ suggestedName }.substr(1, suggestedName.size() - 2) };
						}
						FileName(suggestedName);
					}
				}
				if (m_fileName.empty())
				{
					auto const path = response.RequestMessage().RequestUri().Path();
					auto const pathView = std::wstring_view{ path };
					auto const slash = pathView.find_last_of(L'/');
					if (slash != std::wstring_view::npos && slash + 1 < pathView.size())
					{
						FileName(winrt::Windows::Foundation::Uri::UnescapeComponent(hstring{ pathView.substr(slash + 1) }));
					}
				}
			}
			if (m_isErrorOpen)
			{
				m_isErrorOpen = false;
				RaisePropertyChanged(L"IsErrorOpen");
			}
		}
		catch (winrt::hresult_error const& error)
		{
			SetError(ResourceGetString(L"HttpDownloadMetadataFailedTitle"), error.message());
		}
		m_isMetadataLoading = false;
		RaisePropertyChanged(L"IsMetadataLoading");
		RaisePropertyChanged(L"CanFetchMetadata");
	}

	winrt::Windows::Foundation::IAsyncAction HttpDownloadDialog::PasteUrlButton_Click(winrt::Windows::Foundation::IInspectable const& /*sender*/, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& /*e*/)
	{
		try
		{
			auto clipboard = winrt::Windows::ApplicationModel::DataTransfer::Clipboard::GetContent();
			if (clipboard.Contains(winrt::Windows::ApplicationModel::DataTransfer::StandardDataFormats::Text()))
			{
				auto text = co_await clipboard.GetTextAsync();
				Url(text);
				if (m_recordId.empty()) co_await FetchMetadataAsync();
			}
		}
		catch (...)
		{
			// Clipboard access may fail
		}
	}

	winrt::Windows::Foundation::IAsyncAction HttpDownloadDialog::BrowseDirButton_Click(winrt::Windows::Foundation::IInspectable const& /*sender*/, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& /*e*/)
	{
		try
		{
			auto picker = winrt::Microsoft::Windows::Storage::Pickers::FolderPicker(XamlRoot().ContentIslandEnvironment().AppWindowId());
			picker.ViewMode(winrt::Microsoft::Windows::Storage::Pickers::PickerViewMode::List);
			picker.SuggestedStartLocation(winrt::Microsoft::Windows::Storage::Pickers::PickerLocationId::Downloads);

			auto folder = co_await picker.PickSingleFolderAsync();
			if (folder)
			{
				SaveDirectory(folder.Path());
			}
		}
		catch (...)
		{
			// Picker may be cancelled
		}
	}
}
