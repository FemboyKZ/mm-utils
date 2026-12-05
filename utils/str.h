#ifndef _INCLUDE_MMU_STR_H_
#define _INCLUDE_MMU_STR_H_

#include <algorithm>
#include <cctype>
#include <cstdarg>
#include <cstdio>
#include <string>

namespace str
{
	// ASCII-lowercase a copy of `s`.
	inline std::string ToLower(const std::string &s)
	{
		std::string r = s;
		std::transform(r.begin(), r.end(), r.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		return r;
	}

	// Trim space, tab, CR and LF from both ends.
	inline std::string Trim(const std::string &s)
	{
		size_t start = s.find_first_not_of(" \t\r\n");
		if (start == std::string::npos)
		{
			return "";
		}
		size_t end = s.find_last_not_of(" \t\r\n");
		return s.substr(start, end - start + 1);
	}

	// Strip a trailing :port suffix from an address ("1.2.3.4:27015" -> "1.2.3.4").
	// Splits on the last colon, so plain IPv4 and host names are handled. Not IPv6 aware.
	inline std::string StripPort(const char *addr)
	{
		if (!addr || !addr[0])
		{
			return {};
		}
		std::string s(addr);
		auto colon = s.rfind(':');
		if (colon != std::string::npos)
		{
			return s.substr(0, colon);
		}
		return s;
	}

	// Empty for a malformed format. Consumes `args`.
	inline std::string FormatV(const char *fmt, va_list args)
	{
		va_list sizing;
		va_copy(sizing, args);
		const int length = vsnprintf(nullptr, 0, fmt, sizing);
		va_end(sizing);
		std::string out(length > 0 ? length : 0, '\0');
		if (length > 0)
		{
			vsnprintf(out.data(), out.size() + 1, fmt, args);
		}
		return out;
	}

#if defined(__GNUC__) || defined(__clang__)
	__attribute__((format(printf, 1, 2)))
#endif
	inline std::string Format(const char *fmt, ...)
	{
		va_list args;
		va_start(args, fmt);
		std::string out = FormatV(fmt, args);
		va_end(args);
		return out;
	}
} // namespace str

#endif // _INCLUDE_MMU_STR_H_
