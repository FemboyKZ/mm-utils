#ifndef _INCLUDE_MMU_STEAMID_H_
#define _INCLUDE_MMU_STEAMID_H_

#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

// Convert SteamID64 to "X:Y" suffix (the part after STEAM_)
// SBPP stores authids as STEAM_0:X:Y, but queries with REGEXP '^STEAM_[0-9]:X:Y$'
// Steam universe digit can vary, so we store as STEAM_0: but query with regex.
inline std::string SteamID64ToSuffix(uint64_t steamid64)
{
	// SteamID64 format: upper 32 bits = metadata, lower 32 bits = account info
	// Account ID = steamid64 & 0xFFFFFFFF
	// Y = AccountID & 1
	// Z = AccountID >> 1
	uint32_t accountId = static_cast<uint32_t>(steamid64 & 0xFFFFFFFF);
	uint32_t y = accountId & 1;
	uint32_t z = accountId >> 1;
	return std::to_string(y) + ":" + std::to_string(z);
}

inline std::string SteamID64ToAuthId(uint64_t steamid64)
{
	std::string suffix = SteamID64ToSuffix(steamid64);
	return "STEAM_0:" + suffix;
}

// STEAM_X:Y:Z or [U:1:account], in any case, as STEAM_0:Y:Z.
// Empty for anything else, a SteamID64 included, so callers can pick how to treat bare numbers.
inline std::string SteamID2Or3ToAuthId(const std::string &input)
{
	std::string s = input;
	for (char &c : s)
	{
		c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
	}

	// sscanf's %u would also take a sign or spaces.
	const auto plain = [&s](size_t from, size_t to) { return s.find_first_not_of("0123456789:", from) >= to; };

	unsigned int x = 0;
	unsigned int y = 0;
	unsigned int z = 0;
	int end = 0;
	// Y is the account ID's low bit. Any other value would fold into Z as some other player's ID.
	if (sscanf(s.c_str(), "STEAM_%u:%u:%u%n", &x, &y, &z, &end) == 3 && end == static_cast<int>(s.size()) && y <= 1 && plain(6, s.size()))
	{
		return "STEAM_0:" + std::to_string(y) + ":" + std::to_string(z);
	}

	unsigned int universe = 0;
	unsigned int account = 0;
	end = 0;
	if (sscanf(s.c_str(), "[U:%u:%u]%n", &universe, &account, &end) == 2 && end == static_cast<int>(s.size()) && account != 0
		&& plain(3, s.size() - 1))
	{
		return "STEAM_0:" + std::to_string(account & 1) + ":" + std::to_string(account >> 1);
	}

	return "";
}

// Any other upper half would come out as some other player's STEAM_0 form.
inline bool IsPlayerSteamID64(uint64_t steamid64)
{
	return (steamid64 >> 32) == 0x01100001 && static_cast<uint32_t>(steamid64) != 0;
}

// STEAM_X:Y:Z, [U:1:account] or a SteamID64 as a SteamID64. 0 for anything else.
inline uint64_t ParseSteamID64(const std::string &input)
{
	const std::string authid = SteamID2Or3ToAuthId(input);
	unsigned int y = 0;
	unsigned int z = 0;
	if (!authid.empty() && sscanf(authid.c_str(), "STEAM_0:%u:%u", &y, &z) == 2)
	{
		// The account ID is 32 bits.
		const uint64_t account = static_cast<uint64_t>(z) * 2 + y;
		return account != 0 && account <= 0xFFFFFFFFull ? 76561197960265728ull + account : 0;
	}
	if (input.size() != 17 || input.compare(0, 4, "7656") != 0)
	{
		return 0;
	}
	for (char c : input)
	{
		if (!std::isdigit(static_cast<unsigned char>(c)))
		{
			return 0;
		}
	}
	const uint64_t steamid64 = strtoull(input.c_str(), nullptr, 10);
	return IsPlayerSteamID64(steamid64) ? steamid64 : 0;
}

// Empty for anything ParseSteamID64 refuses.
inline std::string NormalizeAuthId(const std::string &input)
{
	const uint64_t steamid64 = ParseSteamID64(input);
	return steamid64 ? SteamID64ToAuthId(steamid64) : std::string();
}

// Extract the "X:Y" suffix from a "STEAM_0:X:Y" auth ID safely.
// Returns the input as-is if the format is unexpected.
inline std::string ExtractAuthSuffix(const std::string &authid)
{
	// Find second colon in "STEAM_0:X:Y" => skip past "STEAM_0:" (8 chars)
	if (authid.size() > 10 && authid[7] == ':' && authid[9] == ':')
	{
		return authid.substr(8);
	}

	// Fallback: try to find first colon manually, return everything after it
	size_t first = authid.find(':');
	if (first != std::string::npos && first + 1 < authid.size())
	{
		return authid.substr(first + 1);
	}

	return authid;
}

#endif // _INCLUDE_MMU_STEAMID_H_
