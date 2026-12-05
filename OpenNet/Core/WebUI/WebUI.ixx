export module OpenNet.Core.WebUI;

import std;

export namespace OpenNet::Core::WebUI
{
	struct WebUIOptions
	{
		std::string address{ "127.0.0.1" };
		std::uint16_t port{ 8080 };
		std::string username{ "admin" };
		std::string password{ "adminadmin" };
		std::string locale{ "en" };
		// "qbittorrent" or "vuetorrent". Both use the same OpenNet Web API.
		std::string frontend{ "qbittorrent" };
		std::filesystem::path assetRoot;
		std::size_t workerThreads{ 4 };
		int sessionTimeoutSeconds{ 3600 };
		int maximumAuthenticationFailures{ 5 };
		int banDurationSeconds{ 3600 };
		std::size_t sessionCountLimit{ 10 };
		bool bypassAuthenticationForLocalhost{ true };
		bool csrfProtection{ true };
		bool hostHeaderValidation{ true };
		bool secureCookie{ true };
		std::string domainList{ "*" };
		std::function<void()> shutdownCallback;
	};

	class WebUIHost final
	{
	public:
		static WebUIHost& Instance();

		WebUIHost(WebUIHost const&) = delete;
		WebUIHost& operator=(WebUIHost const&) = delete;

		bool Start(WebUIOptions options = {});
		bool Restart();
		void Stop() noexcept;

		[[nodiscard]] bool IsRunning() const noexcept;
		[[nodiscard]] std::uint16_t Port() const noexcept;
		[[nodiscard]] std::filesystem::path AssetRoot() const;

	private:
		class Impl;

		WebUIHost();
		~WebUIHost();

		std::unique_ptr<Impl> m_impl;
	};
}

export namespace OpenNet::Core::WebUI
{
	struct WebUIRuntimeStats
	{
		std::uint64_t requests{};
		std::uint64_t requestBytes{};
		std::uint64_t responseBytes{};
		std::uint64_t activeConnections{};
		std::uint64_t failedLogins{};
	};

	bool IsWebUIRunning() noexcept;
	bool StartWebUI();
	bool RestartWebUI();
	void StopWebUI() noexcept;
	WebUIRuntimeStats GetWebUIRuntimeStats() noexcept;
}
