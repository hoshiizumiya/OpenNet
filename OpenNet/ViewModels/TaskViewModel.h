#pragma once
#include "Core/DataGraph/SpeedGraphData.h"

import std;
import winrt_base;
import OpenNet.ViewModels.ObservableMixin;
import winrt.Microsoft.UI.Xaml.Data;
import winrt.Microsoft.UI.Xaml.Media;
import winrt.Windows.UI;

#include "ViewModels/TaskViewModel.g.h"

namespace winrt::OpenNet::ViewModels::implementation
{
	// It actually is the task property. TODO: Remove the "ViewModel" suffix; update to mvvm framework
	struct TaskViewModel : TaskViewModelT<TaskViewModel>, ::OpenNet::ViewModels::ObservableMixin<TaskViewModel>
	{
		TaskViewModel();
		~TaskViewModel();
		static void ReloadProgressAppearance();
		winrt::Windows::UI::Color ProgressHighColor() const;
		winrt::Windows::UI::Color ProgressBaseColor() const;
		bool ShowProgressEffect() const;
		bool ShowProgressColumnEffect() const;
		bool ShowProgressColumnText() const;
		bool ShowProgressRowEffect() const;

		// Make mixin helpers visible
		using ::OpenNet::ViewModels::ObservableMixin<TaskViewModel>::SetProperty;
		using ::OpenNet::ViewModels::ObservableMixin<TaskViewModel>::RaisePropertyChanged;

		// Properties
		winrt::hstring Name() const
		{
			return m_name;
		}
		void Name(winrt::hstring const& v)
		{
			SetProperty(m_name, v, L"Name");
		}

		winrt::hstring Size() const
		{
			return m_size;
		}
		void Size(winrt::hstring const& v)
		{
			SetProperty(m_size, v, L"Size");
		}

		winrt::hstring Progress() const
		{
			return m_progress;
		}
		void Progress(winrt::hstring const& v)
		{
			SetProperty(m_progress, v, L"Progress");
		}

		winrt::hstring DownloadRate() const
		{
			return m_downloadRate;
		}
		void DownloadRate(winrt::hstring const& v)
		{
			SetProperty(m_downloadRate, v, L"DownloadRate");
		}

		winrt::hstring UploadRate() const
		{
			return m_uploadRate;
		}
		void UploadRate(winrt::hstring const& v)
		{
			SetProperty(m_uploadRate, v, L"UploadRate");
		}

		winrt::hstring DownloadSize() const
		{
			return m_downloadSize;
		}
		void DownloadSize(winrt::hstring const& v)
		{
			SetProperty(m_downloadSize, v, L"DownloadSize");
		}

		winrt::hstring UploadSize() const
		{
			return m_uploadSize;
		}
		void UploadSize(winrt::hstring const& v)
		{
			SetProperty(m_uploadSize, v, L"UploadSize");
		}

		winrt::hstring TotalDownloadSize() const
		{
			return m_totalDownloadSize;
		}
		void TotalDownloadSize(winrt::hstring const& v)
		{
			SetProperty(m_totalDownloadSize, v, L"TotalDownloadSize");
		}

		winrt::hstring TotalUploadSize() const
		{
			return m_totalUploadSize;
		}
		void TotalUploadSize(winrt::hstring const& v)
		{
			SetProperty(m_totalUploadSize, v, L"TotalUploadSize");
		}

		winrt::hstring Remaining() const
		{
			return m_remaining;
		}
		void Remaining(winrt::hstring const& v)
		{
			SetProperty(m_remaining, v, L"Remaining");
		}

		winrt::hstring AddDate() const
		{
			return m_addDate;
		}
		void AddDate(winrt::hstring const& v)
		{
			SetProperty(m_addDate, v, L"AddDate");
		}

		winrt::hstring CompletedDate() const
		{
			return m_completedDate;
		}
		void CompletedDate(winrt::hstring const& v)
		{
			SetProperty(m_completedDate, v, L"CompletedDate");
		}

		winrt::hstring ShareRatio() const
		{
			return m_shareRatio;
		}
		void ShareRatio(winrt::hstring const& v)
		{
			SetProperty(m_shareRatio, v, L"ShareRatio");
		}

		winrt::hstring Seeds() const
		{
			return m_seeds;
		}
		void Seeds(winrt::hstring const& v)
		{
			SetProperty(m_seeds, v, L"Seeds");
		}

		winrt::hstring Peers() const
		{
			return m_peers;
		}
		void Peers(winrt::hstring const& v)
		{
			SetProperty(m_peers, v, L"Peers");
		}

		winrt::hstring Transport() const
		{
			return m_transport;
		}
		void Transport(winrt::hstring const& value)
		{
			SetProperty(m_transport, value, L"Transport");
		}

		// Download task type
		winrt::OpenNet::ViewModels::DownloadTaskType TaskType() const
		{
			return m_taskType;
		}
		void TaskType(winrt::OpenNet::ViewModels::DownloadTaskType v)
		{
			if (SetProperty(m_taskType, v, L"TaskType"))
			{
				RaisePropertyChanged(L"ProgressHighColor");
				RaisePropertyChanged(L"ShowProgressEffect");
				RaisePropertyChanged(L"ShowProgressColumnEffect");
				RaisePropertyChanged(L"ShowProgressColumnText");
				RaisePropertyChanged(L"ShowProgressRowEffect");
			}
		}

		winrt::OpenNet::ViewModels::DownloadTaskState State() const
		{
			return m_state;
		}
		void State(winrt::OpenNet::ViewModels::DownloadTaskState value)
		{
			if (SetProperty(m_state, value, L"State"))
			{
				RaisePropertyChanged(L"StateValue");
				RaisePropertyChanged(L"ProgressHighColor");
				RaisePropertyChanged(L"ShowProgressEffect");
				RaisePropertyChanged(L"ShowProgressColumnEffect");
				RaisePropertyChanged(L"ShowProgressColumnText");
				RaisePropertyChanged(L"ShowProgressRowEffect");
			}
		}
		std::int32_t StateValue() const noexcept
		{
			return m_targetPathMissing ? 7 : static_cast<std::int32_t>(m_state);
		}
		bool TargetPathMissing() const noexcept
		{
			return m_targetPathMissing;
		}
		void TargetPathMissing(bool value)
		{
			if (SetProperty(m_targetPathMissing, value, L"TargetPathMissing"))
			{
				RaisePropertyChanged(L"StateValue");
				RaisePropertyChanged(L"ShowProgressEffect");
				RaisePropertyChanged(L"ShowProgressColumnEffect");
				RaisePropertyChanged(L"ShowProgressColumnText");
				RaisePropertyChanged(L"ShowProgressRowEffect");
			}
		}

		// Task identifier — libtorrent taskId or HTTP recordId
		winrt::hstring TaskId() const
		{
			return m_taskId;
		}
		void TaskId(winrt::hstring const& v)
		{
			SetProperty(m_taskId, v, L"TaskId");
		}

		// Aria2 GID (only for HTTP tasks)
		winrt::hstring Gid() const
		{
			return m_gid;
		}
		void Gid(winrt::hstring const& v)
		{
			SetProperty(m_gid, v, L"Gid");
		}

		// Numeric speed value for SpeedGraph
		uint64_t DownloadSpeedKB() const
		{
			return m_downloadSpeedKB;
		}
		void DownloadSpeedKB(uint64_t v)
		{
			SetProperty(m_downloadSpeedKB, v, L"DownloadSpeedKB");
		}

		// Numeric progress percent for SpeedGraph
		double ProgressPercent() const
		{
			return m_progressPercent;
		}
		void ProgressPercent(double v)
		{
			SetProperty(m_progressPercent, v, L"ProgressPercent");
		}

		// SpeedGraph points for visualization
		winrt::Microsoft::UI::Xaml::Media::PointCollection SpeedGraphPoints();

		// Update speed graph with new data
		void UpdateSpeedGraph(double percent, uint64_t speedKB);

	private:
		winrt::hstring m_name;
		winrt::hstring m_size;
		winrt::hstring m_progress;
		winrt::hstring m_downloadRate;
		winrt::hstring m_uploadRate;
		winrt::hstring m_downloadSize;
		winrt::hstring m_uploadSize;
		winrt::hstring m_totalDownloadSize;
		winrt::hstring m_totalUploadSize;
		winrt::hstring m_remaining;
		winrt::hstring m_addDate;
		winrt::hstring m_completedDate;
		winrt::hstring m_shareRatio;
		winrt::hstring m_seeds;
		winrt::hstring m_peers;
		winrt::hstring m_transport;
		winrt::hstring m_gid;
		winrt::hstring m_taskId;
		winrt::OpenNet::ViewModels::DownloadTaskType m_taskType{ winrt::OpenNet::ViewModels::DownloadTaskType::BitTorrent };
		winrt::OpenNet::ViewModels::DownloadTaskState m_state{ winrt::OpenNet::ViewModels::DownloadTaskState::Pending };
		bool m_targetPathMissing{};
		std::uint64_t m_downloadSpeedKB{ 0 };
		double m_progressPercent{ 0.0 };
		SpeedGraphData m_speedGraphData;
	};
}

namespace winrt::OpenNet::ViewModels::factory_implementation
{
	struct TaskViewModel : TaskViewModelT<TaskViewModel, implementation::TaskViewModel>
	{
	};
}
