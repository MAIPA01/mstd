// Strings: trimming, joining and parsing numbers in different bases.
// Output:
// trimmed: "text"
// joined: a-1-b
// 0x1F = 31, 0b101 = 5, -12 = -12
// "12a" is not a number
#include <mstd/strconcat.hpp>
#include <mstd/strmods.hpp>
#include <mstd/strtonum.hpp>

#include <cstdint>
#include <iostream>
#include <string>

int main() {
	std::cout << "trimmed: \"" << mstd::trim("  text \t") << "\"\n";
	std::cout << "joined: " << mstd::concat("a", '-', std::string("1"), "-b") << '\n';

	uint32_t hex	 = 0;
	uint32_t binary	 = 0;
	int32_t negative = 0;
		if (mstd::strtounum("0x1F", hex) && mstd::strtounum("0b101", binary) && mstd::strtonum("-12", negative)) {
			std::cout << "0x1F = " << hex << ", 0b101 = " << binary << ", -12 = " << negative << '\n';
		}

	int32_t wrong = 0;
		if (!mstd::strtonum("12a", wrong)) { std::cout << "\"12a\" is not a number\n"; }
	return 0;
}
