#include "utils/log.h"

#include <ISmmPlugin.h>
#include <tier0/icommandline.h>

#include <chrono>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <mutex>
#include <string>

extern ISmmAPI *g_SMAPI;

namespace mmu
{
	const char *g_logTag = "mmu";
}

namespace
{

	mmu::log::Setup g_setup;
	LoggingChannelID_t g_channel = INVALID_LOGGING_CHANNEL_ID;
	std::string g_channelName;
	std::string g_addonName;
	bool g_toFile = false;
	FILE *g_file = nullptr;
	// Date the open file was named after, so a server running past midnight rolls over.
	std::string g_fileDate;
	// Worker threads log too. Never held across a LoggingSystem call, which may lock around the listener.
	std::mutex g_fileMutex;

	std::filesystem::path LogDir()
	{
		return std::filesystem::path(g_SMAPI->GetBaseDir()) / "addons" / g_addonName / "logs";
	}

	std::string Today()
	{
		std::time_t now = std::time(nullptr);
		std::tm tm {};
#ifdef _WIN32
		localtime_s(&tm, &now);
#else
		localtime_r(&now, &tm);
#endif
		char buf[16];
		snprintf(buf, sizeof(buf), "%04d-%02d-%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
		return buf;
	}

	void CloseFile()
	{
		if (g_file)
		{
			fclose(g_file);
			g_file = nullptr;
		}
	}

	void OpenFile()
	{
		if (g_file || g_addonName.empty())
		{
			return;
		}

		std::filesystem::path dir = LogDir();
		std::error_code ec;
		if (!std::filesystem::exists(dir, ec))
		{
			std::filesystem::create_directories(dir, ec);
			if (ec)
			{
				return;
			}
		}

		char name[256];
		if (g_setup.newFilePerDay)
		{
			g_fileDate = Today();
			snprintf(name, sizeof(name), "%s_%s.log", g_addonName.c_str(), g_fileDate.c_str());
		}
		else
		{
			g_fileDate.clear();
			snprintf(name, sizeof(name), "%s.log", g_addonName.c_str());
		}

		g_file = fopen((dir / name).string().c_str(), "a");
	}

	void PurgeOldLogs()
	{
		if (g_setup.retentionDays <= 0 || g_addonName.empty())
		{
			return;
		}

		std::error_code ec;
		std::filesystem::path dir = LogDir();
		if (!std::filesystem::exists(dir, ec) || ec)
		{
			return;
		}

		// Not string(): on Windows it throws for a name outside the code page.
		const std::filesystem::path prefix = g_addonName;
		auto cutoff = std::filesystem::file_time_type::clock::now() - std::chrono::hours(24 * g_setup.retentionDays);
		// increment(ec) and is_regular_file(ec): the throwing forms would end the server on a filesystem error.
		for (std::filesystem::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
		{
			const std::filesystem::directory_entry &entry = *it;
			std::error_code entryEc;
			if (!entry.is_regular_file(entryEc))
			{
				continue;
			}
			const auto &path = entry.path();
			if (path.extension() != ".log" || path.stem().native().rfind(prefix.native(), 0) != 0)
			{
				continue;
			}
			auto writeTime = entry.last_write_time(entryEc);
			if (!entryEc && writeTime < cutoff)
			{
				std::filesystem::remove(path, entryEc);
			}
		}
	}

	// Mirrors this plugin's channel to the log file.
	class FileListener : public ILoggingListener
	{
	public:
		void Log(const LoggingContext_t *pContext, const tchar *pMessage) override
		{
			if (pContext->m_ChannelID != g_channel)
			{
				return;
			}

			std::lock_guard<std::mutex> lock(g_fileMutex);
			if (!g_toFile)
			{
				return;
			}

			if (g_file && g_setup.newFilePerDay && g_fileDate != Today())
			{
				CloseFile();
			}

			OpenFile();
			if (!g_file)
			{
				return;
			}

			std::time_t t = std::time(nullptr);
			std::tm tm {};
#ifdef _WIN32
			localtime_s(&tm, &t);
#else
			localtime_r(&t, &tm);
#endif
			char ts[32];
			std::strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", &tm);

			size_t msgLen = strlen(pMessage);
			bool needsNewline = (msgLen == 0 || pMessage[msgLen - 1] != '\n');
			fprintf(g_file, "[%s] %s%s", ts, pMessage, needsNewline ? "\n" : "");
			fflush(g_file);
		}
	};

	FileListener g_listener;
	bool g_listenerRegistered = false;

} // namespace

namespace mmu
{
	namespace log
	{

		void Init(const Setup &setup)
		{
			{
				std::lock_guard<std::mutex> lock(g_fileMutex);
				g_setup = setup;
				g_channelName = setup.channelName ? setup.channelName : "mmu";
				g_addonName = setup.addonName ? setup.addonName : "";
				g_toFile = setup.toFile;
			}
			g_logTag = g_channelName.c_str();

			// Channels can't be unregistered, reuse one left over from a previous load.
			g_channel = LoggingSystem_FindChannel(g_channelName.c_str());
			if (g_channel == INVALID_LOGGING_CHANNEL_ID)
			{
				LoggingVerbosity_t verbosity = (g_setup.debug || CommandLine()->FindParm("-debug")) ? LV_MAX : LV_DEFAULT;
				g_channel = LoggingSystem_RegisterLoggingChannel(g_channelName.c_str(), nullptr, 0, verbosity, g_setup.color);
			}

			if (!g_listenerRegistered)
			{
				LoggingSystem_RegisterLoggingListener(&g_listener);
				g_listenerRegistered = true;
			}

			PurgeOldLogs();
		}

		void Shutdown()
		{
			if (g_listenerRegistered)
			{
				LoggingSystem_UnregisterLoggingListener(&g_listener);
				g_listenerRegistered = false;
			}
			{
				std::lock_guard<std::mutex> lock(g_fileMutex);
				CloseFile();
			}
			g_channel = INVALID_LOGGING_CHANNEL_ID;
			g_logTag = "mmu";
		}

		void SetToFile(bool enable)
		{
			std::lock_guard<std::mutex> lock(g_fileMutex);
			g_toFile = enable;
			if (!enable)
			{
				CloseFile();
			}
		}

		void SetRetentionDays(int days)
		{
			{
				std::lock_guard<std::mutex> lock(g_fileMutex);
				g_setup.retentionDays = days;
			}
			PurgeOldLogs();
		}

		bool Ready()
		{
			return g_channel != INVALID_LOGGING_CHANNEL_ID;
		}

		LoggingChannelID_t Channel()
		{
			return g_channel;
		}

		const char *Tag()
		{
			return g_logTag;
		}

	} // namespace log
} // namespace mmu
