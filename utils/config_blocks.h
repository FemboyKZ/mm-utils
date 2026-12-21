#ifndef _INCLUDE_MMU_CONFIG_BLOCKS_H_
#define _INCLUDE_MMU_CONFIG_BLOCKS_H_

#include "utils/command_args.h"
#include "utils/log.h"
#include "utils/sql.h"
#include "utils/str.h"

#include <cctype>
#include <filesystem>
#include <string>
#include <system_error>

namespace mmu
{
	namespace config
	{
		inline void WarnUnknownKey(const std::string &section, const std::string &key)
		{
			MMU_LOG_WARN("%s > %s: unknown key, check its spelling.\n", section.c_str(), key.c_str());
		}

		// mm-cs2menus' removed menu style keys, Menu > Type and Nav*, before that General > MenuType and MenuNav*.
		// Warns that one is no longer used, false for any other key.
		inline bool WarnRemovedMenuKey(const std::string &section, const std::string &key)
		{
			const std::string s = str::ToLower(section);
			const std::string k = str::ToLower(key);
			const bool removed =
				(s == "menu" && (k == "type" || k.rfind("nav", 0) == 0)) || (s == "general" && (k == "menutype" || k.rfind("menunav", 0) == 0));
			if (removed)
			{
				MMU_LOG_WARN("%s > %s: no longer used, remove it.\n", section.c_str(), key.c_str());
			}
			return removed;
		}

		// A non-number keeps `out`, with a warning.
		inline void ApplyIntValue(const std::string &key, const std::string &value, int &out)
		{
			if (!ParseInt(str::Trim(value), out))
			{
				MMU_LOG_WARN("%s: '%s' isn't a number.\n", key.c_str(), value.c_str());
			}
		}

		// 0/1 or false/true. Anything else keeps `out`, with a warning.
		inline void ApplyBoolValue(const std::string &key, const std::string &value, bool &out)
		{
			const std::string v = str::ToLower(str::Trim(value));
			if (v == "0" || v == "false")
			{
				out = false;
			}
			else if (v == "1" || v == "true")
			{
				out = true;
			}
			else
			{
				MMU_LOG_WARN("%s: '%s' isn't 0 or 1.\n", key.c_str(), value.c_str());
			}
		}

		// No ChatPrefix, it needs chat_colors.cpp, which console-only plugins don't build.
		struct GeneralBlock
		{
			std::string commandPrefix = "!";
			std::string silentCommandPrefix = "/";
			std::string defaultLanguage = "en";
		};

		// `key` must be lowercase. Returns false for keys it does not own.
		inline bool ApplyGeneralKey(GeneralBlock &g, const std::string &key, const std::string &value)
		{
			if (key == "commandprefix")
			{
				g.commandPrefix = value;
			}
			else if (key == "silentcommandprefix")
			{
				g.silentCommandPrefix = value;
			}
			else if (key == "defaultlanguage")
			{
				g.defaultLanguage = value;
			}
			else
			{
				return false;
			}
			return true;
		}

		// [Database] connection settings. An "enabled" key, if any, stays with the plugin.
		struct DatabaseBlock
		{
			std::string type = "sqlite"; // "sqlite" or "mysql"
			std::string prefix;          // table-name prefix
			std::string path;            // SQLite: path relative to the game dir
			// SQLite: the default path, and the one of older versions.
			std::string defaultPath;
			std::string oldDefaultPath;
			std::string host = "localhost";
			std::string user = "root";
			std::string pass;
			std::string name;
			int port = 3306;

			static DatabaseBlock Defaults(const char *dbName, const char *sqlitePath, const char *tablePrefix, const char *oldSqlitePath = "")
			{
				DatabaseBlock b;
				b.name = dbName;
				b.path = sqlitePath;
				b.defaultPath = sqlitePath;
				b.oldDefaultPath = oldSqlitePath;
				b.prefix = tablePrefix;
				return b;
			}

			bool operator==(const DatabaseBlock &) const = default;

			bool IsMySQL() const
			{
				return type == "mysql";
			}

			sql::DbType DbType() const
			{
				return IsMySQL() ? sql::DbType::MySQL : sql::DbType::SQLite;
			}

			sql::ConnectParams ToConnectParams() const
			{
				sql::ConnectParams p;
				p.path = path;
				p.host = host;
				p.user = user;
				p.pass = pass;
				p.database = name;
				p.port = port;
				return p;
			}

			// Keeps using a SQLite file at the old default path.
			sql::ConnectParams ToConnectParams(const char *gameDir) const
			{
				sql::ConnectParams p = ToConnectParams();
				if (IsMySQL() || oldDefaultPath.empty() || path != defaultPath)
				{
					return p;
				}
				std::error_code ec;
				const std::filesystem::path dir(gameDir);
				if (!std::filesystem::exists(dir / path, ec) && std::filesystem::exists(dir / oldDefaultPath, ec))
				{
					MMU_LOG_INFO("Database: using the file at its old default path %s.\n", oldDefaultPath.c_str());
					p.path = oldDefaultPath;
				}
				return p;
			}
		};

		// `key` must be lowercase. Returns false for keys it does not own.
		// Aliases cover every spelling the plugins accepted before.
		inline bool ApplyDatabaseKey(DatabaseBlock &db, const std::string &key, const std::string &value)
		{
			if (key == "type")
			{
				db.type = str::ToLower(value);
				if (db.type != "sqlite" && db.type != "mysql")
				{
					MMU_LOG_WARN("Unknown database type '%s' (expected sqlite or mysql), using SQLite.\n", value.c_str());
				}
			}
			else if (key == "prefix")
			{
				// It goes into table names as is.
				db.prefix.clear();
				for (char c : value)
				{
					if (std::isalnum(static_cast<unsigned char>(c)) || c == '_')
					{
						db.prefix += c;
					}
				}
				if (db.prefix != value)
				{
					MMU_LOG_WARN("Database prefix '%s' may only hold letters, digits and underscores, using '%s'.\n", value.c_str(),
								 db.prefix.c_str());
				}
			}
			else if (key == "path" || key == "db_path")
			{
				db.path = value;
			}
			else if (key == "host")
			{
				db.host = value;
			}
			else if (key == "user" || key == "username")
			{
				db.user = value;
			}
			else if (key == "pass" || key == "password")
			{
				db.pass = value;
			}
			else if (key == "database" || key == "name" || key == "dbname")
			{
				db.name = value;
			}
			else if (key == "port")
			{
				ApplyIntValue(key, value, db.port);
			}
			else
			{
				return false;
			}
			return true;
		}

		// Also takes "enabled".
		inline bool ApplyOptionalDatabaseKey(DatabaseBlock &db, bool &enabled, const std::string &key, const std::string &value)
		{
			if (key == "enabled")
			{
				ApplyBoolValue(key, value, enabled);
				return true;
			}
			return ApplyDatabaseKey(db, key, value);
		}

		struct LogBlock
		{
			bool toFile = true;     // mirror log output to addons/<plugin>/logs
			int retentionDays = 30; // delete log files older than this, 0 keeps all
		};

		// `key` must be lowercase. Returns false for keys it does not own.
		inline bool ApplyLogKey(LogBlock &lg, const std::string &key, const std::string &value)
		{
			if (key == "logtofile")
			{
				ApplyBoolValue(key, value, lg.toFile);
			}
			else if (key == "logretentiondays")
			{
				ApplyIntValue(key, value, lg.retentionDays);
			}
			else
			{
				return false;
			}
			return true;
		}

		// Call after each config load.
		inline void ApplyLogBlock(const LogBlock &lg)
		{
			log::SetToFile(lg.toFile);
			log::SetRetentionDays(lg.retentionDays);
		}
	} // namespace config
} // namespace mmu

#endif // _INCLUDE_MMU_CONFIG_BLOCKS_H_
