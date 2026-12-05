#ifndef _INCLUDE_MMU_CHAT_COMMAND_H_
#define _INCLUDE_MMU_CHAT_COMMAND_H_

#include <cctype>
#include <string>
#include <vector>

namespace mmu
{
	struct ChatCommand
	{
		// Command name after the prefix, lowercased.
		std::string name;
		// Quote-aware tokens after the name.
		std::vector<std::string> args;
		// Raw text after the name with leading whitespace trimmed, quotes kept.
		std::string argLine;
		// Triggered via a silent prefix, the say message should be suppressed.
		bool silent = false;
	};

	// Strip the outer quotes CS2 wraps around say messages.
	inline std::string StripSayQuotes(const char *rawMessage)
	{
		std::string msg(rawMessage ? rawMessage : "");
		if (msg.size() >= 2 && msg.front() == '"' && msg.back() == '"')
		{
			msg = msg.substr(1, msg.size() - 2);
		}
		// CS2 sends a quote the player typed as U+200B.
		static const std::string typedQuote = "\xE2\x80\x8B";
		for (size_t pos = 0; (pos = msg.find(typedQuote, pos)) != std::string::npos; pos++)
		{
			msg.replace(pos, typedQuote.size(), "\"");
		}
		return msg;
	}

	// Quote-aware split on spaces and tabs, with the quotes dropped.
	// Also the way to read console command args from CCommand::ArgS().
	// The engine tokenizer breaks on ':', which cuts a SteamID apart.
	inline std::vector<std::string> SplitArgs(const std::string &line)
	{
		std::vector<std::string> args;
		std::string current;
		bool inQuotes = false;
		for (char c : line)
		{
			if (c == '"')
			{
				inQuotes = !inQuotes;
			}
			else if ((c == ' ' || c == '\t') && !inQuotes)
			{
				if (!current.empty())
				{
					args.push_back(current);
					current.clear();
				}
			}
			else
			{
				current += c;
			}
		}
		if (!current.empty())
		{
			args.push_back(current);
		}
		return args;
	}

	// Parse a chat message into a command. Each prefix string is a set of trigger characters.
	// A character in both sets is treated as silent.
	// Returns false if the message doesn't start with a prefix or has no command name.
	inline bool ParseChatCommand(const std::string &message, const std::string &normalPrefixes, const std::string &silentPrefixes, ChatCommand &out)
	{
		if (message.size() < 2)
		{
			return false;
		}

		char prefix = message[0];
		if (!silentPrefixes.empty() && silentPrefixes.find(prefix) != std::string::npos)
		{
			out.silent = true;
		}
		else if (!normalPrefixes.empty() && normalPrefixes.find(prefix) != std::string::npos)
		{
			out.silent = false;
		}
		else
		{
			return false;
		}

		std::string rest = message.substr(1);

		// Name runs to the first space or tab.
		size_t space = rest.find_first_of(" \t");
		out.name = (space == std::string::npos) ? rest : rest.substr(0, space);
		if (out.name.empty())
		{
			return false;
		}
		for (char &c : out.name)
		{
			c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		}

		out.argLine.clear();
		if (space != std::string::npos)
		{
			size_t start = rest.find_first_not_of(" \t", space);
			if (start != std::string::npos)
			{
				out.argLine = rest.substr(start);
			}
		}

		out.args = SplitArgs(out.argLine);
		return true;
	}
} // namespace mmu

#endif // _INCLUDE_MMU_CHAT_COMMAND_H_
