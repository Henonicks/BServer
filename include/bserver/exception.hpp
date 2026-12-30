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

#include <exception>
#include <string>

class invalid_argument_exception : public std::exception {
	std::string message;
public:
	invalid_argument_exception() = delete;

	std::string argument;

	explicit invalid_argument_exception(const std::string_view argument) : argument(argument) {
		message = "Invalid argument: " + this->argument;
	}

	[[nodiscard]] const char* what() const noexcept override {
		return message.c_str();
	}
};

class missing_argument_exception : public std::exception {
	std::string message;
public:
	missing_argument_exception() = delete;

	std::string argument;

	explicit missing_argument_exception(const std::string_view argument) : argument(argument) {
		message = "Missing argument: " + this->argument;
	}

	[[nodiscard]] const char* what() const noexcept override {
		return message.c_str();
	}
};
