// Copyright (c) 2026 Joshua Chen.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "commands.h"
#include "config.h"
#include "db.h"

#include <nlohmann/json.hpp>

#include <sstream>

namespace commands {

	static bool parse_ids(std::string in, char prefix, std::vector<dpp::snowflake>& out) {
		std::replace(in.begin(), in.end(), ',', ' ');
		std::stringstream ss(in);
		std::string token;
		while (ss >> token) {
			if (token.size() > 3 && token[0] == '<' && token[1] == prefix && token.back() == '>') {
				token = token.substr(2, token.size() - 3);
				if (prefix == '@' && token[0] == '!') token.erase(0, 1);
			}
			if (token.empty() || token.size() > 20 || token.find_first_not_of("0123456789") != std::string::npos)
				return false;
			out.push_back(std::strtoull(token.c_str(), nullptr, 10));
		}
		return !out.empty();
	}

	static bool in_guild(dpp::snowflake channel_id, dpp::snowflake g_id) {
		const dpp::channel* ch = dpp::find_channel(channel_id);
		return ch && ch->guild_id == g_id;
	}

	dpp::slashcommand settings_def(dpp::cluster& bot) {
		static const std::vector<std::string> setting_names = {
			"aurachancegain",	"aurapassiveamt",  "auralbozoamt", "auralossamt", "auralosscd",
			"allowed_channels", "specials",		   "non_eng_ch",   "XP_MIN",	  "XP_MAX",
			"XP_COOLDOWN",		"levelup_channel", "sb_channel",   "sb_pos_cost", "sb_neg_cost"};

		dpp::command_option setting_option(dpp::co_string, "setting", "which one", true);
		for (const auto& name : setting_names) {
			setting_option.add_choice(dpp::command_option_choice(name, name));
		}

		return dpp::slashcommand("settings", "server settings", bot.me.id)
			.set_default_permissions(dpp::p_administrator)
			.add_option(dpp::command_option(dpp::co_sub_command, "config", "view or change a setting")
							.add_option(setting_option)
							.add_option(dpp::command_option(dpp::co_string, "value", "new value", false)))
			.add_option(dpp::command_option(dpp::co_sub_command, "levelrole", "assign a role to a level")
							.add_option(dpp::command_option(dpp::co_integer, "level", "level threshold", true))
							.add_option(dpp::command_option(dpp::co_role, "role", "role to grant", true)))
			.add_option(dpp::command_option(dpp::co_sub_command, "xpboostrole", "assign a role to an xp boost")
							.add_option(dpp::command_option(dpp::co_integer, "mult", "xp boost amt", true))
							.add_option(dpp::command_option(dpp::co_role, "role", "role to grant", true)))
			.add_option(dpp::command_option(dpp::co_sub_command, "aurarole", "assign a role to an aura rank slot")
							.add_option(dpp::command_option(dpp::co_string, "position", "which rank slot", true)
											.add_choice(dpp::command_option_choice("no1", std::string("no1")))
											.add_choice(dpp::command_option_choice("no2", std::string("no2")))
											.add_choice(dpp::command_option_choice("no3", std::string("no3")))
											.add_choice(dpp::command_option_choice("bot1", std::string("bot1")))
											.add_choice(dpp::command_option_choice("bot2", std::string("bot2")))
											.add_choice(dpp::command_option_choice("bot3", std::string("bot3"))))
							.add_option(dpp::command_option(dpp::co_role, "role", "role to assign", true)));
	}

	void handle_settings(const dpp::slashcommand_t& event, dpp::cluster& bot) {
		auto cmd = event.command.get_command_interaction();
		std::string scmd = cmd.options[0].name;
		dpp::snowflake g_id = event.command.guild_id;

		if (scmd == "config") {
			std::string target_setting = std::get<std::string>(event.get_parameter("setting"));
			auto val_param = event.get_parameter("value");
			if (!std::holds_alternative<std::string>(val_param)) {
				const std::string key = target_setting == "levelup_channel" ? "lvl_ch" : target_setting;
				std::string cur = db::get_setting_str(g_id, key, "not set");
				event.reply(dpp::message(target_setting + " = `" + cur + "`").set_flags(dpp::m_ephemeral));
				return;
			}
			std::string new_val = std::get<std::string>(val_param);

			if (target_setting == "allowed_channels" || target_setting == "specials" ||
				target_setting == "non_eng_ch" || target_setting == "levelup_channel" ||
				target_setting == "sb_channel") {
				const bool users = target_setting == "specials";
				const bool list = users || target_setting == "allowed_channels";
				std::vector<dpp::snowflake> ids;

				bool ok = new_val == "none" || parse_ids(new_val, users ? '@' : '#', ids);
				if (!list && ids.size() > 1) ok = false;
				if (!users) {
					for (auto id : ids)
						if (!in_guild(id, g_id)) ok = false;
				}
				if (!ok) {
					event.reply(dpp::message(users	? "provide user mentions or IDs, or none."
											 : list ? "provide channels from this server, or none."
													: "provide one channel from this server, or none.")
									.set_flags(dpp::m_ephemeral));
					return;
				}

				std::string stored;
				for (auto id : ids)
					stored += (stored.empty() ? "" : ",") + std::to_string(id);
				if (!list && ids.empty()) stored = "0";
				const dpp::snowflake first = ids.empty() ? dpp::snowflake(0) : ids.front();

				auto& conf = config::guild_configs[g_id];
				if (target_setting == "allowed_channels")
					conf.allowed_channels = ids;
				else if (users)
					conf.specials = ids;
				else if (target_setting == "non_eng_ch")
					conf.non_eng_ch = first;
				else if (target_setting == "levelup_channel")
					conf.lvl_ch = first;

				db::set_setting(g_id, target_setting == "levelup_channel" ? "lvl_ch" : target_setting, stored);
			} else if (target_setting == "sb_pos_cost" || target_setting == "sb_neg_cost") {
				try {
					int cost = std::stoi(new_val);
					if (cost < 0) {
						event.reply(dpp::message("cost must be >= 0.").set_flags(dpp::m_ephemeral));
						return;
					}
					db::set_setting(g_id, target_setting, cost);
				} catch (...) {
					event.reply(dpp::message("invalid value, expected a positive int").set_flags(dpp::m_ephemeral));
					return;
				}
			} else {
				try {
					int rate = std::stoi(new_val);
					db::set_setting(g_id, target_setting, rate);
					if (target_setting == "XP_MIN")
						config::guild_configs[g_id].xp_min = rate;
					else if (target_setting == "XP_MAX")
						config::guild_configs[g_id].xp_max = rate;
					else if (target_setting == "XP_COOLDOWN")
						config::guild_configs[g_id].xp_cooldown = rate;
					else if (target_setting == "aurachancegain")
						config::guild_configs[g_id].aurachancegain = rate;
					else if (target_setting == "aurapassiveamt")
						config::guild_configs[g_id].aurapassiveamt = rate;
				} catch (...) {
					event.reply(dpp::message("invalid value, expected an int").set_flags(dpp::m_ephemeral));
					return;
				}
			}
			event.reply(dpp::message("done!").set_flags(dpp::m_ephemeral));

		} else if (scmd == "levelrole") {
			int64_t level = std::get<int64_t>(event.get_parameter("level"));
			dpp::snowflake role = std::get<dpp::snowflake>(event.get_parameter("role"));

			std::string json_str = db::get_setting_str(g_id, "xp_level_roles", "{}");
			try {
				nlohmann::json roles_map = nlohmann::json::parse(json_str);
				roles_map[std::to_string(level)] = std::to_string(role);
				db::set_setting(g_id, "xp_level_roles", roles_map.dump());
				event.reply(dpp::message("level " + std::to_string(level) + " > <@&" + std::to_string(role) + ">")
								.set_flags(dpp::m_ephemeral));
			} catch (...) { event.reply(dpp::message("failed to update level roles").set_flags(dpp::m_ephemeral)); }

		} else if (scmd == "xpboostrole") {
			int64_t boost = std::get<int64_t>(event.get_parameter("mult"));
			dpp::snowflake role = std::get<dpp::snowflake>(event.get_parameter("role"));

			std::string json_str = db::get_setting_str(g_id, "boost_roles", "{}");
			try {
				nlohmann::json roles_map = nlohmann::json::parse(json_str);
				roles_map[std::to_string(role)] = boost;
				db::set_setting(g_id, "boost_roles", roles_map.dump());
				event.reply(dpp::message("<@&" + std::to_string(role) + "> boost set to +" + std::to_string(boost))
								.set_flags(dpp::m_ephemeral));
			} catch (...) { event.reply(dpp::message("failed").set_flags(dpp::m_ephemeral)); }
		} else if (scmd == "aurarole") {
			std::string pos = std::get<std::string>(event.get_parameter("position"));
			dpp::snowflake role = std::get<dpp::snowflake>(event.get_parameter("role"));

			static const std::map<std::string, std::string> pos_to_key = {
				{"no1", "leader_role"}, {"no2", "num2_role"},  {"no3", "num3_role"},
				{"bot1", "loser_role"}, {"bot2", "bot2_role"}, {"bot3", "bot3_role"},
			};
			auto it = pos_to_key.find(pos);
			if (it == pos_to_key.end()) {
				event.reply(dpp::message("unknown position").set_flags(dpp::m_ephemeral));
				return;
			}
			db::set_setting(g_id, it->second, std::to_string(role));

			auto& conf = config::guild_configs[g_id];
			if (pos == "no1")
				conf.leader_role = role;
			else if (pos == "no2")
				conf.num2_role = role;
			else if (pos == "no3")
				conf.num3_role = role;
			else if (pos == "bot1")
				conf.loser_role = role;
			else if (pos == "bot2")
				conf.bot2_role = role;
			else if (pos == "bot3")
				conf.bot3_role = role;
			conf.update_stupid();

			event.reply(dpp::message(pos + " > <@&" + std::to_string(role) + ">").set_flags(dpp::m_ephemeral));
		}
	}

} // namespace commands
