// Sets of enum bits (mstd::flags) with names and iteration over the named values of enums (mstd::enum_range).
// Output:
// rights: Read | Write
// with an unnamed bit: Read | 0x40
// empty: None
// every right: Read Write Execute
// levels: Low High
// codes: 1000 1001
// access: ReadWrite | Run
// shapes: Circle Square
#ifndef MSTD_ENABLE_ENUMS_MACROS
#define MSTD_ENABLE_ENUMS_MACROS
#endif
#include <mstd/flags.hpp>
#include <mstd/macros.hpp>

#include <cstdint>
#include <iostream>
#include <string_view>

namespace app {
	// an enum of bits: None and All (every named bit)
	enum class rights : uint8_t { None = 0, Read = 1u << 0u, Write = 1u << 1u, Execute = 1u << 2u, All = 0b111 };

	[[nodiscard]] constexpr std::string_view to_string(const rights value) noexcept {
			switch (value) {
			case rights::None:	  return "None";
			case rights::Read:	  return "Read";
			case rights::Write:	  return "Write";
			case rights::Execute: return "Execute";
			case rights::All:	  break;
			}
		return "UNKNOWN";
	}

	// rights::Read | rights::Write gives mstd::flags<rights>
	MSTD_FLAGS_OPERATORS(rights)

	// an enumeration: values without a name are skipped
	enum class level : uint8_t { Low = 1, High = 3 };

	[[nodiscard]] constexpr std::string_view to_string(const level value) noexcept {
			switch (value) {
			case level::Low:  return "Low";
			case level::High: return "High";
			}
		return "UNKNOWN";
	}

	// other names of MinNum and MaxNum: specializations of enum_min_num and enum_max_num
	enum code : uint16_t { CodeFirst = 1000, CodeLast = 1001 };

	// the same with macros (MSTD_ENABLE_ENUMS_MACROS or the CMake target mstd::enums_macros): the prefix is added to the
	// names of the enumerators (AccessRead), not to the texts
	// clang-format off
	ENUM_FLAGS((access_right, uint8_t), Access, (Read), (Write), (ReadWrite, AccessRead | AccessWrite), (Run), (Remove))
	ENUM((shape, uint8_t), Shape, (Circle), (Square))
	// clang-format on
} // namespace app

template<>
inline constexpr auto mstd::enum_min_num<app::code> = app::CodeFirst;
template<>
inline constexpr auto mstd::enum_max_num<app::code> = app::CodeLast;

int main() {
	const mstd::flags<app::rights> granted = app::rights::Read | app::rights::Write;
	std::cout << "rights: " << granted << '\n';
	std::cout << "with an unnamed bit: " << (app::rights::Read | mstd::flags<app::rights>(uint8_t { 0x40 })) << '\n';
	std::cout << "empty: " << mstd::flags<app::rights>() << '\n';

	std::cout << "every right:";
		for (const auto right : mstd::enum_range<app::rights>) { std::cout << ' ' << to_string(right); }
	std::cout << "\nlevels:";
		for (const auto level : mstd::enum_range<app::level>) { std::cout << ' ' << to_string(level); }
	std::cout << "\ncodes:";
		for (const auto code : mstd::enum_range<app::code>) { std::cout << ' ' << static_cast<int>(code); }

	std::cout << "\naccess: " << (app::AccessRead | app::AccessWrite | app::AccessRun);
	std::cout << "\nshapes:";
		for (const auto shape : mstd::enum_range<app::shape>) { std::cout << ' ' << shape; }
	std::cout << '\n';
	return 0;
}
