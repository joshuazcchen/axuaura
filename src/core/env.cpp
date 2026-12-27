// Copyright (c) 2026 Joshua Chen.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "env.h"

#include <cstdlib>

namespace env {

	std::string env_str(const std::string& key, const std::string& fallback) {
		const char* v = std::getenv(key.c_str());
		return v ? v : fallback;
	}

	int env_int(const std::string& key, int fallback) {
		try {
			return std::stoi(env_str(key));
		} catch (...) { return fallback; }
	}

	long long env_ll(const std::string& key, int fallback) {
		try {
			return std::stoll(env_str(key));
		} catch (...) { return fallback; }
	}

} // namespace env
