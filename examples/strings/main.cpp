// Strings: trimming, joining and parsing numbers in different bases.
// Output:
// trimmed: "text"
// joined: a-1-b
// 0x1F = 31, 0b101 = 5, -12 = -12
// "12a": wrong character
// "300": does not fit into 8 bits
#include <mstd/strconcat.hpp>
#include <mstd/strmods.hpp>
#include <mstd/strtonum.hpp>

#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>

int main() {
	std::cout << "trimmed: \"" << mstd::trim("  text \t") << "\"\n";
	std::cout << "joined: " << mstd::concat("a", '-', std::string("1"), "-b") << '\n';

	uint32_t hex	 = 0;
	uint32_t binary	 = 0;
	int32_t negative = 0;
		if (mstd::strtounum("0x1F", hex) && mstd::strtounum("0b101", binary) && mstd::strtonum("-12", negative)) {
			std::cout << "0x1F = " << hex << ", 0b101 = " << binary << ", -12 = " << negative << '\n';
		}

		// expected<uint8_t, number_error>: the number or the reason why there is none
		for (const std::string_view text : { "12a", "300" }) {
			const auto number = mstd::strtounum<uint8_t>(text);
				if (number.has_value()) { std::cout << '"' << text << "\": " << int { *number } << '\n'; }
				else if (number.error() == mstd::number_error::OutOfRange) {
					std::cout << '"' << text << "\": does not fit into 8 bits\n";
				}
				else { std::cout << '"' << text << "\": wrong character\n"; }
		}
	return 0;
}
