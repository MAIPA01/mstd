#include <gtest/gtest.h>
#include <array>
#include <memory>
#include <mstd/macros.hpp>
#include <pch.hpp>

namespace mstd::test {
#define TEST_TUPLE	 (A, B, C)
#define SINGLE_TUPLE (A)
#define STRINGIFY(x) #x
#define TO_STR(x)	 STRINGIFY(x)

	TEST(MacroTuplesTest, BreakAndPop) {
		// Test BREAK_TUPLE
		EXPECT_STREQ(TO_STR(BREAK_TUPLE(MAKE_TUPLE(1))), "1");

		// Test POP_TUPLE_FRONT
		// (A, B, C) -> (B, C)
		EXPECT_STREQ(TO_STR(POP_TUPLE_FRONT(TEST_TUPLE)), "(B, C)");
		EXPECT_STREQ(TO_STR(POP_TUPLE_FRONT(SINGLE_TUPLE)), "()");
	}

	TEST(MacroTuplesTest, AppendOperations) {
		// Test APPEND_TUPLE_FRONT: (B, C) + A -> (A, B, C)
		auto front_append = TO_STR(APPEND_TUPLE_FRONT((B, C), A));
		EXPECT_STREQ(front_append, "(A, B, C)");

		// Test APPEND_TUPLE_BACK: (A, B) + C -> (A, B, C)
		auto back_append = TO_STR(APPEND_TUPLE_BACK((A, B), C));
		EXPECT_STREQ(back_append, "(A, B, C)");
	}

	// clang-format off
	ENUM_CLASS(TaskStatus, (Pending), (Running), (Completed))
	// clang-format on

	ENUM_CLASS_BASE_VALUE_STRING(HttpCode, int, (Ok, 200, "OK"), (NotFound, 404, "Not Found"),
	  (InternalError, 500, "Server Error"))

	TEST(MacroEnumTest, SizeAndValues) {
		EXPECT_EQ(size<TaskStatus>(), 3);
		EXPECT_EQ(size<HttpCode>(), 3);
		EXPECT_EQ(static_cast<int>(HttpCode::NotFound), 404);
	}

	TEST(MacroEnumTest, ToStringAndStream) {
		EXPECT_EQ(to_string(TaskStatus::Running), "Running");

		EXPECT_EQ(to_string(HttpCode::NotFound), "Not Found");

		std::stringstream ss;
		ss << HttpCode::Ok;
		EXPECT_EQ(ss.str(), "OK");
	}

	TEST(MacroEnumTest, FromStringSwitch) {
		EXPECT_EQ(from_string<TaskStatus>("Pending"), TaskStatus::Pending);
		EXPECT_EQ(from_string<HttpCode>("Server Error"), HttpCode::InternalError);

		EXPECT_THROW(from_string<HttpCode>("Invalid"), std::invalid_argument);
	}

	class Weapon {
	public:
		std::string name  = "Sword";
		int damage		  = 10;

		virtual ~Weapon() = default;

		DECLARE_CLONE_FUNC_WITH_DEFINITION(Weapon, name, damage)
	};

	class EnchantedWeapon : public Weapon {
	public:
		int mana_cost = 5;

		DECLARE_CLONE_BASE_FUNC_WITH_DEFINITION_ADVANCED(EnchantedWeapon, Weapon, MAKE_TUPLE(mana_cost, mana_cost))
	};

	TEST(MacroCloneTest, DeepCopyValidation) {
		EnchantedWeapon* original = new EnchantedWeapon();
		original->name			  = "FireStaff";
		original->mana_cost		  = 50;

		EnchantedWeapon* copy	  = original->Clone();

		ASSERT_NE(copy, nullptr);
		EXPECT_EQ(copy->name, "FireStaff");
		EXPECT_EQ(copy->mana_cost, 50);
		EXPECT_EQ(copy->damage, 10);

		original->mana_cost = 100;
		EXPECT_EQ(copy->mana_cost, 50);

		delete original;
		delete copy;
	}

	TEST(MacroForEachTest, ListIteration) {
		std::vector<std::string> v;
#define ADD_TO_VEC(x) v.push_back(#x);

		DO_FOR_EACH(ADD_TO_VEC, Item1, Item2, Item3)

		ASSERT_EQ(v.size(), 3);
		EXPECT_EQ(v[1], "Item2");
	}

	TEST(MacroForEachTest, ListAndConst) {
#define TIMES(c, x) +((c) * (x))
#define TWICE(x)	((x) * 2)
		EXPECT_EQ(0 DO_FOR_EACH_WITH_CONST(TIMES, 10, 1, 2, 3), 60);
		const std::array<int, 3> arr = { LIST_DO_FOR_EACH(TWICE, 1, 2, 3) };
		EXPECT_EQ(arr, (std::array<int, 3> { 2, 4, 6 }));
	}

	TEST(MacroForEachTest, MaxElements) {
#define PLUS(x) +(x)
		// clang-format off
		EXPECT_EQ(0 DO_FOR_EACH(PLUS, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128), 128 * 129 / 2);
		// clang-format on
	}

	class EmptyClone {
	public:
		virtual ~EmptyClone() = default;
		DECLARE_CLONE_FUNC_WITH_DEFINITION(EmptyClone)
	};

	class DerivedClone : public EmptyClone {
	public:
		int value = 1;
		DECLARE_CLONE_BASE_FUNC_WITH_DEFINITION(DerivedClone, EmptyClone, value)
	};

	class OutOfClassClone : public EmptyClone {
	public:
		int* ptr = nullptr;
		DECLARE_OVERRIDED_CLONE_FUNC(OutOfClassClone)

		~OutOfClassClone() override { delete ptr; }
	};

	CLONE_BASE_FUNC_DEFINITION_ADVANCED(OutOfClassClone, EmptyClone, POINTER_DEEP_CLONE(ptr, int))

	TEST(MacroCloneTest, OptionalFieldsAndDefinitions) {
		const std::unique_ptr<EmptyClone> empty(EmptyClone {}.Clone());
		EXPECT_NE(empty, nullptr);

		DerivedClone derived;
		derived.value = 7;
		const std::unique_ptr<DerivedClone> derivedCopy(derived.Clone());
		EXPECT_EQ(derivedCopy->value, 7);

		OutOfClassClone original;
		original.ptr = new int(5);
		const std::unique_ptr<OutOfClassClone> copy(original.Clone());
		ASSERT_NE(copy->ptr, nullptr);
		EXPECT_NE(copy->ptr, original.ptr);
		EXPECT_EQ(*copy->ptr, 5);
	}
} // namespace mstd::test
