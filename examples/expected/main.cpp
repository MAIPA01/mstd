// Results of functions which can fail, without exceptions (mstd::expected).
// Output:
// 80: port 80
// http: error: "http" is not a number
// 70000: error: 70000 is not a port
// default: 8080
// closed: nothing to close
#include <mstd/expected.hpp>
#include <mstd/strtonum.hpp>

#include <iostream>
#include <string>
#include <string_view>

namespace {
	mstd::expected<int, std::string> parse_number(const std::string_view text) {
		int number = 0;
			if (!mstd::strtonum(text, number)) { return mstd::unexpected('"' + std::string(text) + "\" is not a number"); }
		return number;
	}

	mstd::expected<int, std::string> check_port(const int number) {
			if (number <= 0 || number > 65'535) { return mstd::unexpected(std::to_string(number) + " is not a port"); }
		return number;
	}

	// a function without a value
	mstd::expected<void, std::string> close(const bool is_open) {
			if (!is_open) { return mstd::unexpected("nothing to close"); }
		return {};
	}
} // namespace

int main() {
		for (const std::string_view text : { "80", "http", "70000" }) {
			// check_port and the function in transform are called only if there was no error before
			const mstd::expected<std::string, std::string> result =
			  parse_number(text).and_then(check_port).transform([](const int port) { return "port " + std::to_string(port); });
				if (result) { std::cout << text << ": " << *result << '\n'; }
				else { std::cout << text << ": error: " << result.error() << '\n'; }
		}

	std::cout << "default: " << parse_number("").value_or(8080) << '\n';
	std::cout << "closed: " << close(false).error_or("yes") << '\n';
	return 0;
}
