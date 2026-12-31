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
// From https://github.com/Henonicks/sleep-Deprived_Jonas

#include "sdj/logging.hpp"

#include "bserver/utility.hpp"

void logger::open() {
	if (!std::filesystem::is_directory("../logging")) {
		std::filesystem::create_directory("../logging");
	}
	if (!logfile.stream.is_open()) {
		logfile.stream.open(logfile.filename, std::ofstream::out | std::ofstream::trunc);
	}
}

void logger::truncate(logfile_t& file) {
	if (file.stream.tellp() >= LOGFILE_SIZE_THRESHOLD) {
		file.stream.flush();
		if (file.backup != nullptr) {
			file.backup->stream.close();
			file.backup->stream.clear();
			file.backup->stream.open(file.backup->filename, std::ofstream::out | std::ofstream::trunc);
			file.backup->stream << file.buffer.str() << std::flush;
		}
		file.stream.close();
		file.stream.clear();
		file.buffer.str("");
		file.stream.open(file.filename, std::ofstream::out | std::ofstream::trunc);
	}
}

void logger::log(const std::string_view msg) {
	truncate(logfile);
	std::stringstream log_stream;
	log_stream << '[' << current_date_time() << "]: " << msg << '\n';
	logfile.stream << log_stream.str() << std::flush;
	logfile.buffer << log_stream.str();
}
