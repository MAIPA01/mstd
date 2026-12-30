#include <gtest/gtest.h>
#include <mstd/expected.hpp>
#include <mstd/flags.hpp>
#include <mstd/ordered_map.hpp>
#include <pch.hpp>

#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#ifdef __cpp_lib_expected
#include <expected>
#endif

namespace mstd::test {
	namespace {
		enum class parse_error { Empty, NotDigit };

		constexpr expected<int, parse_error> parse_digit(const std::string_view text) {
				if (text.empty()) { return unexpected(parse_error::Empty); }
				if (text[0] < '0' || text[0] > '9') { return unexpected(parse_error::NotDigit); }
			return text[0] - '0';
		}

		constexpr expected<int, int> half(const int value) {
				if (value % 2 != 0) { return unexpected(value); }
			return value / 2;
		}

		constexpr expected<void, int> check_even(const int value) {
				if (value % 2 != 0) { return unexpected(value); }
			return {};
		}

		constexpr int plus_one(const int value) { return value + 1; }

		/// @brief Counts living objects and throws from the chosen construction or assignment, Id makes different types.
		template<int Id, bool NothrowMove>
		struct tracked {
			[[maybe_unused]] static inline int alive = 0;
			static inline int until_throw			 = -1;

			int value								 = 0;

			tracked(const int new_value) : value(new_value) { // NOLINT(google-explicit-constructor)
				step();
				++alive;
			}

			tracked(const tracked& other) : value(other.value) {
				step();
				++alive;
			}

			tracked(tracked&& other) noexcept(NothrowMove) : value(other.value) {
					if constexpr (!NothrowMove) { step(); }
				++alive;
			}

			tracked& operator=(const tracked& other) {
				step();
				value = other.value;
				return *this;
			}

			tracked& operator=(tracked&& other) noexcept(NothrowMove) {
					if constexpr (!NothrowMove) { step(); }
				value = other.value;
				return *this;
			}

			~tracked() { --alive; }

			friend bool operator==(const tracked& a, const tracked& b) { return a.value == b.value; }

			// by a pointer: clang-tidy does not see the conditions of noexcept
			static void throw_error() { throw std::runtime_error("tracked"); }

			static inline void (*fail)() = &throw_error;

			static void step() {
					if (until_throw == 0) {
						until_throw = -1;
						fail();
					}
					if (until_throw > 0) { --until_throw; }
			}
		};

		/// @brief Runs func with an exception thrown from every step, a and b must have the old or a complete new state.
		template<class V, class R>
		void throw_everywhere(const expected<V, R>& a, const expected<V, R>& b, void (*func)(expected<V, R>&, expected<V, R>&)) {
			expected<V, R> done_a(a), done_b(b);
			func(done_a, done_b);
				for (int step = 0; step != 20; ++step) {
					expected<V, R> x(a), y(b);
					V::until_throw = step;
					R::until_throw = step;
						try {
							func(x, y);
							V::until_throw = R::until_throw = -1;
							EXPECT_TRUE(x == done_a && y == done_b);
						}
						catch (const std::runtime_error&) {
							V::until_throw = R::until_throw = -1;
							EXPECT_EQ(x.has_value(), a.has_value());
							EXPECT_EQ(y.has_value(), b.has_value());
						}
				}
		}

		struct pinned {
			int value;

			explicit constexpr pinned(const int new_value) : value(new_value) {}

			pinned(const pinned&)			 = delete;
			pinned& operator=(const pinned&) = delete;
		};
	} // namespace

	// the special functions are as trivial, noexcept and deleted as the ones of the value and error
	static_assert(std::is_trivially_copyable_v<expected<int, parse_error>> && std::is_trivially_copyable_v<expected<void, int>>);
	static_assert(std::is_trivially_destructible_v<expected<int, int>> &&
				  !std::is_trivially_destructible_v<expected<std::string, int>>);
	static_assert(sizeof(expected<int, int>) == 2 * sizeof(int) && sizeof(expected<void, char>) == 2);
	static_assert(!std::is_copy_constructible_v<expected<std::unique_ptr<int>, int>>);
	static_assert(!std::is_copy_assignable_v<expected<int, std::unique_ptr<int>>>);
	static_assert(std::is_nothrow_move_constructible_v<expected<std::unique_ptr<int>, std::string>>);
	static_assert(std::is_nothrow_move_assignable_v<expected<std::unique_ptr<int>, int>>);
	static_assert(!std::is_move_constructible_v<expected<pinned, int>> &&
				  !std::is_default_constructible_v<expected<pinned, int>>);
	static_assert(!std::is_copy_assignable_v<expected<const int, int>> && std::is_copy_constructible_v<expected<const int, int>>);
	// without a noexcept move of the value or error the old content could not be brought back
	static_assert(!std::is_copy_assignable_v<expected<tracked<0, false>, tracked<1, false>>>);
	static_assert(!std::is_swappable_v<expected<tracked<0, false>, tracked<1, false>>>);
	static_assert(std::is_swappable_v<expected<tracked<0, false>, tracked<1, true>>> && std::is_swappable_v<expected<void, int>>);
	static_assert(!std::is_swappable_v<expected<void, pinned>> && !std::is_swappable_v<expected<int, pinned>>);
	// explicit only when the conversion is explicit
	static_assert(std::is_convertible_v<int, expected<long, int>> &&
				  std::is_convertible_v<unexpected<const char*>, expected<int, std::string>>);
	static_assert(!std::is_convertible_v<int, expected<pinned, int>> && std::is_constructible_v<expected<pinned, int>, int>);
	static_assert(std::is_convertible_v<expected<int, const char*>, expected<long, std::string>>);
	static_assert(!std::is_constructible_v<expected<int, int>, std::string> &&
				  !std::is_constructible_v<expected<int, int>, expected<void, int>>);
	static_assert(!std::is_convertible_v<expected<int, int>, bool> &&
				  std::is_same_v<expected<int, char>::rebind<void>, expected<void, char>>);

	// everything which does not replace the content is constexpr also in C++17, the same is checked at run time
	constexpr bool check_access() {
		return parse_digit("7") == 7 && parse_digit("") == unexpected(parse_error::Empty) && parse_digit("x") != 7 &&
			   parse_digit("x").error() == parse_error::NotDigit && *parse_digit("3") == 3 && parse_digit("3").value() == 3 &&
			   parse_digit("").value_or(5) == 5 && parse_digit("4").value_or(5) == 4 && half(4).error_or(9) == 9 &&
			   half(5).error_or(9) == 5 && 2 == half(4) && 3 != half(4) && unexpected(5) == half(5) && unexpected(6) != half(5) &&
			   half(5) != unexpected(6) && half(4) != unexpected(4);
	}

	constexpr bool check_monadic() {
		const auto next_half = [](const int value) { return half(value + 1); };
		const auto to_void	 = [](int) {};
		const auto one		 = [] { return 1; };
		const auto half_four = [] { return half(4); };
		return half(8).and_then(half) == 2 && half(6).and_then(half) == unexpected(3) &&
			   half(5).and_then(half) == unexpected(5) && half(8).transform(plus_one) == 5 &&
			   half(7).transform(plus_one) == unexpected(7) && half(8).transform_error(plus_one) == 4 &&
			   half(7).transform_error(plus_one) == unexpected(8) && half(8).or_else(next_half) == 4 &&
			   half(7).or_else(next_half) == 4 && half(8).transform(to_void).has_value() &&
			   half(7).transform(to_void) == unexpected(7) && check_even(2).transform(one) == 1 &&
			   check_even(3).transform(one) == unexpected(3) && check_even(2).and_then(half_four) == 2 &&
			   check_even(3).and_then(half_four) == unexpected(3) && check_even(2).or_else(check_even).has_value() &&
			   check_even(3).or_else(check_even) == unexpected(3) && check_even(2).transform_error(plus_one).has_value() &&
			   check_even(3).transform_error(plus_one) == unexpected(4);
	}

	constexpr bool check_comparison() {
		const expected<int, int> one = 1, other = 2, error = unexpected(1), other_error = unexpected(2);
		const expected<void, int> success(std::in_place), failure(unexpect, 1), other_failure(unexpect, 2);
		const expected<long, long> same = 1;
		return one == one && one != other && one != error && error != one && error == error && error != other_error &&
			   one == same && success == success && success != failure && failure != success && failure == failure &&
			   failure != other_failure && failure == unexpected(1) && failure != unexpected(2) && success != unexpected(1) &&
			   success && !failure && one && !error;
	}

	static_assert(check_access() && check_monadic() && check_comparison());

	TEST(expected, constant_expressions_at_run_time) {
		EXPECT_TRUE(check_access());
		EXPECT_TRUE(check_monadic());
		EXPECT_TRUE(check_comparison());
	}

	TEST(expected, value_and_error) {
		expected<std::string, int> value;
		EXPECT_TRUE(value.has_value() && value->empty());
		value->append("abc");
		(*value)[0] = 'x';
		EXPECT_EQ(value.value(), "xbc");
		EXPECT_EQ(std::as_const(value)->size(), 3u);

		const expected<std::string, std::string> in_place(std::in_place, 3, 'a'), error(unexpect, { 'b', 'c' });
		EXPECT_TRUE(in_place == "aaa" && error.error() == "bc" && !error);
		const expected<std::vector<int>, int> list(std::in_place, { 1, 2, 3 });
		EXPECT_EQ(list->size(), 3u);
		const unexpected<std::vector<int>> errors(std::in_place, { 1, 2 });
		EXPECT_EQ(errors.error().size(), 2u);
	}

	TEST(expected, every_value_category) {
		using type = expected<std::unique_ptr<int>, std::unique_ptr<int>>;
		type value(std::make_unique<int>(1)), error(unexpect, std::make_unique<int>(2));
		static_assert(std::is_same_v<decltype(value.value()), std::unique_ptr<int>&>);
		static_assert(std::is_same_v<decltype(std::as_const(value).value()), const std::unique_ptr<int>&>);
		static_assert(std::is_same_v<decltype(*std::move(value)), std::unique_ptr<int>&&>);
		static_assert(std::is_same_v<decltype(std::move(std::as_const(error)).error()), const std::unique_ptr<int>&&>);
		EXPECT_TRUE(*std::as_const(value).value() == 1 && **std::as_const(value) == 1 && **std::move(std::as_const(value)) == 1);
		EXPECT_TRUE(*std::as_const(error).error() == 2 && *std::move(std::as_const(error)).error() == 2);
		const std::unique_ptr<int> moved = std::move(value).value(), moved_error = std::move(error).error();
		EXPECT_TRUE(*moved == 1 && *moved_error == 2 && value.value() == nullptr && error.error() == nullptr);

		EXPECT_EQ(*type(std::make_unique<int>(3)).value_or(nullptr), 3);
		EXPECT_EQ(type(unexpect, nullptr).value_or(nullptr), nullptr);
		EXPECT_EQ(*type(unexpect, std::make_unique<int>(4)).error_or(nullptr), 4);
		const auto next =
		  type(std::make_unique<int>(5)).and_then([](std::unique_ptr<int>&& ptr) -> type { return std::move(ptr); });
		EXPECT_EQ(**next, 5);
		const auto other =
		  type(unexpect, std::make_unique<int>(6)).or_else([](std::unique_ptr<int>&& ptr) -> type { return std::move(ptr); });
		EXPECT_EQ(**other, 6);
		EXPECT_EQ(type(std::make_unique<int>(7)).transform([](std::unique_ptr<int>&& ptr) { return *ptr; }), 7);
		EXPECT_EQ(type(unexpect, std::make_unique<int>(8)).transform_error([](auto&& ptr) { return *ptr; }), unexpected(8));
		EXPECT_EQ(**type(std::make_unique<int>(9)).transform_error([](auto&&) { return 0; }), 9);
		EXPECT_EQ(*type(unexpect, std::make_unique<int>(10)).transform([](auto&&) { return 0; }).error(), 10);
	}

	TEST(expected, monadic_functions_of_every_value_category) {
		using type		= expected<std::string, std::string>;
		const auto size = [](const std::string& text) { return text.size(); };
		const auto same = [](auto&& text) { return type(std::forward<decltype(text)>(text)); };
			for (type value : { type("ab"), type(unexpect, "abc") }) {
				const type& constant = value;
				const auto expect	 = [&value](const auto& if_value, const auto& if_error) {
					EXPECT_TRUE(value ? if_value == 2u : if_error.error().size() == 3);
					EXPECT_TRUE(value ? if_error.value().size() == 2 : if_value.error() == "abc");
				};
				expect(value.transform(size), value.transform_error([](const std::string& text) { return text; }));
				EXPECT_TRUE(value.transform(size) == constant.transform(size));
				EXPECT_TRUE(value.transform(size) == std::move(constant).transform(size)); // NOLINT(performance-move-const-arg)
				EXPECT_TRUE(value.transform_error(size) == constant.transform_error(size));
				EXPECT_TRUE(value.transform_error(size) ==
							std::move(constant).transform_error(size)); // NOLINT(performance-move-const-arg)
				EXPECT_TRUE(value.and_then(same) == value && constant.and_then(same) == value);
				EXPECT_TRUE(std::move(constant).and_then(same) == value); // NOLINT(performance-move-const-arg)
				EXPECT_TRUE(value.or_else(same).value().size() == constant.or_else(same).value().size());
				EXPECT_TRUE(std::move(constant).or_else(same).has_value()); // NOLINT(performance-move-const-arg)
				EXPECT_EQ(constant.value_or("other").size() + constant.error_or("other").size(), value ? 7u : 8u);
				type copy = value;
				EXPECT_EQ(std::move(copy).transform_error(size), value.transform_error(size));
				copy = value;
				EXPECT_EQ(std::move(copy).and_then(same), value);
			}
	}

	TEST(expected, conversions) {
		const expected<int, const char*> value(1), error(unexpect, "error");
		expected<long, std::string> converted = value;
		EXPECT_EQ(converted, 1);
		converted = error;
		EXPECT_EQ(converted, unexpected(std::string("error")));
		const expected<pinned, int> explicit_value(expected<int, int>(2));
		EXPECT_EQ(explicit_value->value, 2);
		const expected<void, std::string> no_value = expected<void, const char*>(unexpect, "e");
		EXPECT_EQ(no_value.error(), "e");
		EXPECT_TRUE((expected<void, long>(expected<void, int>()).has_value()));

		// the value of another expected, not its operator bool
		const expected<int, int> zero(0);
		const expected<bool, int> is_zero(zero);
		EXPECT_TRUE(is_zero.has_value() && !*is_zero);
		EXPECT_EQ((expected<bool, int>(expected<int, int>(unexpect, 3))), unexpected(3));

		const expected<expected<int, int>, int> nested(half(4));
		EXPECT_EQ(**nested, 2);
	}

	TEST(expected, pointers_to_members_and_types_without_moves) {
		struct person {
			std::string name;

			[[nodiscard]] size_t length() const { return name.size(); }
		};

		const expected<person, int> value(person { "Ann" });
		EXPECT_EQ(value.transform(&person::length), 3u);
		const auto created = half(4).transform([](const int number) { return pinned(number); });
		EXPECT_EQ(created->value, 2);
		const auto created_error = half(5).transform_error([](const int number) { return pinned(number); });
		EXPECT_EQ(created_error.error().value, 5);
	}

	TEST(expected, value_and_error_of_the_same_type) {
		expected<std::string, std::string> result("value");
		result = unexpected("error");
		// the text is a value, only unexpected is an error
		EXPECT_TRUE(!result && result != "error" && result != std::string("error") && result != "value");
		EXPECT_TRUE(result == unexpected(std::string("error")));
		result = "value";
		EXPECT_TRUE(result && result == "value" && result != unexpected(std::string("value")));
		EXPECT_EQ(result.emplace(std::string("other")), "other");
		const expected<bool, bool> no = false, wrong = unexpected(false);
		EXPECT_TRUE(no && !*no && !wrong && no != wrong);
		EXPECT_TRUE(no == false && wrong != false && no != true && wrong != true && wrong == unexpected(false));
	}

	namespace {
		// what every type is compared with
		using utils::compared_with;
		using utils::expected_comparison;
		static_assert(compared_with<int, parse_error, int>() == expected_comparison::Value);
		static_assert(compared_with<int, parse_error, long>() == expected_comparison::Value);
		static_assert(compared_with<int, parse_error, parse_error>() == expected_comparison::Error);
		static_assert(compared_with<int, std::string, const char*>() == expected_comparison::Error);
		static_assert(compared_with<void, std::string, const char*>() == expected_comparison::Error);
		static_assert(compared_with<double, int, int>() == expected_comparison::Error);
		static_assert(compared_with<double, int, float>() == expected_comparison::Value);
		static_assert(compared_with<std::string, const char*, char[4]>() == expected_comparison::Value);
		static_assert(compared_with<int, int, int>() == expected_comparison::Value);
		static_assert(compared_with<const int, int, int>() == expected_comparison::Value);
		static_assert(compared_with<const int, int, long>() == expected_comparison::Value);
		// types without operator== and expected, which have their own operators
		static_assert(compared_with<pinned, int, pinned>() == expected_comparison::None);
		static_assert(compared_with<int, pinned, pinned>() == expected_comparison::None);
		static_assert(compared_with<pinned, pinned, pinned>() == expected_comparison::None);
		static_assert(compared_with<int, parse_error, std::string>() == expected_comparison::None);
		static_assert(compared_with<int, int, expected<int, int>>() == expected_comparison::None);
		static_assert(compared_with<int, int, unexpected<int>>() == expected_comparison::None);

		constexpr bool check_comparison_without_unexpected() {
			const expected<void, parse_error> success, failure = unexpected(parse_error::Empty);
			const expected<int, int> one = 1, error = unexpected(1);
			return parse_digit("") == parse_error::Empty && parse_error::Empty == parse_digit("") &&
				   parse_digit("") != parse_error::NotDigit && parse_error::NotDigit != parse_digit("") &&
				   parse_digit("1") != parse_error::Empty && !(parse_digit("1") == parse_error::Empty) &&
				   !(parse_digit("") == 0) && parse_digit("") != 0 && failure == parse_error::Empty &&
				   parse_error::Empty == failure && failure != parse_error::NotDigit && parse_error::NotDigit != failure &&
				   success != parse_error::Empty && !(success == parse_error::Empty) && one == 1 && error != 1 && 1 != error &&
				   2 != one && 2 != error && one != unexpected(1) && error == unexpected(1) && one != error;
		}

		static_assert(check_comparison_without_unexpected());
	} // namespace

	TEST(expected, comparison_without_unexpected) {
		EXPECT_TRUE(check_comparison_without_unexpected());
		const expected<int, std::string> value(1), error(unexpect, "error");
		EXPECT_TRUE(error == "error" && error != "other" && value != "error" && value == 1 && error != 1);
		const expected<void, std::string> success, failure(unexpect, "error");
		EXPECT_TRUE(failure == "error" && "error" == failure && failure != "other" && success != "error");
		// an error of the type of the argument, not a value which can be converted
		const expected<double, int> number(1.), code(unexpect, 1);
		EXPECT_TRUE(number != 1 && code == 1 && number == 1. && code != 1.);
	}

	namespace {
		template<class Types>
		class expected_of_tracked : public ::testing::Test {};

		using tracked_types = ::testing::Types<std::pair<tracked<0, true>, tracked<1, true>>,
		  std::pair<tracked<0, true>, tracked<1, false>>, std::pair<tracked<0, false>, tracked<1, true>>>;
		TYPED_TEST_SUITE(expected_of_tracked, tracked_types, ); // the comma: C++17 needs an argument for ...
	} // namespace

	// an exception leaves the old content, nothing is destroyed twice or lost
	TYPED_TEST(expected_of_tracked, exceptions) {
		using V	   = typename TypeParam::first_type;
		using R	   = typename TypeParam::second_type;
		using type = expected<V, R>;
		{
			const type values[] = { type(std::in_place, 1), type(std::in_place, 2), type(unexpect, 3), type(unexpect, 4) };
				for (const type& a : values) {
						for (const type& b : values) {
							throw_everywhere<V, R>(a, b, [](type& x, type& y) { x = y; });
							throw_everywhere<V, R>(a, b, [](type& x, type& y) { x = std::move(y); });
							throw_everywhere<V, R>(a, b, [](type& x, type& y) { x.swap(y); });
							throw_everywhere<V, R>(a, b, [](type& x, type&) { x = V(5); });
							throw_everywhere<V, R>(a, b, [](type& x, type&) { x = 6; });
							throw_everywhere<V, R>(a, b, [](type& x, type&) { x = unexpected(R(7)); });
							throw_everywhere<V, R>(a, b, [](type& x, type&) { x = unexpected(8); });
							throw_everywhere<V, R>(a, b, [](type& x, type& y) { x = type(y); });
							throw_everywhere<V, R>(a, b, [](type& x, type& y) { x = expected<V, R>(std::as_const(y)); });
							throw_everywhere<V, R>(a, b, [](type& x, type&) { x = expected<V, R>(expected<int, int>(9)); });
							throw_everywhere<V, R>(a, b,
							  [](type& x, type&) { x = expected<V, R>(expected<int, int>(unexpect, 9)); });
							type x(a), y(b);
							swap(x, y);
							EXPECT_TRUE(x == b && y == a);
							x = std::as_const(x);
							EXPECT_EQ(x, b);
						}
				}
		}
		EXPECT_EQ(V::alive, 0);
		EXPECT_EQ(R::alive, 0);
	}

	TEST(expected, without_value) {
		expected<void, std::string> result;
		EXPECT_TRUE(result.has_value());
		result.value();
		*result;
		result = unexpected("error");
		EXPECT_EQ(result.error(), "error");
		EXPECT_EQ(result, unexpected(std::string("error")));
		const expected<void, std::string> copy = result;
		EXPECT_TRUE(copy == result && copy != (expected<void, std::string>()));
		EXPECT_EQ(result.transform_error([](const std::string& error) { return error.size(); }), unexpected(size_t { 5 }));
		EXPECT_TRUE(result.or_else([](const std::string&) { return expected<void, std::string>(); }).has_value());
		EXPECT_EQ(result.error_or("none"), "error");
		EXPECT_EQ((expected<void, std::string>().error_or("none")), "none");
		result.emplace();
		EXPECT_TRUE(result.has_value() && result.error_or("none") == "none");

		expected<void, std::string> other(unexpect, 2, 'a');
		swap(result, other);
		EXPECT_TRUE(result.error() == "aa" && other.has_value());
		other = std::move(result);
		EXPECT_EQ(other.error(), "aa");
		int calls = 0;
		EXPECT_FALSE(other.transform([&calls] { ++calls; }).has_value());
		EXPECT_EQ(calls, 0);
	}

	TEST(expected, unexpected_comparison_and_swap) {
		unexpected a(std::string("a")), b(std::string("b"));
		static_assert(std::is_same_v<decltype(unexpected("text")), unexpected<const char*>>);
		EXPECT_TRUE(a != b && a == unexpected("a"));
		swap(a, b);
		EXPECT_TRUE(a.error() == "b" && std::move(b).error() == "a");
	}

// the asserts are always enabled in debug builds and stop there (MSVC only reports them)
#if _MSTD_DEBUG_BUILD && !defined(_MSC_VER)
	TEST(expected_death, access_to_missing_content) {
		const expected<int, int> value = 1, error = unexpected(42);
		EXPECT_DEATH(static_cast<void>(error.value()), "There is no value, the error is: 42");
		EXPECT_DEATH(static_cast<void>(*error), "There is no value, the error is: 42");
		EXPECT_DEATH(static_cast<void>(error.operator->()), "There is no value, the error is: 42");
		EXPECT_DEATH(static_cast<void>(value.error()), "There is a value, not an error");
		EXPECT_DEATH(static_cast<void>(parse_digit("").value()), "There is an error, not a value");
		EXPECT_DEATH(check_even(3).value(), "There is no value, the error is: 3");
	}
#endif

	TEST(expected, in_containers) {
		ordered_map<int, expected<std::string, parse_error>> results;
		results.insert_back({ 1, "one" });
		results[2] = unexpected(parse_error::Empty);
		EXPECT_TRUE(results.at(1) == "one" && results.at(2).error() == parse_error::Empty);
	}

#if _MSTD_HAS_CXX20
	// replacing the content is constexpr since C++20, also of types with a destructor
	static_assert([] {
		struct item {
			int value;

			constexpr item(const int new_value) noexcept : value(new_value) {}

			constexpr item(const item&) = default;

			constexpr item(item&& other) noexcept : value(other.value) {}

			constexpr item& operator=(const item&) = default;

			constexpr ~item() { value = 0; }
		};

		expected<item, int> a(1), b(unexpect, 2);
		a.swap(b);
		const bool swapped = !a && a.error() == 2 && b->value == 1;
		a				   = b;
		b				   = unexpected(3);
		b.emplace(4);
		const expected<item, int> copy = b;
		return swapped && a->value == 1 && copy->value == 4;
	}());
#endif

#ifdef __cpp_lib_expected
	TEST(expected, conversions_of_std_expected) {
		const std::expected<int, int> value(1), error(std::unexpect, 2);
		EXPECT_EQ((expected<int, int>(value)), 1);
		const expected<long, long> converted = error;
		EXPECT_EQ(converted.to_std(), std::unexpected(2));
		EXPECT_EQ((expected<void, int>(std::expected<void, int>(std::unexpect, 3))).to_std(), std::unexpected(3));
		EXPECT_TRUE((expected<void, int>().to_std().has_value()));
		EXPECT_EQ((**expected<std::unique_ptr<int>, int>(std::make_unique<int>(4)).to_std()), 4);
		const std::expected<bool, int> no = expected<bool, int>(false).to_std();
		EXPECT_TRUE(no.has_value() && !*no);
		EXPECT_FALSE((*expected<bool, int>(no)));
	}
#endif
} // namespace mstd::test
