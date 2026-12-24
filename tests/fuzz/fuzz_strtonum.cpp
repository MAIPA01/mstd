// libFuzzer target: number parsing never crashes, agrees with syntax checks and with std::from_chars
#include <charconv>
#include <cstdint>
#include <cstdlib>
#include <mstd/isstrnum.hpp>
#include <mstd/strtonum.hpp>
#include <string_view>

namespace {
	void require(const bool condition) {
			if (!condition) { std::abort(); }
	}

	// plain decimal number: optional single '-' (only for signed types) and digits
	bool is_plain_decimal(std::string_view str, const bool allow_minus) {
			if (allow_minus && !str.empty() && str[0] == '-') { str.remove_prefix(1); }
		return !str.empty() && str.find_first_not_of("0123456789") == std::string_view::npos;
	}

	template<class N>
	void check_integer(const std::string_view str) {
		constexpr N sentinel = 42;
		N num				 = sentinel;
		bool ok				 = false;
			if constexpr (std::is_signed_v<N>) {
				ok = mstd::strtonum(str, num);
				require(!ok || mstd::isstrnum(str));
			}
			else {
				ok = mstd::strtounum(str, num);
				require(!ok || mstd::isstrunum(str));
			}
		require(ok || num == sentinel); // result is changed only on success

			if (is_plain_decimal(str, std::is_signed_v<N>)) {
				N expected		  = 0;
				const auto result = std::from_chars(str.data(), str.data() + str.size(), expected);
				const bool std_ok = result.ec == std::errc() && result.ptr == str.data() + str.size();
				require(ok == std_ok && (!ok || num == expected));
			}

			if (str.size() > 2 && str[0] == '0' && str[1] == 'x') {
				N hex = sentinel;
				require(mstd::strxtonum(str, hex) == ok && (!ok || hex == num));
			}
	}
} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, const size_t size) {
	const std::string_view str(reinterpret_cast<const char*>(data), size);
	check_integer<int8_t>(str);
	check_integer<int64_t>(str);
	check_integer<uint16_t>(str);
	check_integer<uint64_t>(str);

	double value  = 0.5;
	const bool ok = mstd::strtofp(str, value);
	require(ok == mstd::isstrfp(str) && (ok || value == 0.5));
	return 0;
}
