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

#include <format>

#define CROW_STATIC_DIRECTORY "../resources"
#define CROW_STATIC_ENDPOINT "/<path>"
#include <crow.h>

#include "sdj/logging.hpp"

#include "henifig/henifig.hpp"

inline std::string WEBSITE_LISTEN_IP;
inline uint16_t WEBSITE_LISTEN_PORT;

enum response_codes : uint16_t {
	OK = 200,
	NO_CONTENT = 204,
	MOVED_PERMANENTLY = 301,
	NOT_FOUND = 404,
	INTERNAL_SERVER_ERROR = 500,
};

inline std::vector <std::string> get_path_points(std::string_view const path) {
	std::vector <std::string> res;
	std::string curr_point;
	for (char const x : path) {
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

struct the_best_middleware_ever_made {
	struct context {};

	void before_handle(crow::request& request, crow::response& response, context&) {
		try {
			logger::log(std::format("In came a request to {}", request.raw_url));
			const auto request_path = get_path_points(request.url);
			std::filesystem::path curr_path = "../resources";
			for (const std::string& x : request_path) {
				bool flag{};
				for (const auto& y : std::filesystem::directory_iterator(curr_path)) {
					if (to_lower(x) == to_lower(y.path().filename())) {
						curr_path /= y.path().filename();
						flag = true;
						break;
					}
				}
				if (!flag) {
					logger::log("The request hit nothing.");
					response.code = 404;
					return;
				}
			}
			if (is_directory(curr_path)) {
				logger::log("The request hit a directory.");
				std::filesystem::path const redirect_path = curr_path / ".redirect.hfg";
				if (std::filesystem::is_regular_file(redirect_path)) {
					try {
						logger::log("Trying to redirect.");
						henifig::config_t const redirect_config(redirect_path.string());
						response.redirect(redirect_config["Location"]);
						response.end();
					}
					catch (henifig::parse_exception const& e) {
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
					catch (henifig::retrieval_exception const&) {
						logger::log("Error accessing the redirect path!");
						response.code = INTERNAL_SERVER_ERROR;
						response.end();
					}
					catch (std::exception const& e) {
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
			}
		}
		catch (std::exception const& e) {
			logger::log(std::format("Uncaught exception while serving! What: {}", e.what()));
			response.code = INTERNAL_SERVER_ERROR;
			response.end();
		}
	}

	void after_handle(crow::request&, crow::response&, context&) {}
};

using crow_app_t = crow::App <the_best_middleware_ever_made>;

inline void configure_website(std::string_view const path) {
	const henifig::config_t config(path);
	WEBSITE_LISTEN_IP = config["WEBSITE_LISTEN_IP"].get <std::string>();
	WEBSITE_LISTEN_PORT = config["WEBSITE_LISTEN_PORT"];
}

inline void register_dynamic_endpoints(crow_app_t& app) {
	CROW_ROUTE(app, "/FUNaments/latest/leaderboard.html") ([](crow::response& response) {
		int funament_max{};
		for (const auto& x : std::filesystem::directory_iterator("../resources/FUNaments")) {
			try {
				const int curr = std::stoi(x.path().filename().string());
				if (x.is_directory() && funament_max < curr) {
					funament_max = curr;
				}
			}
			catch (...) {}
		}
		if (funament_max == 0) {
			response.code = NOT_FOUND;
		}
		else {
			response.redirect(std::format("/FUNaments/{}/leaderboard.html", funament_max));
		}
		response.end();
	});
}
