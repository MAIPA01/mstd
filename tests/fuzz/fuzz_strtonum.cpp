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

	// the overload which returns expected gives the same result, a number is out of range only if the syntax is correct
	template<class N>
	void check_expected(const mstd::expected<N, mstd::number_error>& parsed, const bool ok, const N num, const bool is_number) {
		require(parsed.has_value() == ok && (!ok || *parsed == num));
		require(is_number == (ok || parsed.error() == mstd::number_error::OutOfRange));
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
				check_expected(mstd::strtonum<N>(str), ok, num, mstd::isstrnum(str));
			}
			else {
				ok = mstd::strtounum(str, num);
				check_expected(mstd::strtounum<N>(str), ok, num, mstd::isstrunum(str));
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

	template<class N>
	void check_floating_point(const std::string_view str) {
		N num		  = N(0.5);
		const bool ok = mstd::strtofp(str, num);
		require(ok || num == N(0.5));
		check_expected(mstd::strtofp<N>(str), ok, num, mstd::isstrfp(str));
#if _MSTD_HAS_FLOAT_FROM_CHARS
			if (mstd::isstrfp(str)) { // without the signs at the beginning
				const char* const begin = str.data() + str.find_first_not_of("+-");
				N expected				= 0;
				const auto result		= std::from_chars(begin, str.data() + str.size(), expected, std::chars_format::fixed);
				const N value			= num < 0 ? -num : num;
				// numbers out of range: too big ones do not fit, too small ones are close to 0
				require(result.ec == std::errc() ? ok && value == expected : !ok || value < N(1));
			}
#endif
	}
} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, const size_t size) {
	const std::string_view str(reinterpret_cast<const char*>(data), size);
	check_integer<int8_t>(str);
	check_integer<int64_t>(str);
	check_integer<uint16_t>(str);
	check_integer<uint64_t>(str);

	check_floating_point<float>(str);
	check_floating_point<double>(str);
	return 0;
}
