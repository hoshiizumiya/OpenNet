export module OpenNet.Core.P2PManager;

export import std;
export import OpenNet.Core.Content.ContentIdentity;
export import OpenNet.Core.torrentCore.LibtorrentHandle;
export import OpenNet.Core.torrentCore.TorrentStateManager;
export import winrt.Windows.Foundation;

export namespace OpenNet::Core
{
	// 单例设计模式的 P2PManager 类
	class P2PManager
	{
	public:
		// Set and then Get the libtorrent Core
		static P2PManager& Instance();
		// 删除拷贝构造函数与拷贝赋值运算符。
		// 阻止外部复制单例对象，防止出现多个实例。
		// = delete 是 C++11 引入的语法，用于显式禁用函数。
		P2PManager(P2PManager const&) = delete;
		P2PManager& operator=(P2PManager const&) = delete;

		// Core lifecycle
		winrt::Windows::Foundation::IAsyncAction EnsureTorrentCoreInitializedAsync();
		bool IsTorrentCoreInitialized() const noexcept
		{
			return m_isTorrentCoreInitialized.load();
		}
		::OpenNet::Core::Torrent::LibtorrentHandle* TorrentCore() noexcept
		{
			return m_torrentCore.get();
		}
		::OpenNet::Core::Torrent::LibtorrentHandle::SessionStats
			GetSessionStats();
		::OpenNet::Core::Torrent::LibtorrentHandle::SessionStats
			GetPerformanceStats();
		::OpenNet::Core::Torrent::LibtorrentHandle::ListenStatus
			GetListenStatus();
		::OpenNet::Core::Torrent::LibtorrentHandle::LongSeedSessionResult
			OpenLongSeedSession(
				std::string const& sessionId,
				std::vector<std::uint8_t> const& metainfo,
				std::filesystem::path const& localFilePath);
		::OpenNet::Core::Torrent::LibtorrentHandle::LongSeedSessionResult
			OpenLongSeedDownloadSession(
				std::string const& sessionId,
				std::vector<std::uint8_t> const& metainfo,
				std::filesystem::path const& targetFilePath,
				std::vector<std::string> const& urlSeeds = {});

		// Hidden canonical fetch. URL seeds and BitTorrent peers may be mixed
		// because libtorrent owns both the piece picker and the single disk
		// writer. Never point this at a destination concurrently written by
		// aria2 or another independent transfer engine.
		winrt::Windows::Foundation::IAsyncOperation<bool>
			StartLongSeedDownloadAsync(
				::OpenNet::Core::Content::ContentIdentity identity,
				std::filesystem::path targetFilePath,
				std::uint32_t maxPeers = 20,
				std::string sessionId = {},
				std::vector<std::string> urlSeeds = {},
				std::stop_token stopToken = {});
		bool ConnectLongSeedPeer(
			std::string const& sessionId,
			std::string const& address,
			std::uint16_t port,
			bool preferUtp);
		::OpenNet::Core::Torrent::LibtorrentHandle::LongSeedSessionStatus
			GetLongSeedSessionStatus(
				std::string const& sessionId);
		bool PauseLongSeedSession(std::string const& sessionId);
		bool ResumeLongSeedSession(std::string const& sessionId);
		void CloseLongSeedSession(std::string const& sessionId);
		std::vector<::OpenNet::Core::Torrent::LibtorrentHandle::TorrentPeerInfo>
			GetTorrentPeers(std::string const& taskId);

		// State manager access
		::OpenNet::Core::Torrent::TorrentStateManager* StateManager() noexcept
		{
			return m_stateManager.get();
		}

		// 关闭和清理资源
		void Shutdown();

		// Torrent operations
		winrt::Windows::Foundation::IAsyncOperation<bool> AddMagnetAsync(
			std::string magnetUri,
			std::string savePath,
			std::vector<int> const& filePriorities = {},
			std::vector<std::string> const& extraTrackers = {},
			bool startImmediately = true);
		winrt::Windows::Foundation::IAsyncOperation<bool> AddTorrentFileAsync(std::string torrentFilePath, std::string savePath, std::vector<int> const& filePriorities = {}, std::vector<std::string> const& extraTrackers = {}, bool startImmediately = true, bool seedMode = false);

		// Validate saved paths without loading torrents or changing persisted state.
		winrt::Windows::Foundation::IAsyncAction ValidateSavedTaskPathsAsync();
		std::unordered_set<std::string> MissingTaskPaths();

		// Get all saved task metadata
		std::vector<::OpenNet::Core::Torrent::TaskMetadata> GetAllTasks();

		// Import/Export task data
		winrt::Windows::Foundation::IAsyncOperation<bool> ExportTasksAsync(std::wstring filePath);
		winrt::Windows::Foundation::IAsyncOperation<bool> ImportTasksAsync(std::wstring filePath);

		// Callback registration
		using ProgressCb = std::function<void(const ::OpenNet::Core::Torrent::LibtorrentHandle::ProgressEvent&)>;
		using FinishedCb = std::function<void(const std::string&, const std::string&)>;
		using ErrorCb = std::function<void(const std::string&)>;

		// Callbacks run on engine threads. An invocation already in flight can
		// finish after its registration is cleared or replaced.
		std::uint64_t SetTaskCallbacks(ProgressCb progress, FinishedCb finished, ErrorCb error);
		void ClearTaskCallbacks(std::uint64_t registration);

	private:
		enum class InitializationState
		{
			Uninitialized,
			Initializing,
			Initialized,
			ShuttingDown,
		};

		P2PManager() = default;
		~P2PManager() = default;

		void WireCoreCallbacks();
		winrt::fire_and_forget ProbePortAfterStartupAsync();
		struct TaskCallbacks
		{
			ProgressCb progress;
			FinishedCb finished;
			ErrorCb error;
		};
		std::shared_ptr<TaskCallbacks const> GetTaskCallbacks();

		std::unique_ptr<::OpenNet::Core::Torrent::LibtorrentHandle> m_torrentCore;
		std::unique_ptr<::OpenNet::Core::Torrent::TorrentStateManager> m_stateManager;
		std::mutex m_torrentMutex;
		std::unordered_set<std::string> m_missingTaskPaths;
		// Concurrent callers share one attempt and receive its success or
		// failure. This avoids polling forever when initialization fails.
		std::mutex m_lifecycleMutex;
		InitializationState m_initializationState{ InitializationState::Uninitialized };
		std::shared_future<void> m_initializationCompletion;
		std::atomic<bool> m_isTorrentCoreInitialized{ false };

		std::mutex m_cbMutex;
		std::shared_ptr<TaskCallbacks const> m_taskCallbacks;
		std::uint64_t m_taskCallbackRegistration{};
	};
}
