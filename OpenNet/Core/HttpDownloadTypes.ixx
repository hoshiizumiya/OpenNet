export module OpenNet.Core.HttpDownloadTypes;

import std;
import OpenNet.Core.Aria2.Aria2Models;

export namespace OpenNet::Core
{
	enum class HttpTransferEngine : std::int32_t
	{
		Aria2 = 0,
		CanonicalProbe = 1,
		CanonicalHybrid = 2,
	};

	struct HttpTaskProgress
	{
		std::string gid;
		std::string name;
		Aria2::DownloadStatus status;
		std::uint64_t totalLength;
		std::uint64_t completedLength;
		std::uint64_t downloadSpeed;
		std::uint64_t uploadSpeed;
		int connectedPeers{};
		int connectedSeeds{};
		int progressPercent; // 0-100
		HttpTransferEngine engine{ HttpTransferEngine::Aria2 };
	};

	struct HttpDownloadProperties
	{
		Aria2::HttpDownloadOptions options;
		std::uint64_t totalLength{};
		bool canEdit{};
	};
}
