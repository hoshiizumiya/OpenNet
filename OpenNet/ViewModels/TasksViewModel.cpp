#include <windows.h>

#include "ViewModels/TasksViewModel.h"
#include "ViewModels/TaskViewModel.h"
#include "mvvm_framework/mvvm_hresult_helper.h"
#include "mvvm_framework/notify_property_changed.h"

import std;
import winrt_base;

import winrt.Microsoft.UI;
import winrt.Microsoft.UI.Dispatching;
import winrt.Microsoft.UI.Xaml;
import winrt.Microsoft.UI.Xaml.Shapes;
import winrt.Windows.Foundation;
import winrt.Windows.Storage;
import winrt.Windows.Storage.Pickers;
import winrt.Windows.UI;

import Core.Utils.Misc;
import OpenNet.Core.AppSettingsDatabase;
import OpenNet.Core.Aria2.Aria2Models;
import OpenNet.Core.ClientFilter.ClientFilterManager;
import OpenNet.Core.DataGraph.SpeedGraphDatabase;
import OpenNet.Core.DownloadManager;
import OpenNet.Core.HttpStateManager;
import OpenNet.Core.IPFilter.IPFilterManager;
import OpenNet.Core.P2PManager;
import OpenNet.Core.Setting.LocalSetting;
import OpenNet.Core.Setting.SettingKeys;
import OpenNet.Core.torrentCore.LibtorrentHandle;
import OpenNet.Core.Utils.Message;
import OpenNet.Service.Notification.InfoBarService;

#include "ViewModels/TasksViewModel.g.cpp"

using namespace ::OpenNet::Core::Setting;
using namespace ::OpenNet::Core::Setting::SettingKeys;
using namespace ::mvvm;
using namespace std::string_literals;

namespace winrt::OpenNet::ViewModels::implementation
{
	using namespace ::Core::Utils::Misc;
	static winrt::hstring FormatRatio(std::uint64_t uploaded, std::uint64_t downloaded);
	static winrt::hstring FormatSeedsPeers(int connectedSeeds, int connectedPeers, int knownSeeds, int knownPeers);
	static void ShowHttpCommandError(winrt::hstring const& title, winrt::hstring const& message)
	{
		using namespace ::OpenNet::Service::Notification;
		InfoBarService::Instance().Show(InfoBarMessage::Error(title, message));
	}
	static ::OpenNet::Application::Tasks::TaskOperation MakeTaskOperation(
		winrt::OpenNet::ViewModels::TaskViewModel const& task,
		bool const deleteDownloadedFiles = false)
	{
		return {
			task.TaskType() == winrt::OpenNet::ViewModels::DownloadTaskType::BitTorrent
				? ::OpenNet::Application::Tasks::TaskKind::BitTorrent
				: ::OpenNet::Application::Tasks::TaskKind::Http,
			winrt::to_string(task.TaskId()),
			winrt::to_string(task.Gid()),
			deleteDownloadedFiles };
	}

	// Tip: All constructions will do in winrt::make<>().
	TasksViewModel::TasksViewModel() : TasksViewModel(::OpenNet::Application::Tasks::CreateTaskCommandService())
	{
	}

	TasksViewModel::TasksViewModel(std::shared_ptr<::OpenNet::Application::Tasks::ITaskCommandService> taskCommandService)
		: m_taskCommandService(std::move(taskCommandService))
	{
		m_dispatcher = winrt::Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread();
		m_tasks = winrt::single_threaded_observable_vector<winrt::OpenNet::ViewModels::TaskViewModel>();
		m_filteredTasks = winrt::single_threaded_observable_vector<winrt::OpenNet::ViewModels::TaskViewModel>();

		// Keep the notification backing fields aligned with persisted values.
		// Reading LocalSetting directly from the getters left these fields at
		// their defaults, so the first menu click could be treated as unchanged.
		m_isColNameLoad = LocalSetting::Get(IsColumnNameLoadKey, true);
		m_isColSizeLoad = LocalSetting::Get(IsColumnSizeLoadKey, true);
		m_isColProgressLoad = LocalSetting::Get(IsColumnProgressLoadKey, true);
		m_isColDownloadSizeLoad = LocalSetting::Get(IsColumnDownloadSizeLoadKey, true);
		m_isColUploadSizeLoad = LocalSetting::Get(IsColumnUploadSizeLoadKey, true);
		m_isColumnTotalDownloadSizeLoad = LocalSetting::Get(IsColumnTotalDownloadSizeLoadKey, true);
		m_isColumnTotalUploadSizeLoad = LocalSetting::Get(IsColumnTotalUploadSizeLoadKey, true);
		m_isColDLRateLoad = LocalSetting::Get(IsColumnDLRateLoadKey, true);
		m_isColULRateLoad = LocalSetting::Get(IsColumnULRateLoadKey, true);
		m_isColRemainingLoad = LocalSetting::Get(IsColumnRemainingLoadKey, true);
		m_isColAddDateLoad = LocalSetting::Get(IsColumnAddDateLoadKey, true);
		m_isColCompletedDateLoad = LocalSetting::Get(IsColumnCompletedDateLoadKey, true);
		m_isColShareRatioLoad = LocalSetting::Get(IsColumnShareRatioLoadKey, true);
		m_isColSeedsLoad = LocalSetting::Get(IsColumnSeedsLoadKey, true);
		m_isColPeersLoad = LocalSetting::Get(IsColumnPeersLoadKey, true);

		// NewCommand: Shows the dropdown menu (no action here, menu items use their own commands)
		m_newCommand = mvvm::DelegateCommandBuilder<winrt::Windows::Foundation::IInspectable>(*this)
			.Execute([weak = get_weak()](winrt::Windows::Foundation::IInspectable const&)
		{
			if (auto self = weak.get())
			{
				self->m_addTaskRequested(*self, winrt::hstring());
			}
		})
			.Build();

		// NewFromUrlCommand: Trigger showing the magnet link dialog
		m_newFromUrlCommand = mvvm::AsyncCommandBuilder<winrt::Windows::Foundation::IInspectable>(*this)
			.ExecuteAsync([](winrt::Windows::Foundation::IInspectable const&) -> winrt::Windows::Foundation::IAsyncAction
		{
			// This will be handled by the code-behind in TasksPage
			// The command simply triggers the event which the page handles
			co_return;
		})
			.Build();

		// NewFromFileCommand: Trigger showing the file picker dialog
		m_newFromFileCommand = mvvm::AsyncCommandBuilder<winrt::Windows::Foundation::IInspectable>(*this)
			.ExecuteAsync([](winrt::Windows::Foundation::IInspectable const&) -> winrt::Windows::Foundation::IAsyncAction
		{
			// This will be handled by the code-behind in TasksPage
			// The command simply triggers the event which the page handles
			co_return;
		})
			.Build();

		// NewFromHttpCommand: Trigger showing the HTTP download dialog
		m_newFromHttpCommand = mvvm::AsyncCommandBuilder<winrt::Windows::Foundation::IInspectable>(*this)
			.ExecuteAsync([](winrt::Windows::Foundation::IInspectable const&) -> winrt::Windows::Foundation::IAsyncAction
		{
			// This will be handled by the code-behind in TasksPage
			co_return;
		})
			.Build();

		// StartCommand: Resume the selected task.
		m_startCommand = mvvm::AsyncCommandBuilder<winrt::Windows::Foundation::IInspectable>(*this)
			.ExecuteAsync([weak = get_weak()](winrt::Windows::Foundation::IInspectable const&) -> winrt::Windows::Foundation::IAsyncAction
		{
			auto self = weak.get();
			if (!self) co_return;

			auto selectedTask = self->m_selectedTask;
			if (selectedTask)
			{
				auto taskType = selectedTask.TaskType();
				if (taskType == winrt::OpenNet::ViewModels::DownloadTaskType::Http)
				{
					auto const title = ResourceGetString(L"HttpDownloadResumeFailedTitle");
					try
					{
						co_await self->m_taskCommandService->StartAsync(MakeTaskOperation(selectedTask));
					}
					catch (...)
					{
						ShowHttpCommandError(title, winrt::hresult_error(winrt::to_hresult(), winrt::take_ownership_from_abi).message());
					}
					co_return;
				}
				co_await self->m_taskCommandService->StartAsync(MakeTaskOperation(selectedTask));
				if (auto dispatcher = self->m_dispatcher)
				{
					dispatcher.TryEnqueue([weak, selectedTask, taskType]()
					{
						if (auto current = weak.get())
						{
							auto const nextState =
								taskType
								== winrt::OpenNet::ViewModels::
								DownloadTaskType::BitTorrent
								&& selectedTask.ProgressPercent() >= 100.0
								? winrt::OpenNet::ViewModels::
								DownloadTaskState::Seeding
								: winrt::OpenNet::ViewModels::
								DownloadTaskState::Downloading;
							selectedTask.State(nextState);
							current->RebuildFiltered();
						}
					});
				}
			}
			co_return;
		})
			.CanExecute([weak = get_weak()](winrt::Windows::Foundation::IInspectable const&)
		{
			auto self = weak.get();
			return self && self->CanStartSelectedTask();
		})
			.DependsOn(L"CanStartSelectedTask")
			.Build();

		// PauseCommand: Pause the selected task
		m_pauseCommand = mvvm::AsyncCommandBuilder<winrt::Windows::Foundation::IInspectable>(*this)
			.ExecuteAsync([weak = get_weak()](winrt::Windows::Foundation::IInspectable const&) -> winrt::Windows::Foundation::IAsyncAction
		{
			auto self = weak.get();
			if (!self) co_return;

			auto selectedTask = self->m_selectedTask;
			if (selectedTask)
			{
				if (selectedTask.TaskType() == winrt::OpenNet::ViewModels::DownloadTaskType::Http)
				{
					auto const title = ResourceGetString(L"HttpDownloadPauseFailedTitle");
					try
					{
						co_await self->m_taskCommandService->PauseAsync(MakeTaskOperation(selectedTask));
					}
					catch (...)
					{
						ShowHttpCommandError(title, winrt::hresult_error(winrt::to_hresult(), winrt::take_ownership_from_abi).message());
					}
					co_return;
				}
				co_await self->m_taskCommandService->PauseAsync(MakeTaskOperation(selectedTask));
				if (auto dispatcher = self->m_dispatcher)
				{
					dispatcher.TryEnqueue([weak, selectedTask]()
					{
						if (auto current = weak.get())
						{
							selectedTask.State(
								selectedTask.ProgressPercent() >= 100.0
								? winrt::OpenNet::ViewModels::
								DownloadTaskState::Completed
								: winrt::OpenNet::ViewModels::
								DownloadTaskState::Paused);
							selectedTask.DownloadRate(L"0 B/s");
							selectedTask.UploadRate(L"0 B/s");
							selectedTask.DownloadSpeedKB(0);
							current->RebuildFiltered();
						}
					});
				}
			}
			co_return;
		})
			.CanExecute([weak = get_weak()](winrt::Windows::Foundation::IInspectable const&)
		{
			auto self = weak.get();
			return self && self->CanPauseSelectedTask();
		})
			.DependsOn(L"CanPauseSelectedTask")
			.Build();

		// DeleteCommand: Delete only the selected task (not all tasks)
		// Uses AsyncCommandBuilder to avoid blocking the STA thread with Aria2 HTTP calls.
		m_deleteCommand = mvvm::AsyncCommandBuilder<winrt::Windows::Foundation::IInspectable>(*this)
			.ExecuteAsync([weak = get_weak()](winrt::Windows::Foundation::IInspectable const& parameter) -> winrt::Windows::Foundation::IAsyncAction
		{
			auto self = weak.get();
			if (!self) co_return;

			// Capture selection info on the UI thread before switching threads
			auto selectedTask = self->m_selectedTask;
			if (!selectedTask) co_return;

			auto taskId = winrt::to_string(selectedTask.TaskId());
			auto taskType = selectedTask.TaskType();
			auto gid = winrt::to_string(selectedTask.Gid());
			bool const deleteDownloadedFiles = parameter
				? winrt::unbox_value_or<bool>(parameter, false)
				: false;
			bool deletionSucceeded = true;
			winrt::hstring deletionError;
			// Block queued progress callbacks before leaving the UI thread. The set is
			// otherwise read by FindOrCreateHttpItem on the dispatcher thread.
			if (taskType == winrt::OpenNet::ViewModels::DownloadTaskType::Http && !gid.empty())
			{
				self->m_deletedGids.insert(gid);
			}

			try
			{
				co_await self->m_taskCommandService->DeleteAsync(
					MakeTaskOperation(selectedTask, deleteDownloadedFiles));
			}
			catch (const std::exception& ex)
			{
				deletionSucceeded = false;
				deletionError = winrt::to_hstring(ex.what());
				OutputDebugStringW((L"DeleteCommand backend error: " + std::wstring(winrt::to_hstring(ex.what()).c_str()) + L"\n").c_str());
			}
			catch (...)
			{
				deletionSucceeded = false;
				deletionError = L"The download engine did not release the task or its files.";
			}
			if (deletionSucceeded && !taskId.empty())
			{
				std::lock_guard lock(self->m_progressSnapshotMutex);
				self->m_progressSnapshots.erase(taskId);
			}

			// Back to UI thread for observable collection mutation
			auto dispatcher = self->m_dispatcher;
			if (!dispatcher) co_return;
			if (!deletionSucceeded)
			{
				dispatcher.TryEnqueue([weak, gid, deletionError]()
				{
					if (auto current = weak.get())
					{
						if (!gid.empty()) current->m_deletedGids.erase(gid);
						current->m_taskDeletionFailed(*current, deletionError);
					}
				});
				co_return;
			}
			dispatcher.TryEnqueue([weak, selectedTask]()
			{
				auto self = weak.get();
				if (!self) return;

				auto& tasks = self->m_tasks;
				for (uint32_t i = 0; i < tasks.Size(); ++i)
				{
					if (tasks.GetAt(i) == selectedTask)
					{
						tasks.RemoveAt(i);
						break;
					}
				}

				self->m_selectedTask = nullptr;
				self->RebuildFiltered();
			});
			co_return;
		})
			.CanExecute([weak = get_weak()](winrt::Windows::Foundation::IInspectable const&)
		{
			auto self = weak.get();
			return self && static_cast<bool>(self->m_selectedTask);
		})
			.DependsOn(L"SelectedTask")
			.Build();

		// ExportCommand: Export tasks to a file
		m_exportCommand = mvvm::AsyncCommandBuilder<winrt::Windows::Foundation::IInspectable>(*this)
			.ExecuteAsync([](winrt::Windows::Foundation::IInspectable const&) -> winrt::Windows::Foundation::IAsyncAction
		{
			co_await winrt::resume_background();
			auto& mgr = ::OpenNet::Core::P2PManager::Instance();
			if (mgr.StateManager())
			{
				// Use a default export path in LocalFolder
				auto localFolder = winrt::Windows::Storage::ApplicationData::Current().LocalFolder();
				std::wstring exportPath = localFolder.Path().c_str();
				exportPath += L"\\tasks_export.dat";
				co_await mgr.ExportTasksAsync(exportPath);
			}
			co_return;
		})
			.Build();

		// ImportCommand: Import tasks from a file
		m_importCommand = mvvm::AsyncCommandBuilder<winrt::Windows::Foundation::IInspectable>(*this)
			.ExecuteAsync([weak = get_weak()](winrt::Windows::Foundation::IInspectable const&) -> winrt::Windows::Foundation::IAsyncAction
		{
			co_await winrt::resume_background();
			auto& mgr = ::OpenNet::Core::P2PManager::Instance();
			if (mgr.StateManager())
			{
				// Use a default import path in LocalFolder
				auto localFolder = winrt::Windows::Storage::ApplicationData::Current().LocalFolder();
				std::wstring importPath = localFolder.Path().c_str();
				importPath += L"\\tasks_export.dat";
				bool result = co_await mgr.ImportTasksAsync(importPath);
				if (result)
				{
					if (auto self = weak.get())
					{
						self->LoadSavedTasks();
					}
				}
			}
			co_return;
		})
			.Build();

	}

	void TasksViewModel::Initialize()
	{
		if (m_initialized.exchange(true)) return;
		auto weak = get_weak();
		m_torrentCallbackRegistration = ::OpenNet::Core::P2PManager::Instance().SetTaskCallbacks(
			[weak](::OpenNet::Core::Torrent::LibtorrentHandle::ProgressEvent const& event)
		{
			if (auto self = weak.get()) self->OnProgress(event);
		},
			[weak](std::string const& taskId, std::string const& name)
		{
			if (auto self = weak.get()) self->OnFinished(taskId, name);
		},
			[weak](std::string const& message)
		{
			if (auto self = weak.get()) self->OnError(message);
		});

		auto& downloadManager = ::OpenNet::Core::DownloadManager::Instance();
		m_httpCallbackRegistration = downloadManager.SetHttpTaskCallbacks(
			[weak](::OpenNet::Core::HttpTaskProgress const& progress)
		{
			if (auto self = weak.get()) self->OnHttpProgress(progress);
		},
			[weak](std::string const& gid, std::string const& name)
		{
			if (auto self = weak.get()) self->OnHttpFinished(gid, name);
		},
			[weak](std::string const& gid, std::string const& message)
		{
			if (auto self = weak.get()) self->OnHttpError(gid, message);
		});

		// Start HTTP initialization immediately; task restoration below awaits it so
		// stable recordId/GID mappings exist before any restored row is created.
		auto httpInitialization = ::OpenNet::Core::DownloadManager::Instance().InitializeAsync();

		// Initialize application settings database (used by RSS, UI settings, etc.)
		::OpenNet::Core::AppSettingsDatabase::Instance().Initialize();

		// Initialize speed graph persistence database
		::OpenNet::Core::SpeedGraphDatabase::Instance().Initialize();

		// Initialize IP filter database
		::OpenNet::Core::IPFilterManager::Instance().Initialize();
		::OpenNet::Core::ClientFilterManager::Instance().Initialize();

		// Restore each engine's history independently. Torrent startup may take
		// longer, and must not delay existing HTTP tasks appearing in All Tasks.
		[](auto weak, auto httpInitialization) -> winrt::Windows::Foundation::IAsyncAction
		{
			co_await winrt::resume_background();
			try
			{
				co_await httpInitialization;
			}
			catch (winrt::hresult_error const& error)
			{
				OutputDebugStringW(error.message().c_str());
			}
			if (auto self = weak.get(); self && self->m_initialized.load())
				self->LoadSavedHttpTasks();
		}(weak, httpInitialization);

		[](auto weak) -> winrt::Windows::Foundation::IAsyncAction
		{
			co_await winrt::resume_background();
			co_await ::OpenNet::Core::P2PManager::Instance().EnsureTorrentCoreInitializedAsync();

			// Apply stored IP filter rules to the now-running session
			::OpenNet::Core::IPFilterManager::Instance().ApplyToSession();

			if (auto self = weak.get(); self && self->m_initialized.load())
			{
				self->LoadSavedTasks();
			}
		}(weak);
	}

	void TasksViewModel::Shutdown()
	{
		if (!m_initialized.exchange(false)) return;
		{
			std::lock_guard lock(m_progressSnapshotMutex);
			m_progressSnapshots.clear();
		}
		::OpenNet::Core::P2PManager::Instance().ClearTaskCallbacks(m_torrentCallbackRegistration);
		::OpenNet::Core::DownloadManager::Instance().ClearHttpTaskCallbacks(m_httpCallbackRegistration);
	}

	void TasksViewModel::LoadSavedTasks()
	{
		auto dispatcher = m_dispatcher;
		if (!dispatcher)
			return;

		auto tasks = ::OpenNet::Core::P2PManager::Instance().GetAllTasks();
		auto missingPaths = ::OpenNet::Core::P2PManager::Instance().MissingTaskPaths();
		std::unordered_map<std::string,
			::OpenNet::Core::Torrent::LibtorrentHandle::TorrentDetailInfo> details;
		if (auto* core = ::OpenNet::Core::P2PManager::Instance().TorrentCore())
		{
			for (auto const& task : tasks)
			{
				details.emplace(task.taskId, core->GetTorrentSummary(task.taskId));
			}
		}

		dispatcher.TryEnqueue([weak = get_weak(), tasks = std::move(tasks),
							  missingPaths = std::move(missingPaths),
							  details = std::move(details)]()
		{
			if (auto self = weak.get(); self && self->m_initialized.load())
			{
				for (auto const& task : tasks)
				{
					winrt::hstring name = task.name.empty()
						? winrt::to_hstring(task.magnetUri.substr(0, 40) + "...")
						: winrt::to_hstring(task.name);

					auto const sizeBefore = self->m_tasks.Size();
					auto vm = self->FindOrCreateItemByTaskId(task.taskId, name);
					vm.AddDate(FormatTimestamp(task.addedTimestamp));
					if (self->m_tasks.Size() == sizeBefore) continue;
					vm.TargetPathMissing(missingPaths.contains(task.taskId));
					vm.Transport(L"libtorrent · BitTorrent");


					// Set progress based on status
					if (task.status == 3) // Completed
					{
						vm.Progress(L"100%");
						vm.ProgressPercent(100.0);
						vm.DownloadRate(L"0 KB/s");
					}
					else if (task.totalSize > 0 && task.downloadedSize > 0)
					{
						int percent = static_cast<int>((task.downloadedSize * 100) / task.totalSize);
						wchar_t buf[32];
						swprintf(buf, 32, L"%d%%", percent);
						vm.Progress(buf);
						vm.ProgressPercent(static_cast<double>(percent));
					}
					else
					{
						vm.Progress(L"0%");
						vm.ProgressPercent(0.0);
					}

					switch (task.status)
					{
						case 1:
							// Startup restores the record, not a running torrent session.
							vm.State(winrt::OpenNet::ViewModels::DownloadTaskState::Paused);
							break;
						case 2:
							vm.State(winrt::OpenNet::ViewModels::DownloadTaskState::Paused);
							break;
						case 3:
							vm.State(winrt::OpenNet::ViewModels::DownloadTaskState::Completed);
							break;
						case 4:
							vm.State(winrt::OpenNet::ViewModels::DownloadTaskState::Failed);
							break;
						default:
							vm.State(winrt::OpenNet::ViewModels::DownloadTaskState::Pending);
							break;
					}

					// Format size
					if (task.totalSize > 0)
					{
						wchar_t sizeBuf[64];
						double sizeGB = task.totalSize / (1024.0 * 1024.0 * 1024.0);
						if (sizeGB >= 1.0)
						{
							swprintf(sizeBuf, 64, L"%.2f GB", sizeGB);
						}
						else
						{
							double sizeMB = task.totalSize / (1024.0 * 1024.0);
							swprintf(sizeBuf, 64, L"%.2f MB", sizeMB);
						}
						vm.Size(sizeBuf);
					}
					else
					{
						vm.Size(L"-");
					}

					auto const detailIt = details.find(task.taskId);
					if (detailIt != details.end())
					{
						auto const& detail = detailIt->second;
						vm.DownloadSize(friendlyUnit(detail.sessionDownloaded));
						vm.UploadSize(friendlyUnit(detail.sessionUploaded));
						auto const totalDownloaded = (std::max)(
							detail.allTimeDownloaded, detail.totalDone);
						vm.TotalDownloadSize(friendlyUnit(totalDownloaded));
						vm.TotalUploadSize(friendlyUnit(detail.allTimeUploaded));
						vm.ShareRatio(FormatRatio(
							static_cast<std::uint64_t>((std::max)(std::int64_t{}, detail.allTimeUploaded)),
							static_cast<std::uint64_t>((std::max)(std::int64_t{}, totalDownloaded))));
						vm.Seeds(FormatSeedsPeers(
							detail.numSeeds,
							(std::max)(0, detail.numPeers - detail.numSeeds),
							detail.numComplete, detail.numIncomplete));
						if (detail.completedTimestamp > 0)
							vm.CompletedDate(FormatTimestamp(detail.completedTimestamp));
						else
							vm.CompletedDate(L"-");
					}
					else
					{
						vm.DownloadSize(L"-");
						vm.TotalDownloadSize(friendlyUnit(task.downloadedSize));
						vm.UploadSize(L"-");
						vm.TotalUploadSize(friendlyUnit(task.uploadedSize));
						vm.ShareRatio(FormatRatio(static_cast<std::uint64_t>((std::max)(std::int64_t{}, task.uploadedSize)), static_cast<std::uint64_t>((std::max)(std::int64_t{}, task.downloadedSize))));
						vm.CompletedDate(task.completedTimestamp > 0 ? FormatTimestamp(task.completedTimestamp) : L"-");
						vm.Seeds(L"-");
						vm.Peers(L"-");
					}
				}
				self->RebuildFiltered();
			}
		});

	}

	void TasksViewModel::LoadSavedHttpTasks()
	{
		auto dispatcher = m_dispatcher;
		if (!dispatcher) return;
		auto& state = ::OpenNet::Core::HttpStateManager::Instance();
		state.Initialize();
		auto httpRecords = state.LoadAllRecords();

		dispatcher.TryEnqueue([weak = get_weak(), httpRecords = std::move(httpRecords)]()
		{
			if (auto self = weak.get(); self && self->m_initialized.load())
			{
				for (auto const& rec : httpRecords)
				{
					winrt::hstring name = winrt::to_hstring(rec.name);
					winrt::hstring gid = winrt::to_hstring(rec.lastGid.empty() ? rec.recordId : rec.lastGid);

					auto const stableId = winrt::to_hstring(rec.recordId);
					winrt::OpenNet::ViewModels::TaskViewModel live{ nullptr };
					for (auto const& item : self->m_tasks)
					{
						if (item.TaskType() == winrt::OpenNet::ViewModels::DownloadTaskType::Http
							&& (item.TaskId() == stableId || item.Gid() == gid))
						{
							live = item;
							break;
						}
					}
					if (live)
					{
						live.AddDate(FormatTimestamp(rec.addedTimestamp));
						continue;
					}
					auto vm = self->FindOrCreateHttpItem(gid, name);
					if (!vm) continue;

					// Ensure TaskId always points to the stable recordId
					vm.TaskId(stableId);

					// Set add date
					vm.AddDate(FormatTimestamp(rec.addedTimestamp));
					switch (rec.activeEngine)
					{
						case 2:
							vm.Transport(L"libtorrent · HTTP/P2P");
							break;
						case 1:
							vm.Transport(L"P2P discovery");
							break;
						default:
							vm.Transport(
								rec.transferMode == 1
								? L"aria2 · P2P fallback"
								: L"aria2");
							break;
					}

					// Set progress
					if (rec.status == 3) // Completed
					{
						vm.Progress(L"100%");
						vm.ProgressPercent(100.0);
						vm.DownloadRate(L"0 KB/s");
					}
					else if (rec.totalSize > 0 && rec.completedSize > 0)
					{
						int pct = static_cast<int>((rec.completedSize * 100) / rec.totalSize);
						wchar_t buf[32];
						swprintf(buf, 32, L"%d%%", pct);
						vm.Progress(buf);
						vm.ProgressPercent(static_cast<double>(pct));
					}
					else
					{
						vm.Progress(L"0%");
						vm.ProgressPercent(0.0);
					}

					switch (rec.status)
					{
						case 2:
							vm.State(winrt::OpenNet::ViewModels::DownloadTaskState::Paused);
							break;
						case 3:
							vm.State(winrt::OpenNet::ViewModels::DownloadTaskState::Completed);
							break;
						case 4:
							vm.State(winrt::OpenNet::ViewModels::DownloadTaskState::Failed);
							break;
						default:
							// A saved active status does not confirm that aria2 restored
							// the job. Keep Start available until live progress arrives.
							vm.State(winrt::OpenNet::ViewModels::DownloadTaskState::Pending);
							break;
					}

					// Format size
					if (rec.totalSize > 0)
					{
						wchar_t sizeBuf[64];
						double sizeGB = rec.totalSize / (1024.0 * 1024.0 * 1024.0);
						if (sizeGB >= 1.0)
							swprintf(sizeBuf, 64, L"%.2f GB", sizeGB);
						else
						{
							double sizeMB = rec.totalSize / (1024.0 * 1024.0);
							swprintf(sizeBuf, 64, L"%.2f MB", sizeMB);
						}
						vm.Size(sizeBuf);
					}
					else
					{
						vm.Size(L"-");
					}
					vm.DownloadSize(Core::Utils::Misc::friendlyUnit(static_cast<std::uint64_t>((std::max)(std::int64_t{}, rec.completedSize))));
					vm.TotalDownloadSize(vm.DownloadSize());
					vm.UploadSize(L"-");
					vm.TotalUploadSize(L"-");
					vm.ShareRatio(L"0.00");
					vm.Seeds(L"-");
					vm.Peers(L"-");
					if (rec.completedTimestamp > 0)
						vm.CompletedDate(FormatTimestamp(rec.completedTimestamp));
					else
						vm.CompletedDate(L"-");
				}
				self->RebuildFiltered();
			}
		});
	}

	void TasksViewModel::SelectedTask(winrt::OpenNet::ViewModels::TaskViewModel const& value)
	{
		if (m_selectedTask != value)
		{
			if (m_selectedTask && m_selectedTaskPropertyChangedToken.value)
			{
				m_selectedTask.PropertyChanged(m_selectedTaskPropertyChangedToken);
				m_selectedTaskPropertyChangedToken = {};
			}
			m_selectedTask = value;
			if (m_selectedTask)
			{
				m_selectedTaskPropertyChangedToken = m_selectedTask.PropertyChanged(
					[weak = get_weak()](auto const&, auto const& args)
				{
					if (auto self = weak.get(); self
						&& (args.PropertyName() == L"State"
							|| args.PropertyName() == L"ProgressPercent"))
					{
						self->RaisePropertyChangedEvent({
							L"CanStartSelectedTask", L"CanPauseSelectedTask" });
					}
				});
			}
			RaisePropertyChangedEvent({
				L"SelectedTask", L"HasSelectedTask",
				L"CanStartSelectedTask", L"CanPauseSelectedTask" });
		}
	}

	bool TasksViewModel::CanStartSelectedTask() const
	{
		if (!m_selectedTask) return false;
		auto const state = m_selectedTask.State();
		if (m_selectedTask.TaskType() == winrt::OpenNet::ViewModels::DownloadTaskType::Http
			&& state == winrt::OpenNet::ViewModels::DownloadTaskState::Completed)
			return false;
		return state != winrt::OpenNet::ViewModels::DownloadTaskState::Downloading
			&& state != winrt::OpenNet::ViewModels::DownloadTaskState::Seeding;
	}

	bool TasksViewModel::CanPauseSelectedTask() const
	{
		if (!m_selectedTask) return false;
		auto const state = m_selectedTask.State();
		if (m_selectedTask.TaskType() == winrt::OpenNet::ViewModels::DownloadTaskType::Http
			&& state == winrt::OpenNet::ViewModels::DownloadTaskState::Pending)
			return true;
		return state == winrt::OpenNet::ViewModels::DownloadTaskState::Downloading
			|| state == winrt::OpenNet::ViewModels::DownloadTaskState::Seeding;
	}

	winrt::OpenNet::ViewModels::TaskViewModel TasksViewModel::FindOrCreateItem(winrt::hstring const& name)
	{
		for (auto const& item : m_tasks)
		{
			if (item.Name() == name)
			{
				return item;
			}
		}
		auto vm = winrt::make<winrt::OpenNet::ViewModels::implementation::TaskViewModel>();
		vm.Name(name);
		// Set current time as add date for new items
		auto now = std::chrono::system_clock::now();
		auto timestamp = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
		vm.AddDate(FormatTimestamp(timestamp));
		m_tasks.Append(vm);
		return vm;
	}

	winrt::OpenNet::ViewModels::TaskViewModel TasksViewModel::FindOrCreateItemByTaskId(std::string const& taskId, winrt::hstring const& name)
	{
		auto htaskId = winrt::to_hstring(taskId);
		// First try to find by taskId
		for (auto const& item : m_tasks)
		{
			if (item.TaskType() == winrt::OpenNet::ViewModels::DownloadTaskType::BitTorrent && item.TaskId() == htaskId)
			{
				return item;
			}
		}
		// Fallback: try by name
		for (auto const& item : m_tasks)
		{
			if (item.Name() == name && item.TaskId().empty())
			{
				item.TaskId(htaskId);
				return item;
			}
		}

		auto vm = winrt::make<winrt::OpenNet::ViewModels::implementation::TaskViewModel>();
		vm.Name(name);
		vm.TaskId(htaskId);
		vm.TaskType(winrt::OpenNet::ViewModels::DownloadTaskType::BitTorrent);
		// Date will be set by the caller with the correct timestamp
		m_tasks.Append(vm);
		return vm;
	}

	static winrt::hstring to_hstring_percent(int v)
	{
		wchar_t buf[32];
		swprintf(buf, 32, L"%d%%", v);
		return winrt::hstring{ buf };
	}

	static winrt::hstring to_hstring_rate(int kbps)
	{
		if (kbps > 1024)
		{
			wchar_t buf[64];
			swprintf(buf, 64, L"%.1f MB/s", kbps / 1024.0);
			return winrt::hstring{ buf };
		}
		wchar_t buf[64];
		swprintf(buf, 64, L"%d KB/s", kbps);
		return winrt::hstring{ buf };
	}

	static winrt::hstring FormatRatio(
		std::uint64_t uploaded, std::uint64_t downloaded)
	{
		if (downloaded == 0)
			return uploaded == 0 ? L"0.00" : L"∞";
		return winrt::hstring{ std::format(
			L"{:.2f}", static_cast<double>(uploaded) / downloaded) };
	}

	static winrt::hstring FormatRateConstraint(int const currentRateKB, int const maximumBytes, int const minimumBytes)
	{
		auto formatLimit = [](int const bytes)
		{
			if (bytes >= 1024 * 1024)
				return winrt::hstring{ std::format(L"{:.1f} MiB/s", static_cast<double>(bytes) / (1024.0 * 1024.0)) };
			return winrt::hstring{ std::format(L"{} KiB/s", bytes / 1024) };
		};

		std::wstring value{ to_hstring_rate(currentRateKB).c_str() };
		if (minimumBytes > 0) value += L" > " + std::wstring{ formatLimit(minimumBytes).c_str() };
		if (maximumBytes > 0) value += L" < " + std::wstring{ formatLimit(maximumBytes).c_str() };
		return winrt::hstring{ value };
	}

	static winrt::hstring FormatSeedsPeers(
		int connectedSeeds, int connectedPeers, int knownSeeds, int knownPeers)
	{
		return winrt::hstring{ std::format(
			L"{}/{}[{}/{}]",
			(std::max)(0, connectedSeeds), (std::max)(0, connectedPeers),
			knownSeeds >= 0 ? std::to_wstring(knownSeeds) : L"-",
			knownPeers >= 0 ? std::to_wstring(knownPeers) : L"-") };
	}

	void TasksViewModel::OnProgress(const ::OpenNet::Core::Torrent::LibtorrentHandle::ProgressEvent& e)
	{
		bool payloadChanged = true;
		{
			std::lock_guard lock(m_progressSnapshotMutex);
			auto const previous = m_progressSnapshots.find(e.taskId);
			payloadChanged = previous == m_progressSnapshots.end() || !(previous->second == e);
			if (payloadChanged)
				m_progressSnapshots.insert_or_assign(e.taskId, e);
		}

		auto const hasTorrentUpdatedSubscribers =
			m_torrentUpdatedSubscriberCount.load(std::memory_order_relaxed) != 0;
		if (!payloadChanged && !hasTorrentUpdatedSubscribers) return;

		auto dispatcher = m_dispatcher;
		if (!dispatcher)
			return;
		auto name = winrt::to_hstring(e.name);
		auto taskId = winrt::to_hstring(e.taskId);
		dispatcher.TryEnqueue(
			[weak = get_weak(), name, taskId, e, payloadChanged,
			hasTorrentUpdatedSubscribers]()
		{
			if (auto self = weak.get(); self && self->m_initialized.load())
			{
				// Peer detail data is not part of ProgressEvent equality. When a
				// detail view is subscribed, use every libtorrent update as its
				// invalidation source without penalizing the normal task-list path.
				if (hasTorrentUpdatedSubscribers)
					self->m_torrentUpdated(*self, taskId);
				if (!payloadChanged) return;
				auto sizeBefore = self->m_tasks.Size();
				auto item = self->FindOrCreateItemByTaskId(e.taskId, name);
				item.TargetPathMissing(false);
				item.Transport(L"libtorrent · BitTorrent");
				bool isNewItem = (self->m_tasks.Size() > sizeBefore);
				bool const nameChanged = !name.empty() && item.Name() != name;
				if (nameChanged)
				{
					item.Name(name);
				}
				auto const previousState = item.State();
				auto const nextState = e.isChecking
					? winrt::OpenNet::ViewModels::DownloadTaskState::Checking
					: e.isPaused
					? (e.isFinished
					   ? winrt::OpenNet::ViewModels::DownloadTaskState::Completed
					   : winrt::OpenNet::ViewModels::DownloadTaskState::Paused)
					: ((e.isFinished || e.isSeeding)
					   ? winrt::OpenNet::ViewModels::DownloadTaskState::Seeding
					   : winrt::OpenNet::ViewModels::DownloadTaskState::Downloading);
				item.State(nextState);
				item.Progress(to_hstring_percent(e.progressPercent));
				item.DownloadRate(FormatRateConstraint(e.downloadRateKB, e.downloadLimit, 0));
				item.UploadRate(FormatRateConstraint(e.uploadRateKB, e.uploadLimit, e.minimumUploadRate));
				item.Size(Core::Utils::Misc::friendlyUnit(static_cast<std::uint64_t>((std::max)(std::int64_t{}, e.totalSize))));
				item.DownloadSize(Core::Utils::Misc::friendlyUnit(static_cast<std::uint64_t>((std::max)(std::int64_t{}, e.sessionDownloaded))));
				item.UploadSize(Core::Utils::Misc::friendlyUnit(static_cast<std::uint64_t>((std::max)(std::int64_t{}, e.sessionUploaded))));
				auto const allTimeDownloaded = (std::max)(e.allTimeDownloaded, e.downloadedSize);
				item.TotalDownloadSize(Core::Utils::Misc::friendlyUnit(static_cast<std::uint64_t>((std::max)(std::int64_t{}, allTimeDownloaded))));
				item.TotalUploadSize(Core::Utils::Misc::friendlyUnit(static_cast<std::uint64_t>((std::max)(std::int64_t{}, e.allTimeUploaded))));
				item.ShareRatio(FormatRatio(
					static_cast<std::uint64_t>((std::max)(std::int64_t{}, e.allTimeUploaded)),
					static_cast<std::uint64_t>((std::max)(std::int64_t{}, allTimeDownloaded))));
				item.Seeds(FormatSeedsPeers(
					e.connectedSeeds,
					(std::max)(0, e.connectedPeers - e.connectedSeeds),
					e.knownSeeds, e.knownPeers));
				if (e.completedTimestamp > 0)
					item.CompletedDate(FormatTimestamp(e.completedTimestamp));
				else if (item.CompletedDate().empty())
					item.CompletedDate(L"-");
				item.DownloadSpeedKB(static_cast<uint64_t>(e.downloadRateKB));
				item.ProgressPercent(static_cast<double>(e.progressPercent));
				item.UpdateSpeedGraph(static_cast<double>(e.progressPercent), static_cast<uint64_t>(e.downloadRateKB));
				if (e.downloadRateKB > 0 && e.totalSize > e.downloadedSize)
				{
					auto const seconds = static_cast<std::uint64_t>(
						(e.totalSize - e.downloadedSize) /
						(static_cast<std::int64_t>(e.downloadRateKB) * 1000));
					item.Remaining(winrt::hstring{ std::format(L"{}m {}s", seconds / 60, seconds % 60) });
				}
				else
				{
					item.Remaining(e.isFinished ? L"0" : L"-");
				}
				if (isNewItem || previousState != nextState || (nameChanged && !self->m_searchText.empty()))
					self->RebuildFiltered();
			}
		});
	}

	void TasksViewModel::OnFinished(std::string const& taskId, std::string const& name)
	{
		auto dispatcher = m_dispatcher;
		if (!dispatcher)
			return;
		auto hname = winrt::to_hstring(name);
		dispatcher.TryEnqueue([weak = get_weak(), taskId, hname]()
		{
			if (auto self = weak.get(); self && self->m_initialized.load())
			{
				auto item = self->FindOrCreateItemByTaskId(taskId, hname);
				if (!hname.empty() && item.Name() != hname)
					item.Name(hname);
				item.State(winrt::OpenNet::ViewModels::DownloadTaskState::Completed);
				item.Progress(L"100%");
				item.ProgressPercent(100.0);
				item.DownloadRate(L"0 KB/s");
				item.Remaining(L"0");
				auto const now = std::chrono::duration_cast<std::chrono::seconds>(
					std::chrono::system_clock::now().time_since_epoch()).count();
				item.CompletedDate(FormatTimestamp(now));
				self->RebuildFiltered();
			}
		});
	}

	void TasksViewModel::OnError(std::string const& msg)
	{
		(void)msg;
	}

	// ------------------------------------------------------------------
	//  HTTP (Aria2) helpers & callbacks
	// ------------------------------------------------------------------

	winrt::OpenNet::ViewModels::TaskViewModel TasksViewModel::FindOrCreateHttpItem(winrt::hstring const& gid, winrt::hstring const& name)
	{
		// If this GID was explicitly deleted, do NOT re-create it.
		auto gidStr = winrt::to_string(gid);
		if (m_deletedGids.count(gidStr))
		{
			return nullptr;
		}

		auto const recordId = ::OpenNet::Core::DownloadManager::Instance().GetRecordIdForGid(gidStr);
		if (!recordId.empty())
		{
			auto const stableId = winrt::to_hstring(recordId);
			for (auto const& item : m_tasks)
			{
				if (item.TaskType() == winrt::OpenNet::ViewModels::DownloadTaskType::Http
					&& item.TaskId() == stableId)
				{
					if (item.Gid() != gid) item.Gid(gid);
					return item;
				}
			}
		}

		// Lookup by GID for records that have not been associated yet.
		for (auto const& item : m_tasks)
		{
			if (item.TaskType() == winrt::OpenNet::ViewModels::DownloadTaskType::Http && item.Gid() == gid)
			{
				if (!recordId.empty()) item.TaskId(winrt::to_hstring(recordId));
				return item;
			}
		}
		// Create new
		auto vm = winrt::make<winrt::OpenNet::ViewModels::implementation::TaskViewModel>();
		vm.Name(name.empty() ? gid : name);
		vm.Gid(gid);
		// Use recordId (not GID) as TaskId for HTTP downloads.
		// GIDs are Aria2 session-ephemeral and change across restarts.
		vm.TaskId(recordId.empty() ? gid : winrt::to_hstring(recordId));
		vm.TaskType(winrt::OpenNet::ViewModels::DownloadTaskType::Http);
		auto now = std::chrono::system_clock::now();
		auto ts = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
		vm.AddDate(FormatTimestamp(ts));
		m_tasks.Append(vm);
		return vm;
	}

	static winrt::hstring FormatByteRate(std::uint64_t bytesPerSec)
	{
		wchar_t buf[64];
		double kbs = bytesPerSec / 1024.0;
		if (kbs > 1024.0)
			swprintf(buf, 64, L"%.1f MB/s", kbs / 1024.0);
		else
			swprintf(buf, 64, L"%.0f KB/s", kbs);
		return winrt::hstring{ buf };
	}

	// Do Not Make it const: cannot convert 'this' pointer from 'const TasksViewModel'. The conversion loses qualifiers means const TasksViewModel* → TasksViewModel*, get_weak() returns weak_ptr<const TasksViewModel> in that case, which cannot call non-const member functions.
	void TasksViewModel::OnHttpProgress(::OpenNet::Core::HttpTaskProgress const& progress)
	{
		auto dispatcher = m_dispatcher;
		if (!dispatcher)
			return;

		// Copy values for capture
		auto gid = winrt::to_hstring(progress.gid);
		auto name = winrt::to_hstring(progress.name);
		auto totalLen = progress.totalLength;
		auto completedLen = progress.completedLength;
		auto dlSpeed = progress.downloadSpeed;
		auto ulSpeed = progress.uploadSpeed;
		auto connectedPeers = progress.connectedPeers;
		auto connectedSeeds = progress.connectedSeeds;
		auto percent = progress.progressPercent;
		auto status = progress.status;
		auto engine = progress.engine;

		dispatcher.TryEnqueue([weak = get_weak(), gid, name, totalLen, completedLen, dlSpeed, ulSpeed, connectedPeers, connectedSeeds, percent, status, engine]()
		{
			if (auto self = weak.get(); self && self->m_initialized.load())
			{
				auto sizeBefore = self->m_tasks.Size();
				auto item = self->FindOrCreateHttpItem(gid, name);
				if (!item) return; // GID was deleted
				bool isNewItem = (self->m_tasks.Size() > sizeBefore);

				// aria2 can resolve the filename after the first status update.
				bool const nameChanged = !name.empty() && item.Name() != name;
				if (nameChanged)
					item.Name(name);

				switch (engine)
				{
					case ::OpenNet::Core::HttpTransferEngine::CanonicalHybrid:
						item.Transport(L"libtorrent · HTTP/P2P");
						break;
					case ::OpenNet::Core::HttpTransferEngine::CanonicalProbe:
						item.Transport(L"P2P discovery");
						break;
					default:
						item.Transport(L"aria2");
						break;
				}

				auto const previousState = item.State();
				auto nextState =
					winrt::OpenNet::ViewModels::DownloadTaskState::Pending;
				switch (status)
				{
					case ::OpenNet::Core::Aria2::DownloadStatus::Active:
						nextState =
							winrt::OpenNet::ViewModels::DownloadTaskState::Downloading;
						break;
					case ::OpenNet::Core::Aria2::DownloadStatus::Waiting:
						nextState =
							winrt::OpenNet::ViewModels::DownloadTaskState::Pending;
						break;
					case ::OpenNet::Core::Aria2::DownloadStatus::Paused:
						nextState =
							winrt::OpenNet::ViewModels::DownloadTaskState::Paused;
						break;
					case ::OpenNet::Core::Aria2::DownloadStatus::Complete:
						nextState =
							winrt::OpenNet::ViewModels::DownloadTaskState::Completed;
						break;
					case ::OpenNet::Core::Aria2::DownloadStatus::Error:
					case ::OpenNet::Core::Aria2::DownloadStatus::Removed:
						nextState =
							winrt::OpenNet::ViewModels::DownloadTaskState::Failed;
						break;
					default:
						break;
				}
				item.State(nextState);
				item.Progress(to_hstring_percent(percent));
				item.DownloadRate(FormatByteRate(dlSpeed));
				item.UploadRate(FormatByteRate(ulSpeed));
				item.Size(Core::Utils::Misc::friendlyUnit(totalLen));
				item.DownloadSize(Core::Utils::Misc::friendlyUnit(completedLen));
				item.TotalDownloadSize(Core::Utils::Misc::friendlyUnit(completedLen));
				item.UploadSize(Core::Utils::Misc::friendlyUnit(0));
				item.TotalUploadSize(Core::Utils::Misc::friendlyUnit(0));
				item.ShareRatio(L"0.00");
				if (engine == ::OpenNet::Core::HttpTransferEngine::CanonicalHybrid)
				{
					item.Seeds(FormatSeedsPeers(
						connectedSeeds,
						(std::max)(0, connectedPeers - connectedSeeds),
						-1,
						-1));
					item.Peers(winrt::to_hstring(
						(std::max)(0, connectedPeers - connectedSeeds)));
				}
				else
				{
					item.Seeds(L"-");
					item.Peers(L"-");
				}
				if (nextState == winrt::OpenNet::ViewModels::DownloadTaskState::Completed &&
					(item.CompletedDate().empty() || item.CompletedDate() == L"-"))
				{
					auto const now = std::chrono::duration_cast<std::chrono::seconds>(
						std::chrono::system_clock::now().time_since_epoch()).count();
					item.CompletedDate(FormatTimestamp(now));
				}
				item.DownloadSpeedKB(dlSpeed / 1024);
				item.ProgressPercent(static_cast<double>(percent));
				item.UpdateSpeedGraph(static_cast<double>(percent), dlSpeed / 1024);

				// Estimate remaining time
				if (dlSpeed > 0 && totalLen > completedLen)
				{
					auto remainingSec = (totalLen - completedLen) / dlSpeed;
					wchar_t buf[64];
					if (remainingSec > 3600)
						swprintf(buf, 64, L"%lluh %llum", remainingSec / 3600, (remainingSec % 3600) / 60);
					else if (remainingSec > 60)
						swprintf(buf, 64, L"%llum %llus", remainingSec / 60, remainingSec % 60);
					else
						swprintf(buf, 64, L"%llus", remainingSec);
					item.Remaining(buf);
				}
				else
				{
					item.Remaining(L"-");
				}
				if (isNewItem || previousState != nextState || (nameChanged && !self->m_searchText.empty()))
					self->RebuildFiltered();
			}
		});
	}

	void TasksViewModel::OnHttpFinished(std::string const& gid, std::string const& name)
	{
		auto dispatcher = m_dispatcher;
		if (!dispatcher)
			return;
		auto hgid = winrt::to_hstring(gid);
		auto hname = winrt::to_hstring(name);
		dispatcher.TryEnqueue([weak = get_weak(), hgid, hname]()
		{
			if (auto self = weak.get(); self && self->m_initialized.load())
			{
				auto item = self->FindOrCreateHttpItem(hgid, hname);
				if (!item) return; // GID was deleted
				item.State(winrt::OpenNet::ViewModels::DownloadTaskState::Completed);
				item.Progress(L"100%");
				item.ProgressPercent(100.0);
				item.DownloadRate(L"0 KB/s");
				item.UploadRate(L"0 KB/s");
				item.Remaining(L"0");
				auto const now = std::chrono::duration_cast<std::chrono::seconds>(
					std::chrono::system_clock::now().time_since_epoch()).count();
				item.CompletedDate(FormatTimestamp(now));
				self->RebuildFiltered();
			}
		});
	}

	void TasksViewModel::OnHttpError(std::string const& gid, std::string const& message)
	{
		auto dispatcher = m_dispatcher;
		if (!dispatcher)
			return;
		auto hgid = winrt::to_hstring(gid);
		dispatcher.TryEnqueue([weak = get_weak(), hgid, reason = winrt::to_hstring(message)]()
		{
			if (auto self = weak.get(); self && self->m_initialized.load())
			{
				auto item = self->FindOrCreateHttpItem(hgid, L"");
				if (!item) return; // GID was deleted
				item.State(winrt::OpenNet::ViewModels::DownloadTaskState::Failed);
				item.DownloadRate(L"0 B/s");
				ShowHttpCommandError(item.Name(), reason);
				self->RebuildFiltered();
			}
		});
	}

	void TasksViewModel::ApplyFilter(winrt::hstring const& tag)
	{
		if (tag != m_currentFilter)
		{
			m_currentFilter = tag;
		}
		RebuildFiltered();
	}

	void TasksViewModel::SetSearchFilter(winrt::hstring const& text)
	{
		SearchText(text);
	}

	void TasksViewModel::SearchText(winrt::hstring const& value)
	{
		if (SetProperty(m_searchText, value, L"SearchText")) RebuildFiltered();
	}

	// Helper: case-insensitive substring check
	static bool ContainsIgnoreCase(winrt::hstring const& source, winrt::hstring const& sub)
	{
		if (sub.empty()) return true;
		std::wstring src(source);
		std::wstring s(sub);
		std::transform(src.begin(), src.end(), src.begin(), ::towlower);
		std::transform(s.begin(), s.end(), s.begin(), ::towlower);
		return src.find(s) != std::wstring::npos;
	}

	void TasksViewModel::RebuildFiltered()
	{
		if (!m_dispatcher || m_filterUpdateQueued) return;
		m_filterUpdateQueued = true;
		if (!m_dispatcher.TryEnqueue([weak = get_weak()]()
		{
			auto self = weak.get();
			if (!self) return;
			self->m_filterUpdateQueued = false;
			auto const tag = self->m_currentFilter;
			auto const searchText = self->m_searchText;
			auto const tasks = self->m_tasks;
			auto const filtered = self->m_filteredTasks;

			// Build desired set
			std::vector<winrt::OpenNet::ViewModels::TaskViewModel> desired;
			for (auto const& item : tasks)
			{
				auto const state = item.State();
				bool const completed =
					state
					== winrt::OpenNet::ViewModels::DownloadTaskState::Completed
					|| state
					== winrt::OpenNet::ViewModels::DownloadTaskState::Seeding;
				bool const active =
					state
					== winrt::OpenNet::ViewModels::DownloadTaskState::Downloading
					|| state
					== winrt::OpenNet::ViewModels::DownloadTaskState::Seeding;
				bool include = false;
				if (tag == L"AllTasks")
				{
					include = true;
				}
				else if (tag == L"Downloading")
				{
					include =
						state
						== winrt::OpenNet::ViewModels::DownloadTaskState::Downloading;
				}
				else if (tag == L"Seeding")
				{
					include =
						state
						== winrt::OpenNet::ViewModels::DownloadTaskState::Seeding;
				}
				else if (tag == L"Completed")
				{
					include = completed;
				}
				else if (tag == L"Uncompleted")
				{
					include = !completed;
				}
				else if (tag == L"Active")
				{
					include = active;
				}
				else if (tag == L"Inactive")
				{
					include = !active;
				}
				else
				{
					include = true;
				}

				// Apply search text filter
				if (include && !searchText.empty())
				{
					include = ContainsIgnoreCase(item.Name(), searchText);
				}

				if (include)
				{
					desired.push_back(item);
				}
			}

			// Incremental update: remove items not in desired, add missing items.
			// This avoids clearing the list (which triggers ListView re-entrance animations).

			// 1. Remove items no longer matching
			for (std::int32_t i = static_cast<std::int32_t>(filtered.Size()) - 1; i >= 0; --i)
			{
				auto existing = filtered.GetAt(static_cast<std::uint32_t>(i));
				bool found = false;
				for (auto const& d : desired)
				{
					if (d == existing)
					{
						found = true; break;
					}
				}
				if (!found)
				{
					filtered.RemoveAt(static_cast<std::uint32_t>(i));
				}
			}

			// 2. Add items that are in desired but not yet in filtered
			for (auto const& d : desired)
			{
				bool found = false;
				for (std::uint32_t j = 0; j < filtered.Size(); ++j)
				{
					if (filtered.GetAt(j) == d)
					{
						found = true; break;
					}
				}
				if (!found)
				{
					filtered.Append(d);
				}
			}
		}))
			m_filterUpdateQueued = false;
	}

	bool TasksViewModel::IsColNameLoad()
	{
		return m_isColNameLoad;
	}
	void TasksViewModel::IsColNameLoad(bool value)
	{
		SetProperty(m_isColNameLoad, value, NAME_OF(TasksViewModel, IsColNameLoad));
		LocalSetting::Set(IsColumnNameLoadKey, value);
	}

	bool TasksViewModel::IsColSizeLoad()
	{
		return m_isColSizeLoad;
	}
	void TasksViewModel::IsColSizeLoad(bool value)
	{
		SetProperty(m_isColSizeLoad, value, NAME_OF(TasksViewModel, IsColSizeLoad));
		LocalSetting::Set(IsColumnSizeLoadKey, value);
	}

	bool TasksViewModel::IsColProgressLoad()
	{
		return m_isColProgressLoad;
	}
	void TasksViewModel::IsColProgressLoad(bool value)
	{
		SetProperty(m_isColProgressLoad, value, NAME_OF(TasksViewModel, IsColProgressLoad));
		LocalSetting::Set(IsColumnProgressLoadKey, value);
	}

	bool TasksViewModel::IsColDownloadSizeLoad()
	{
		return m_isColDownloadSizeLoad;
	}
	void TasksViewModel::IsColDownloadSizeLoad(bool value)
	{
		SetProperty(m_isColDownloadSizeLoad, value, NAME_OF(TasksViewModel, IsColDownloadSizeLoad));
		LocalSetting::Set(IsColumnDownloadSizeLoadKey, value);
	}

	bool TasksViewModel::IsColUploadSizeLoad()
	{
		return m_isColUploadSizeLoad;
	}
	void TasksViewModel::IsColUploadSizeLoad(bool value)
	{
		SetProperty(m_isColUploadSizeLoad, value, NAME_OF(TasksViewModel, IsColUploadSizeLoad));
		LocalSetting::Set(IsColumnUploadSizeLoadKey, value);
	}

	bool TasksViewModel::IsColumnTotalDownloadSizeLoad()
	{
		return m_isColumnTotalDownloadSizeLoad;
	}
	void TasksViewModel::IsColumnTotalDownloadSizeLoad(bool value)
	{
		SetProperty(m_isColumnTotalDownloadSizeLoad, value, NAME_OF(TasksViewModel, IsColumnTotalDownloadSizeLoad));
		LocalSetting::Set(IsColumnTotalDownloadSizeLoadKey, value);
	}

	bool TasksViewModel::IsColumnTotalUploadSizeLoad()
	{
		return m_isColumnTotalUploadSizeLoad;
	}
	void TasksViewModel::IsColumnTotalUploadSizeLoad(bool value)
	{
		SetProperty(m_isColumnTotalUploadSizeLoad, value, NAME_OF(TasksViewModel, IsColumnTotalUploadSizeLoad));
		LocalSetting::Set(IsColumnTotalUploadSizeLoadKey, value);
	}

	bool TasksViewModel::IsColDLRateLoad()
	{
		return m_isColDLRateLoad;
	}
	void TasksViewModel::IsColDLRateLoad(bool value)
	{
		SetProperty(m_isColDLRateLoad, value, NAME_OF(TasksViewModel, IsColDLRateLoad));
		LocalSetting::Set(IsColumnDLRateLoadKey, value);
	}

	bool TasksViewModel::IsColULRateLoad()
	{
		return m_isColULRateLoad;
	}
	void TasksViewModel::IsColULRateLoad(bool value)
	{
		SetProperty(m_isColULRateLoad, value, NAME_OF(TasksViewModel, IsColULRateLoad));
		LocalSetting::Set(IsColumnULRateLoadKey, value);
	}

	bool TasksViewModel::IsColRemainingLoad()
	{
		return m_isColRemainingLoad;
	}
	void TasksViewModel::IsColRemainingLoad(bool value)
	{
		SetProperty(m_isColRemainingLoad, value, NAME_OF(TasksViewModel, IsColRemainingLoad));
		LocalSetting::Set(IsColumnRemainingLoadKey, value);
	}

	bool TasksViewModel::IsColAddDateLoad()
	{
		return m_isColAddDateLoad;
	}
	void TasksViewModel::IsColAddDateLoad(bool value)
	{
		SetProperty(m_isColAddDateLoad, value, NAME_OF(TasksViewModel, IsColAddDateLoad));
		LocalSetting::Set(IsColumnAddDateLoadKey, value);
	}

	bool TasksViewModel::IsColCompletedDateLoad()
	{
		return m_isColCompletedDateLoad;
	}
	void TasksViewModel::IsColCompletedDateLoad(bool value)
	{
		SetProperty(m_isColCompletedDateLoad, value, NAME_OF(TasksViewModel, IsColCompletedDateLoad));
		LocalSetting::Set(IsColumnCompletedDateLoadKey, value);
	}

	bool TasksViewModel::IsColShareRatioLoad()
	{
		return m_isColShareRatioLoad;
	}
	void TasksViewModel::IsColShareRatioLoad(bool value)
	{
		SetProperty(m_isColShareRatioLoad, value, NAME_OF(TasksViewModel, IsColShareRatioLoad));
		LocalSetting::Set(IsColumnShareRatioLoadKey, value);
	}

	bool TasksViewModel::IsColSeedsLoad()
	{
		return m_isColSeedsLoad;
	}
	void TasksViewModel::IsColSeedsLoad(bool value)
	{
		SetProperty(m_isColSeedsLoad, value, NAME_OF(TasksViewModel, IsColSeedsLoad));
		LocalSetting::Set(IsColumnSeedsLoadKey, value);
	}

	bool TasksViewModel::IsColPeersLoad()
	{
		return m_isColPeersLoad;
	}
	void TasksViewModel::IsColPeersLoad(bool value)
	{
		SetProperty(m_isColPeersLoad, value, NAME_OF(TasksViewModel, IsColPeersLoad));
		LocalSetting::Set(IsColumnPeersLoadKey, value);
	}

}
