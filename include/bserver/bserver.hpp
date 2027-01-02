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

#include <unordered_set>

#include "bserver/utility.hpp"
#include "bserver/exception.hpp"

#include "henifig/henifig.hpp"
#include "sdj/logging.hpp"
#include "ftm/lib/ftm.hpp"
#include "dpptgg/timestamp.hpp"

#undef CROW_STATIC_DIRECTORY
#undef CROW_STATIC_ENDPOINT
#define CROW_STATIC_DIRECTORY "../resources"
#define CROW_STATIC_ENDPOINT "/<path>"
#include <crow.h>
#include <cpr/cpr.h>

#include "csv2json/csv2json.hpp"

namespace stdfs = std::filesystem;

inline const stdfs::path RESOURCES_PATH = "../resources";
inline const stdfs::path SCRIPTS_PATH = "../scripts";
inline const stdfs::path FTM_SPEC_PATH = "../FTM/resources/specs";

inline std::string WEBSITE_LISTEN_IP;
inline uint16_t WEBSITE_LISTEN_PORT;
inline std::string FUNAMENT_TRACKER_URL;
inline stdfs::path META_PATH;
inline std::string USERNAME;
inline std::string PASSWORD;

enum response_codes : uint16_t {
	OK = 200,
	NO_CONTENT = 204,
	MOVED_PERMANENTLY = 301,
	UNAUTHORISED = 401,
	FORBIDDEN = 403,
	NOT_FOUND = 404,
	UNPROCESSABLE_CONTENT = 422,
	INTERNAL_SERVER_ERROR = 500,
};

inline std::vector <std::string> get_path_points(const std::string_view path) {
	std::vector <std::string> res;
	std::string curr_point;
	for (const char x : path) {
		if (x == '/') {
			if (!curr_point.empty()) {
				res.push_back(curr_point);
				curr_point.clear();
			}
		}
		else {
			curr_point += x;
		}
	}
	if (!curr_point.empty()) {
		res.push_back(curr_point);
	}
	return res;
}

inline std::string to_lower(std::string str) {
	for (char& x : str) {
		x = std::tolower(x);
	}
	return str;
}

inline std::string get_mime_type(const std::string_view path) {
	const size_t pos = path.find_last_of('.');
	return crow::response::get_mime_type(path.substr(pos + 1).data());
}

inline bool is_asset(const std::string_view mime_type) {
	return mime_type.starts_with("audio") || mime_type.starts_with("image") || mime_type.starts_with("video");
}

inline bool is_asset_file(const std::string_view path) {
	const std::string mime_type = get_mime_type(path);
	return mime_type.starts_with("audio") || mime_type.starts_with("image") || mime_type.starts_with("video");
}

struct the_best_middleware_ever_made {
	struct context {};

	void before_handle(crow::request& request, crow::response& response, context&) {
		try {
			logger::log(std::format("In came a request to {}", request.raw_url));
			const auto request_path = get_path_points(request.url);
			stdfs::path curr_path = RESOURCES_PATH;
			const auto get_curr_path = [&curr_path] {
				return curr_path.string().substr(
					RESOURCES_PATH.filename().string().size()
				);
			};
			for (const std::string& x : request_path) {
				bool flag{};
				for (const auto& y : stdfs::directory_iterator(curr_path)) {
					if (to_lower(x) == to_lower(y.path().filename())) {
						curr_path /= y.path().filename();
						flag = true;
						break;
					}
				}
				if (!flag) {
					logger::log("The request hit nothing.");
					response.code = NOT_FOUND;
					return;
				}
			}
			if (is_directory(curr_path)) {
				logger::log("The request hit a directory.");
				std::filesystem::path const redirect_path = curr_path / ".redirect.hfg";
				if (std::filesystem::is_regular_file(redirect_path)) {
					try {
						logger::log("Trying to redirect.");
						const henifig::config_t redirect_config(redirect_path.string());
						response.redirect(redirect_config["Location"]);
						response.end();
					}
					catch (const henifig::parse_exception& e) {
						if (e.report.get_error_code() == henifig::FILE_OPEN_FAILED) {
							logger::log("But there's no redirect config in this directory.");
							response.code = NOT_FOUND;
						}
						else {
							logger::log("The redirect config could not be parsed!");
							response.code = INTERNAL_SERVER_ERROR;
							response.end();
						}
					}
					catch (const henifig::retrieval_exception&) {
						logger::log("Error accessing the redirect path!");
						response.code = INTERNAL_SERVER_ERROR;
						response.end();
					}
					catch (const std::exception& e) {
						logger::log(std::format("Error redirecting! What: {}", e.what()));
						response.code = INTERNAL_SERVER_ERROR;
						response.end();
					}
					return;
				}
				response.code = NOT_FOUND;
			}
			else {
				logger::log("The request hit a file. I'll let Crow handle that one.");
				const std::string curr_path_str = curr_path.string();
				if (is_asset_file(curr_path_str)) {
					response.add_header("Cache-Control", std::format("max-age={}", 6 * 60 * 60));
				}
			}
		}
		catch (const std::exception& e) {
			logger::log(std::format("Uncaught exception while serving! What: {}", e.what()));
			response.code = INTERNAL_SERVER_ERROR;
			response.end();
		}
	}

	void after_handle(crow::request&, crow::response&, context&) {}
};

using crow_app_t = crow::App <the_best_middleware_ever_made>;

inline void configure_website(const std::string_view path) {
	const henifig::config_t config(path);
	WEBSITE_LISTEN_IP = config["WEBSITE_LISTEN_IP"].get <std::string>();
	WEBSITE_LISTEN_PORT = config["WEBSITE_LISTEN_PORT"];
	FUNAMENT_TRACKER_URL = config["FUNAMENT_TRACKER_URL"].get <std::string>();
	META_PATH = config["META_PATH"]; // fym I can assign a value_t to stdfs::path but not std::string
	USERNAME = config["USERNAME"].get <std::string>();
	PASSWORD = config["PASSWORD"].get <std::string>();
}

inline std::string get_tracker_url(const int n) {
	return std::vformat(FUNAMENT_TRACKER_URL, std::make_format_args(n));
}

enum class basic_auth_statuses {
	UNAUTHORISED,
	FORBIDDEN,
	OK,
};

inline bool secure_compare(const std::string_view s1, const std::string_view s2) {
	bool res = true;
	for (int i = 0; i < s1.size(); i++) {
		if (i < s2.size() && s1[i] != s2[i]) {
			res = false;
		}
	}
	return res;
}

inline basic_auth_statuses basic_authorise(const crow::request& request) {
	if (!request.headers.contains("Authorization")) {
		return basic_auth_statuses::UNAUTHORISED;
	}
	const std::string& auth = request.get_header_value("Authorization");
	if (!auth.starts_with("Basic ")) {
		return basic_auth_statuses::UNAUTHORISED;
	}
	const std::string credentials = crow::utility::base64decode(auth.substr(6), auth.size());
	if (credentials.size() >= 1024) {
		return basic_auth_statuses::FORBIDDEN;
	}
	const size_t pos = credentials.find(':');
	const auto username = std::string_view(credentials).substr(0, pos);
	const auto password = std::string_view(credentials).substr(pos + 1);
	if (username.empty() || password.empty()) {
		return basic_auth_statuses::UNAUTHORISED;
	}
	const bool valid = secure_compare(username, USERNAME) + secure_compare(password, PASSWORD);
	return valid ? basic_auth_statuses::OK : basic_auth_statuses::FORBIDDEN;
}

inline int get_latest_funament() {
	int funament_max{};
	for (const auto& x : stdfs::directory_iterator(RESOURCES_PATH / "FUNaments")) {
		try {
			const int curr = csv2json::stoi(x.path().filename().string());
			if (x.is_directory() && funament_max < curr) {
				funament_max = curr;
			}
		}
		catch (...) {}
	}
	return funament_max;
}

inline void register_dynamic_endpoints(crow_app_t& app) {
	CROW_ROUTE(app, "/FUNaments/latest/leaderboard.html") ([](crow::response& response) {
		const int funament_max = get_latest_funament();
		if (funament_max == 0) {
			response.code = NOT_FOUND;
		}
		else {
			response.redirect(std::format("/FUNaments/{}/leaderboard.html", funament_max));
		}
		response.end();
	});

	CROW_ROUTE(app, "/FUNaments/<int>/leaderboard.html") ([](const crow::request& request, crow::response& response, const int funament_num) {
		const std::string_view request_relative = std::string_view(request.url).substr(1);
		const auto serve_leaderboard_file = [&request_relative, &response] {
			if (!response.is_completed()) {
				response.set_static_file_info_unsafe(RESOURCES_PATH / request_relative);
				response.end();
			}
		};
		try {
			const stdfs::path relevant_meta_dir = META_PATH / std::format("FUNaments/{}/leaderboard", funament_num);
			const stdfs::path meta_path = relevant_meta_dir / "meta.hfg";
			if (!is_regular_file(meta_path)) {
				serve_leaderboard_file();
				return;
			}
			const std::string meta_path_str = meta_path.string();
			henifig::config_t meta(meta_path_str);
			const time_t now = std::chrono::duration_cast <std::chrono::seconds>(std::chrono::utc_clock::now().time_since_epoch()).count();
			const time_t event_start = meta["event_start"];
			const auto event_month = static_cast <unsigned>(std::chrono::year_month_day(std::chrono::floor <std::chrono::days>(std::chrono::sys_time(std::chrono::seconds(event_start)))).month()); // evil amalgamation of bullshit to get the month of the event start
			const std::string& scrim_type = meta["scrim_type"];
			const int max_matches = meta["max_matches"];
			const bool ended = meta["ended"];
			const bool active = meta["active"];
			if (event_start <= now) {
				std::string funament_num_str = std::to_string(funament_num);
				if (active) {
					std::ofstream match_file(relevant_meta_dir / "matches.csv");
					if (!match_file.is_open()) {
						logger::log("Failed to open the match file!");
						response.code = INTERNAL_SERVER_ERROR;
						response.end();
						return;
					}
					const std::string curr_tracker_url = get_tracker_url(funament_num);
					const cpr::Response r = cpr::Get(cpr::Url(get_tracker_url(funament_num)));
					if (r.status_code / 100 != 2) {
						logger::log(std::format("Failed to access the tracker! Status: {}, Body: {}", r.status_code, r.text));
						response.code = INTERNAL_SERVER_ERROR;
						response.end();
						return;
					}
					match_file << r.text;
				}
			}
			else {
				response.code = NOT_FOUND;
				response.end();
				return;
			}
			const bool jolly = event_month == 12 || event_month <= 2;
			const std::string matches_path = relevant_meta_dir / "matches.csv";
			const std::string players_path = relevant_meta_dir / "players.txt";
			const std::string output_path = (RESOURCES_PATH / request_relative);
			const std::string spec_path = (FTM_SPEC_PATH / (scrim_type + ".hfg"));
			try {
				ftm::convert({
					.jolly = jolly,
					.input_file = matches_path,
					.player_file = players_path,
					.output_file = output_path,
					.scrim_type_str = scrim_type,
					.spec_file = spec_path,
					.max_matches = max_matches,
					.funament_number = funament_num,
					.funament_date_time = event_date_time(event_start),
				});
			}
			catch (const std::exception& e) {
				logger::log(std::format("csv-to-html conversion failed! what(): ", e.what()));
			}
			static std::mutex cfg_mutex;
			std::lock_guard L(cfg_mutex);
			if (ended && active) {
				std::string cfg = meta.get_content(); // can't be bothered to make a dump function in Henifig, not at the moment at least
				meta.clear();
				constexpr std::string_view active_slice = "/active\\";
				size_t pos = cfg.find(active_slice);
				pos = cfg.find("true", pos);
				cfg.replace(pos, 4, "false");
				if (cfg.back() != '\n') {
					cfg += '\n';
				}
				std::ofstream cfg_file(meta_path);
				cfg_file << cfg << std::flush;
			}
			serve_leaderboard_file();
		}
		catch (...) {
			response.code = INTERNAL_SERVER_ERROR;
			response.end();
		}
	});

	CROW_ROUTE(app, "/api/FUNaments/<int>/create").methods(crow::HTTPMethod::POST) ([](const crow::request& request, crow::response& response, const int funament_num) {
		try {
			const auto status = basic_authorise(request);
			switch (status) {
			case basic_auth_statuses::UNAUTHORISED:
				response.code = UNAUTHORISED;
				response.end();
				return;
			case basic_auth_statuses::FORBIDDEN:
				response.code = FORBIDDEN;
				response.end();
				return;
			default: break;
			}
			const stdfs::path new_path = META_PATH / "FUNaments" / std::to_string(funament_num) / "leaderboard";
			if (!is_directory(new_path)) {
				if (exists(new_path) || !create_directories(new_path)) {
					response.code = INTERNAL_SERVER_ERROR;
					response.end();
					return;
				}
			}
			dpptgg::datetime event_start_iso;
			std::string timestamp{};
			uint event_duration{};
			std::string scrim_type;
			uint max_matches{};
			bool active{true};
			bool ended{};
			try {
				const auto json = nlohmann::json::parse(request.body);
				if (!json.contains("iso8601")) {
					throw missing_argument_exception("iso8601");
				}
				timestamp = json["iso8601"].get <std::string>();
				event_start_iso = dpptgg::datetime::parse(timestamp);
				if (!json.contains("duration")) {
					throw missing_argument_exception("duration");
				}
				event_duration = csv2json::stoi(json["duration"].get <std::string>());
				if (!json.contains("scrim_type")) {
					throw missing_argument_exception("scrim_type");
				}
				scrim_type = json["scrim_type"].get <std::string>();
				if (ftm::scrim_type_from_str(scrim_type) == ftm::scrim_types::na) {
					throw invalid_argument_exception("scrim_type");
				}
				if (!json.contains("max_matches")) {
					throw missing_argument_exception("max_matches");
				}
				max_matches = csv2json::stoi(json["max_matches"].get <std::string>());
				if (json.contains("active")) { // special case as I might wanna use this to create metadata after a tournament's over
					active = json["active"];
				}
				if (json.contains("ended")) { // same here
					ended = json["ended"];
				}
			}
			catch (const dpptgg::timestamp_exception& e) {
				response.code = UNPROCESSABLE_CONTENT;
				const std::string log = std::format("Improperly formatted timestamp ({}): {}", timestamp, e.what());
				logger::log(response.body = log);
				response.end();
				return;
			}
			catch (const std::exception& e) {
				response.code = UNPROCESSABLE_CONTENT;
				response.end();
				logger::log(std::format("json-related error: {}", e.what()));
				return;
			}
			const stdfs::path meta_path = new_path / "meta.hfg";
			if (exists(meta_path)) {
				if (is_directory(meta_path)) {
					logger::log("Why is there a directory at the meta path?");
					response.code = INTERNAL_SERVER_ERROR;
					response.end();
					return;
				}
				response.body = "FUNament exists";
				response.code = UNPROCESSABLE_CONTENT;
				response.end();
				return;
			}
			// TODO: i should really consider making a dump function in henifig
			try {
				std::ofstream meta_file(meta_path);
				if (!meta_file.is_open()) {
					response.code = INTERNAL_SERVER_ERROR;
					response.end();
					logger::log("Failed to open a meta file stream!");
					return;
				}
				const time_t event_start = get_unix_timestamp(event_start_iso);
				std::stringstream meta_ss;
				meta_ss << "/event_start\\ | " << event_start << '\n';
				meta_ss << "/event_finish\\ | " << event_start + event_duration * 60 << '\n';
				meta_ss << "/scrim_type\\ | \"" << scrim_type << '"' << '\n';
				meta_ss << "/max_matches\\ | " << max_matches << '\n';
				meta_ss << "/active\\ | " << std::boolalpha << active << std::noboolalpha << '\n';
				meta_ss << "/ended\\ | " << std::boolalpha << ended << std::noboolalpha << '\n';
				henifig::config_t meta_config;
				meta_config << meta_ss.str();
				meta_file << meta_ss.str();
			}
			catch (const std::exception& e) {
				logger::log(std::format("Failed to parse or something - what(): {}", e.what()));
				response.code = INTERNAL_SERVER_ERROR;
				response.end();
				return;
			}
		}
		catch (const std::exception& e) {
			logger::log(std::format("Uncaught exception: {}", e.what()));
			response.code = INTERNAL_SERVER_ERROR;
			response.end();
			return;
		}
		response.code = NO_CONTENT;
		response.end();
	});

	// TODO: implement
	// CROW_ROUTE(app, "/api/FUNaments/<int>/end") ([](const crow::request& request, crow::response& response, const int funament_num) {
	//
	// });
}
