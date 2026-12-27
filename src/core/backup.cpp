// Copyright (c) 2026 Joshua Chen.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "backup.h"

#include <sqlite3.h>

#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <iostream>
#include <regex>
#include <string>
#include <vector>

namespace backup {

	static std::string db_path() {
		const char* p = std::getenv("DATABASE_PATH");
		return p ? p : "database.sqlite";
	}

	static int backup_days() {
		const char* v = std::getenv("BACKUP_DAYS");
		if (!v) return 3;
		try {
			int n = std::stoi(v);
			return (n > 0) ? n : 3;
		} catch (...) { return 3; }
	}

	static std::string today_stamp() {
		std::time_t t = std::time(nullptr);
		char buf[16];
		std::strftime(buf, sizeof(buf), "%Y-%m-%d", std::localtime(&t));
		return buf;
	}

	static bool snapshot(const std::string& src, const std::string& dst) {
		sqlite3* from = nullptr;
		sqlite3* to = nullptr;
		bool ok = false;

		if (sqlite3_open_v2(src.c_str(), &from, SQLITE_OPEN_READONLY, nullptr) == SQLITE_OK &&
			sqlite3_open(dst.c_str(), &to) == SQLITE_OK) {
			sqlite3_busy_timeout(from, 5000);
			sqlite3_backup* job = sqlite3_backup_init(to, "main", from, "main");
			if (job) {
				int rc = sqlite3_backup_step(job, -1);
				ok = sqlite3_backup_finish(job) == SQLITE_OK && rc == SQLITE_DONE;
			}
			if (!ok) std::cerr << "backup failed: " << sqlite3_errmsg(to) << std::endl;
		}

		sqlite3_close(from);
		sqlite3_close(to);
		return ok;
	}

	void do_backup() {
		namespace fs = std::filesystem;

		std::string src = db_path();
		if (!fs::exists(src)) {
			std::cerr << "source db not found: " << src << std::endl;
			return;
		}

		fs::path sp(src);
		fs::path dir = sp.parent_path();
		std::string stem = sp.stem().string();
		std::string ext = sp.extension().string();
		fs::path dst = dir / (stem + "_" + today_stamp() + ext);

		if (fs::exists(dst)) return;

		fs::path tmp = dst;
		tmp += ".tmp";

		try {
			fs::remove(tmp);
			if (!snapshot(src, tmp.string())) {
				fs::remove(tmp);
				return;
			}
			fs::rename(tmp, dst);
			std::cout << "backup wrote: " << dst << std::endl;
		} catch (const std::exception& e) {
			std::cerr << "backup failed: " << e.what() << std::endl;
			return;
		}

		int keep = backup_days();
		std::regex pat(stem + "_(\\d{4}-\\d{2}-\\d{2})" + ext + "$");
		std::vector<std::pair<std::string, fs::path>> found;
		try {
			for (auto& entry : fs::directory_iterator(dir.empty() ? "." : dir)) {
				std::string fn = entry.path().filename().string();
				std::smatch m;
				if (std::regex_match(fn, m, pat)) found.emplace_back(m[1].str(), entry.path());
			}
		} catch (...) {}

		std::sort(found.begin(), found.end());
		while ((int)found.size() > keep) {
			try {
				fs::remove(found.front().second);
			} catch (...) {}
			found.erase(found.begin());
		}
	}

} // namespace backup
