/**************************************************************************
 * Copyright 2026 Ramskyi Roman
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at

 * http://www.apache.org/licenses/LICENSE-2.0

 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
***************************************************************************/


#pragma once

#include <ctime>
#include <sstream>
#include <iomanip>

#include <crow/utility.h>

#include "dpptgg/timestamp.hpp"

// stolen from D++ (src/dpp/utility.cpp)
inline std::string current_date_time() {
	const auto t = std::time(nullptr);
	tm timedata{};
	localtime_r(&t, &timedata);
	std::stringstream s;
	s << std::put_time(&timedata, "%Y-%m-%d %H:%M:%S");
	return crow::utility::trim(s.str()).data();
}

inline std::string event_date_time(const time_t event_start) {
	tm timedata{};
	localtime_r(&event_start, &timedata);
	std::stringstream s;
	s << std::put_time(&timedata, "%d.%m.%Y @ %H:%M");
	return crow::utility::trim(s.str()).data();
}

inline time_t get_unix_timestamp(const dpptgg::datetime& datetime) {
	tm timedata = {
		.tm_sec = 0,
		.tm_min = datetime.minute,
		.tm_hour = datetime.hour,
		.tm_mday = datetime.day,
		.tm_mon = datetime.month - 1, // ah yes I love my 0-11 months
		.tm_year = datetime.year - 1900,
	};
	return timegm(&timedata);
}
