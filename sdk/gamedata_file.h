#ifndef _INCLUDE_MMU_GAMEDATA_FILE_H_
#define _INCLUDE_MMU_GAMEDATA_FILE_H_

#include "utils/kv_parser.h"
#include "utils/log.h"

#include <cstdint>
#include <cstdlib>
#include <string>
#include <unordered_map>

namespace mmu
{
	// cs2kz-metamod's .games.txt layout: each entry's "windows" or "linux" value is read, a missing or bad one is logged.
	class GameDataFile
	{
	public:
		bool Load(const std::string &path)
		{
			m_path = path;
			m_values.clear();
			return kv::LoadFile(path, &Handler, this);
		}

		const char *Signature(const char *name) const
		{
			const std::string *value = Find(name);
			return value ? value->c_str() : nullptr;
		}

		// Decimal, not negative.
		bool Offset(const char *name, int32_t &out) const
		{
			const std::string *value = Find(name);
			if (!value)
			{
				return false;
			}
			char *end = nullptr;
			const long long parsed = std::strtoll(value->c_str(), &end, 10);
			if (value->empty() || *end || parsed < 0 || parsed > INT32_MAX)
			{
				MMU_LOG_ERROR("%s: \"%s\" is not an offset: \"%s\".\n", m_path.c_str(), name, value->c_str());
				return false;
			}
			out = static_cast<int32_t>(parsed);
			return true;
		}

	private:
#ifdef _WIN32
		static constexpr const char *kPlatform = "windows";
#else
		static constexpr const char *kPlatform = "linux";
#endif

		static void Handler(const std::string &section, const std::string &key, const std::string &value, void *userdata)
		{
			auto *self = static_cast<GameDataFile *>(userdata);
			if (key == kPlatform && !self->m_values.emplace(section, value).second)
			{
				MMU_LOG_WARN("%s: \"%s\" is there twice, the first is used.\n", self->m_path.c_str(), section.c_str());
			}
		}

		const std::string *Find(const char *name) const
		{
			const auto it = m_values.find(name);
			if (it == m_values.end())
			{
				MMU_LOG_ERROR("%s has no %s value for \"%s\".\n", m_path.c_str(), kPlatform, name);
				return nullptr;
			}
			return &it->second;
		}

		std::string m_path;
		std::unordered_map<std::string, std::string> m_values;
	};
} // namespace mmu

#endif // _INCLUDE_MMU_GAMEDATA_FILE_H_
