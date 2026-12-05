module;
#include <Windows.h>

module winrt.OpenNet.UI.Xaml.View.Pages.implementation.TaskSummaryPage;

import winrt.OpenNet.Controls.SpeedGraph.implementation.SpeedGraph;
import std;
import winrt_base;
import winrt.Microsoft.UI;
import winrt.Microsoft.UI.Dispatching;
import winrt.Microsoft.UI.Xaml;
import winrt.Windows.Foundation;
import winrt.Windows.UI;
import OpenNet.Core.DataGraph.SpeedGraphDatabase;
import OpenNet.Core.AppSettingsDatabase;
import OpenNet.Core.Aria2.Aria2Models;
import OpenNet.Core.DownloadManager;
import OpenNet.Core.P2PManager;
import OpenNet.Core.Utils.Message;

using namespace winrt;
using namespace winrt::Microsoft::UI::Xaml;

namespace winrt::OpenNet::UI::Xaml::View::Pages::implementation
{
	namespace
	{
		hstring FormatLocalized(
			wchar_t const* key,
			std::initializer_list<hstring> const& values)
		{
			std::wstring text{ ResourceGetString(key).c_str() };
			for (auto const& value : values)
			{
				auto const position = text.find(L"{}");
				if (position == std::wstring::npos) break;
				text.replace(position, 2, value.c_str());
			}
			return hstring{ text };
		}
	}

	TaskSummaryPage::TaskSummaryPage()
	{
		InitializeComponent();
		auto weak = get_weak();
		Unloaded([weak](auto const&, auto const&)
		{
			if (auto self = weak.get())
			{
				self->m_isActive.store(false, std::memory_order_release);
				self->StopRefreshTimer();
				self->Unsubscribe();
			}
		});
	}

	TaskSummaryPage::~TaskSummaryPage()
	{
	}

	void TaskSummaryPage::OnNavigatedTo(
		winrt::Microsoft::UI::Xaml::Navigation::NavigationEventArgs const& args)
	{
		Unsubscribe();
		m_isActive.store(true, std::memory_order_release);
		m_viewModel = args.Parameter().try_as<winrt::OpenNet::ViewModels::TasksViewModel>();
		if (!m_viewModel)
		{
			m_viewModel = DataContext().try_as<winrt::OpenNet::ViewModels::TasksViewModel>();
		}
		if (m_viewModel)
		{
			DataContext(m_viewModel);
			m_vmPropertyChangedToken = m_viewModel.PropertyChanged(
				{ this, &TaskSummaryPage::OnViewModelPropertyChanged });
		}

		if (!m_refreshTimer)
		{
			m_refreshTimer = DispatcherTimer{};
			auto weak = get_weak();
			m_timerTickToken = m_refreshTimer.Tick([weak](auto const& sender, auto const& timerArgs)
			{
				if (auto self = weak.get()) self->OnRefreshTimerTick(sender, timerArgs);
			});
		}
		auto& database = ::OpenNet::Core::AppSettingsDatabase::Instance();
		database.Initialize();
		m_refreshTimer.Interval(std::chrono::milliseconds(
			std::clamp<std::int64_t>(
				database.GetInt("ui", "refresh_interval_ms").value_or(1000),
				250,
				60000)));
		m_refreshTimer.Start();
		RefreshSummary();
	}

	void TaskSummaryPage::OnNavigatedFrom(
		winrt::Microsoft::UI::Xaml::Navigation::NavigationEventArgs const&)
	{
		m_isActive.store(false, std::memory_order_release);
		StopRefreshTimer();
		Unsubscribe();
	}

	void TaskSummaryPage::StopRefreshTimer() noexcept
	{
		if (!m_refreshTimer) return;
		try
		{
			m_refreshTimer.Stop();
			if (m_timerTickToken.value) m_refreshTimer.Tick(m_timerTickToken);
		}
		catch (...)
		{
		}
		m_timerTickToken = {};
		m_refreshTimer = nullptr;
	}

	void TaskSummaryPage::RefreshSummary()
	{
		if (!m_isActive.load(std::memory_order_acquire)) return;
		auto task = m_viewModel ? m_viewModel.SelectedTask() : nullptr;
		if (!task)
		{
			if (!m_graphTaskId.empty())
			{
				TaskSpeedGraph().Reset();
				m_graphTaskId = {};
			}
			ResetSummary();
			return;
		}
		if (m_graphTaskId != task.TaskId())
		{
			TaskSpeedGraph().Reset();
			m_graphTaskId = task.TaskId();
			m_storedDetail.reset();
			m_storedPieces.reset();

			auto const taskId = to_string(task.TaskId());
			if (!taskId.empty())
			{
				auto const points = ::OpenNet::Core::SpeedGraphDatabase::Instance().LoadPoints(taskId);
				std::vector<std::pair<double, std::uint64_t>> history;
				history.reserve(points.size());
				for (auto const& point : points)
					history.emplace_back(point.percent, point.speedKB * 1024);
				winrt::get_self<winrt::OpenNet::Controls::SpeedGraph::implementation::SpeedGraph>(
					TaskSpeedGraph())->RestoreHistory(history);
			}
		}

		ResetSummary();
		TaskNameText().Text(task.Name());
		GeneralTaskNameText().Text(task.Name());
		TaskProgress().Value(task.ProgressPercent());
		TaskProgressText().Text(std::format(L"{:.1f}%", task.ProgressPercent()));
		DownloadedText().Text(task.DownloadSize());
		UploadedText().Text(task.UploadSize());
		DownloadSpeedText().Text(task.DownloadRate());
		UploadSpeedText().Text(task.UploadRate());
		RemainingSizeText().Text(task.Remaining());
		AddedOnText().Text(task.AddDate());
		TaskSizeText().Text(task.Size());

		if (task.TaskType() != winrt::OpenNet::ViewModels::DownloadTaskType::BitTorrent)
		{
			auto const information = ::OpenNet::Core::DownloadManager::Instance()
				.GetHttpTaskInformation(to_string(task.Gid()));
			const auto progress = information && information->TotalLength > 0
				? std::clamp(static_cast<double>(
					static_cast<long double>(information->CompletedLength)
					* 100.0L / information->TotalLength), 0.0, 100.0)
				: task.ProgressPercent();
			TaskSpeedGraph().SetSpeed(
				progress,
				task.DownloadSpeedKB() * 1024);
			TaskPathText().Text(ResourceGetString(L"ViewTaskSummaryPageRuntimeHttpDownload"));
			SavePathText().Text(L"—");
			TaskStatusText().Text(task.ProgressPercent() >= 100.0 ? ResourceGetString(L"TaskStatusCompleted") : ResourceGetString(L"TaskStatusDownloading"));
			if (information)
			{
				auto const pieceMap = ::OpenNet::Core::Aria2::BuildPieceMapInformation(*information);
				auto const finished = static_cast<std::size_t>(std::count(pieceMap.States.begin(), pieceMap.States.end(), 2));
				std::size_t sourceCount{};
				for (auto const& file : information->Files) sourceCount += file.Uris.size();
				std::wstring downloadedStates;
				downloadedStates.reserve(pieceMap.States.size());
				for (auto const state : pieceMap.States) downloadedStates.push_back(static_cast<wchar_t>(L'0' + state));
				std::wstring availableStates(pieceMap.States.size(), sourceCount > 0 ? L'2' : L'0');
				DownloadedPiecesText().Text(std::format(L"{} / {}", finished, pieceMap.States.size()));
				AvailablePiecesText().Text(std::format(L"{} / {}", sourceCount > 0 ? pieceMap.States.size() : 0, pieceMap.States.size()));
				DownloadedPiecesProgress().Pieces(hstring{ downloadedStates });
				AvailablePiecesProgress().Pieces(hstring{ availableStates });
				DownloadedPiecesProgress().Visibility(Visibility::Visible);
				AvailablePiecesProgress().Visibility(Visibility::Visible);
			}
			else
			{
				DownloadedPiecesText().Text(ResourceGetString(L"ViewTaskSummaryPageRuntimeNA"));
				AvailablePiecesText().Text(ResourceGetString(L"ViewTaskSummaryPageRuntimeNA"));
				DownloadedPiecesProgress().Pieces(L"");
				AvailablePiecesProgress().Pieces(L"");
				DownloadedPiecesProgress().Visibility(Visibility::Collapsed);
				AvailablePiecesProgress().Visibility(Visibility::Collapsed);
			}
			return;
		}
		DownloadedPiecesProgress().Visibility(Visibility::Visible);
		AvailablePiecesProgress().Visibility(Visibility::Visible);

		auto* core = ::OpenNet::Core::P2PManager::Instance().TorrentCore();
		if (!core)
		{
			TaskSpeedGraph().SetSpeed(
				task.ProgressPercent(),
				task.DownloadSpeedKB() * 1024);
			TaskStatusText().Text(ResourceGetString(L"ViewTaskSummaryPageRuntimeEngineUnavailable"));
			return;
		}

		auto const taskId = to_string(task.TaskId());
		auto detail = m_storedDetail && (
			task.State() == winrt::OpenNet::ViewModels::DownloadTaskState::Paused
			|| task.State() == winrt::OpenNet::ViewModels::DownloadTaskState::Completed
			|| task.State() == winrt::OpenNet::ViewModels::DownloadTaskState::Failed)
			? *m_storedDetail : core->GetTorrentSummary(taskId);
		if (!detail.isResident)
		{
			if (!m_storedDetail)
				m_storedDetail = core->GetTorrentFilesSnapshot(taskId);
			detail = *m_storedDetail;
		}
		else
		{
			m_storedDetail.reset();
			m_storedPieces.reset();
		}
		auto pieces = m_storedPieces && !detail.isResident
			? *m_storedPieces : core->GetTorrentPieceSummary(taskId);
		if (!detail.isResident && !m_storedPieces)
			m_storedPieces = pieces;
		auto const progress = detail.progressPpm / 10000.0;
		TaskSpeedGraph().SetSpeed(
			progress,
			detail.downloadRate > 0
			? static_cast<std::uint64_t>(detail.downloadRate)
			: std::uint64_t{});

		TaskNameText().Text(to_hstring(detail.name));
		GeneralTaskNameText().Text(to_hstring(detail.name));
		TaskPathText().Text(to_hstring(detail.savePath));
		SavePathText().Text(to_hstring(detail.savePath));
		TaskStatusText().Text(TorrentStateText(detail.state, detail.isPaused));
		TaskProgress().Value(progress);
		TaskProgressText().Text(std::format(L"{:.1f}%", progress));
		DownloadedText().Text(FormatBytes(detail.totalDone));
		UploadedText().Text(FormatBytes(detail.totalUploaded));
		DownloadSpeedText().Text(FormatRate(detail.downloadRate));
		UploadSpeedText().Text(FormatRate(detail.uploadRate));
		TimeElapsedText().Text(FormatDuration(detail.activeTimeSeconds));
		SeedingTimeText().Text(FormatDuration(detail.seedingTimeSeconds));
		auto const downloadLimit = core->GetTorrentDownloadLimit(taskId);
		auto const uploadLimit = core->GetTorrentUploadLimit(taskId);
		DownloadLimitText().Text(
			downloadLimit > 0
			? FormatRate(downloadLimit)
			: ResourceGetString(L"CommonUnlimited"));
		UploadLimitText().Text(
			uploadLimit > 0
			? FormatRate(uploadLimit)
			: ResourceGetString(L"CommonUnlimited"));
		SeedsText().Text(
			detail.numComplete >= 0
			? FormatLocalized(L"TaskSummaryConnectedOfTotal", {
				to_hstring(detail.numSeeds),
				to_hstring(std::max(detail.numSeeds, detail.numComplete)) })
				: FormatLocalized(L"TaskSummaryConnectedCount", { to_hstring(detail.numSeeds) }));
		PeersText().Text(
			detail.numIncomplete >= 0
			? FormatLocalized(L"TaskSummaryConnectedOfTotal", {
				to_hstring(detail.numPeers),
				to_hstring(std::max(detail.numPeers, detail.numIncomplete)) })
				: FormatLocalized(L"TaskSummaryConnectedCount", { to_hstring(detail.numPeers) }));
		ConnectionsText().Text(std::format(L"{}", detail.numConnections));
		ShareRatioText().Text(std::format(L"{:.2f}", detail.shareRatio));

		bool const longTermSeeding = detail.state == 4 || detail.state == 5;
		LongTermUploadSizeText().Text(
			longTermSeeding
			? FormatBytes(detail.totalUploaded)
			: ResourceGetString(L"TaskSummaryNotSeeding"));
		LongTermUploadSpeedText().Text(
			longTermSeeding
			? FormatRate(detail.uploadRate)
			: hstring{ L"0 B/s" });
		LongTermShareRatioText().Text(
			longTermSeeding
			? hstring{ std::format(L"{:.2f}", detail.shareRatio) }
		: ResourceGetString(L"CommonNotAvailable"));

		TaskSizeText().Text(
			std::format(
				L"{} / {}",
				FormatBytes(detail.totalDone).c_str(),
				FormatBytes(detail.totalSize).c_str()));
		RemainingSizeText().Text(
			FormatBytes(std::max<std::int64_t>(0, detail.totalSize - detail.totalDone)));
		InfoHashV1Text().Text(
			detail.infoHashV1.empty()
			? ResourceGetString(L"CommonNotAvailable")
			: to_hstring(detail.infoHashV1));
		InfoHashV2Text().Text(
			detail.infoHashV2.empty()
			? ResourceGetString(L"CommonNotAvailable")
			: to_hstring(detail.infoHashV2));
		hstring pieceHashLabel = ResourceGetString(L"CommonNotAvailable");
		if (!detail.infoHashV2.empty()) pieceHashLabel = ResourceGetString(L"TaskSummarySha256");
		else if (!detail.infoHashV1.empty()) pieceHashLabel = ResourceGetString(L"TaskSummarySha1");
		PieceHashesText().Text(pieceHashLabel);
		AddedOnText().Text(FormatTimestamp(detail.addedTimestamp));
		FinishedOnText().Text(FormatTimestamp(detail.completedTimestamp));
		PiecesText().Text(
			std::format(
				L"{} × {}",
				detail.piecesNum,
				FormatBytes(detail.pieceSize).c_str()));
		NumberOfFilesText().Text(std::format(L"{}", detail.files.size()));
		FileAlignmentText().Text(
			detail.isPieceAligned
			? ResourceGetString(L"TaskSummaryPieceAligned")
			: ResourceGetString(L"TaskSummaryNotPieceAligned"));
		QueuePositionText().Text(
			detail.queuePosition >= 0
			? hstring{ std::format(L"{}", detail.queuePosition + 1) }
		: ResourceGetString(L"CommonNotAvailable"));
		CreatedByText().Text(
			detail.creator.empty()
			? ResourceGetString(L"CommonNotAvailable")
			: to_hstring(detail.creator));
		CreatedOnText().Text(FormatTimestamp(detail.creationTimestamp));
		PrivateTorrentText().Text(detail.isPrivate ? ResourceGetString(L"CommonYes") : ResourceGetString(L"CommonNo"));
		DescriptionText().Text(
			detail.comment.empty()
			? ResourceGetString(L"CommonNotAvailable")
			: to_hstring(detail.comment));

		std::vector<hstring> flags;
		if (detail.isPaused) flags.emplace_back(ResourceGetString(L"TaskStatusPaused"));
		if (detail.isAutoManaged) flags.emplace_back(ResourceGetString(L"TaskSummaryAutoManaged"));
		if (detail.isSequential) flags.emplace_back(ResourceGetString(L"TaskSummarySequential"));
		if (detail.isSuperSeeding) flags.emplace_back(ResourceGetString(L"TaskSummarySuperSeeding"));
		if (detail.firstLastPiecePriority) flags.emplace_back(ResourceGetString(L"TaskSummaryFirstLastPiecePriority"));
		std::wstring flagText;
		for (auto const& flag : flags)
		{
			if (!flagText.empty()) flagText.append(L", ");
			flagText.append(flag.c_str());
		}
		TaskFlagsText().Text(flagText.empty() ? ResourceGetString(L"CommonNone") : hstring{ flagText });

		std::size_t finished{};
		std::size_t available{};
		for (std::size_t index = 0; index < pieces.states.size(); ++index)
		{
			if (pieces.states[index] == 2) ++finished;
			if (index < pieces.availability.size() && pieces.availability[index] > 0)
				++available;
		}
		auto const totalPieces = pieces.states.size();
		std::wstring downloadedStates;
		std::wstring availableStates;
		downloadedStates.reserve(totalPieces);
		availableStates.reserve(totalPieces);
		for (std::size_t index = 0; index < totalPieces; ++index)
		{
			downloadedStates.push_back(static_cast<wchar_t>(L'0' + std::clamp(pieces.states[index], 0, 4)));
			availableStates.push_back(index < pieces.availability.size() && pieces.availability[index] > 0 ? L'2' : L'0');
		}
		DownloadedPiecesText().Text(
			std::format(L"{} / {}", finished, totalPieces));
		AvailablePiecesText().Text(
			std::format(L"{} / {}", available, totalPieces));
		DownloadedPiecesProgress().Value(
			totalPieces ? finished * 100.0 / totalPieces : 0.0);
		AvailablePiecesProgress().Value(
			totalPieces ? available * 100.0 / totalPieces : 0.0);
		DownloadedPiecesProgress().Pieces(hstring{ downloadedStates });
		AvailablePiecesProgress().Pieces(hstring{ availableStates });
	}

	void TaskSummaryPage::ResetSummary()
	{
		TaskNameText().Text(ResourceGetString(L"ViewTaskSummaryPageRuntimeNoTaskSelected"));
		GeneralTaskNameText().Text(L"—");
		TaskPathText().Text(L"—");
		TaskStatusText().Text(ResourceGetString(L"ViewTaskSummaryPageRuntimeIdle"));
		TaskProgress().Value(0);
		TaskProgressText().Text(ResourceGetString(L"ViewTaskSummaryPageRuntime0"));
		DownloadedPiecesText().Text(ResourceGetString(L"ViewTaskSummaryPageRuntime00"));
		AvailablePiecesText().Text(ResourceGetString(L"ViewTaskSummaryPageRuntime00"));
		DownloadedPiecesProgress().Pieces(L"");
		AvailablePiecesProgress().Pieces(L"");
		DownloadedPiecesProgress().Visibility(Visibility::Collapsed);
		AvailablePiecesProgress().Visibility(Visibility::Collapsed);
		TimeElapsedText().Text(L"—");
		DownloadedText().Text(L"—");
		DownloadSpeedText().Text(L"—");
		DownloadLimitText().Text(L"—");
		SeedingTimeText().Text(L"—");
		UploadedText().Text(L"—");
		UploadSpeedText().Text(L"—");
		UploadLimitText().Text(L"—");
		SeedsText().Text(L"—");
		PeersText().Text(L"—");
		ConnectionsText().Text(L"—");
		ShareRatioText().Text(L"—");
		LongTermUploadSizeText().Text(L"—");
		LongTermUploadSpeedText().Text(L"—");
		LongTermShareRatioText().Text(L"—");
		SavePathText().Text(L"—");
		TaskSizeText().Text(L"—");
		InfoHashV1Text().Text(ResourceGetString(L"ViewTaskSummaryPageRuntimeNA"));
		InfoHashV2Text().Text(ResourceGetString(L"ViewTaskSummaryPageRuntimeNA"));
		PieceHashesText().Text(ResourceGetString(L"ViewTaskSummaryPageRuntimeNA"));
		AddedOnText().Text(L"—");
		FinishedOnText().Text(L"—");
		PublisherText().Text(ResourceGetString(L"ViewTaskSummaryPageRuntimeNA"));
		TagsText().Text(ResourceGetString(L"ViewTaskSummaryPageRuntimeNone"));
		RemainingSizeText().Text(L"—");
		PiecesText().Text(L"—");
		NumberOfFilesText().Text(L"—");
		FileAlignmentText().Text(L"—");
		QueuePositionText().Text(L"—");
		CreatedByText().Text(L"—");
		CreatedOnText().Text(L"—");
		PrivateTorrentText().Text(L"—");
		TaskFlagsText().Text(ResourceGetString(L"ViewTaskSummaryPageRuntimeNone"));
		DescriptionText().Text(L"—");
	}

	void TaskSummaryPage::Unsubscribe()
	{
		if (m_viewModel && m_vmPropertyChangedToken.value)
		{
			m_viewModel.PropertyChanged(m_vmPropertyChangedToken);
			m_vmPropertyChangedToken = {};
		}
		m_viewModel = nullptr;
	}

	void TaskSummaryPage::OnViewModelPropertyChanged(
		IInspectable const&,
		winrt::Microsoft::UI::Xaml::Data::PropertyChangedEventArgs const& args)
	{
		if (args.PropertyName() == L"SelectedTask")
		{
			RefreshSummary();
		}
	}

	void TaskSummaryPage::OnRefreshTimerTick(
		IInspectable const&,
		IInspectable const&)
	{
		if (!m_isActive.load(std::memory_order_acquire)) return;
		RefreshSummary();
	}

	hstring TaskSummaryPage::FormatBytes(std::int64_t value)
	{
		double amount = static_cast<double>(std::max<std::int64_t>(0, value));
		constexpr std::array units{ L"B", L"KiB", L"MiB", L"GiB", L"TiB" };
		std::size_t unit{};
		while (amount >= 1024.0 && unit + 1 < units.size())
		{
			amount /= 1024.0;
			++unit;
		}
		return hstring{ std::format(L"{:.1f} {}", amount, units[unit]) };
	}

	hstring TaskSummaryPage::FormatRate(std::int64_t value)
	{
		return FormatBytes(value) + L"/s";
	}

	hstring TaskSummaryPage::FormatDuration(std::int64_t seconds)
	{
		if (seconds <= 0)
		{
			return L"0 s";
		}
		auto const days = seconds / 86400;
		seconds %= 86400;
		auto const hours = seconds / 3600;
		seconds %= 3600;
		auto const minutes = seconds / 60;
		seconds %= 60;
		if (days > 0)
		{
			return hstring{ std::format(
				L"{} d {:02}:{:02}:{:02}",
				days,
				hours,
				minutes,
				seconds) };
		}
		return hstring{ std::format(
			L"{:02}:{:02}:{:02}",
			hours,
			minutes,
			seconds) };
	}

	hstring TaskSummaryPage::FormatTimestamp(std::int64_t timestamp)
	{
		if (timestamp <= 0)
		{
			return ResourceGetString(L"CommonNotAvailable");
		}
		constexpr std::int64_t UnixToFileTimeSeconds = 11644473600LL;
		auto const ticks = static_cast<std::uint64_t>(
			timestamp + UnixToFileTimeSeconds) * 10000000ULL;
		ULARGE_INTEGER value{};
		value.QuadPart = ticks;
		FILETIME utc{ value.LowPart, value.HighPart };
		FILETIME localFileTime{};
		SYSTEMTIME local{};
		if (!::FileTimeToLocalFileTime(&utc, &localFileTime)
			|| !::FileTimeToSystemTime(&localFileTime, &local))
		{
			return hstring{ std::format(L"{}", timestamp) };
		}
		return hstring{ std::format(
			L"{:04}-{:02}-{:02} {:02}:{:02}:{:02}",
			local.wYear,
			local.wMonth,
			local.wDay,
			local.wHour,
			local.wMinute,
			local.wSecond) };
	}

	hstring TaskSummaryPage::TorrentStateText(int state, bool paused)
	{
		if (paused)
		{
			return ResourceGetString(L"TaskStatusPaused");
		}
		switch (state)
		{
			case 0: return ResourceGetString(L"TaskSummaryCheckingResumeData");
			case 1: return ResourceGetString(L"TaskSummaryCheckingFiles");
			case 2: return ResourceGetString(L"TaskSummaryDownloadingMetadata");
			case 3: return ResourceGetString(L"TaskStatusDownloading");
			case 4: return ResourceGetString(L"TaskStatusCompleted");
			case 5: return ResourceGetString(L"TaskStatusSeeding");
			case 6: return ResourceGetString(L"TaskSummaryAllocating");
			case 7: return ResourceGetString(L"TaskSummaryCheckingFastResume");
			default: return ResourceGetString(L"CommonUnknown");
		}
	}
}
