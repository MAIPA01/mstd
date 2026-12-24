#include <gtest/gtest.h>
#include <array>
#include <memory>
#include <mstd/enums.hpp>
#include <mstd/flags.hpp>
#include <mstd/macros.hpp>
#include <pch.hpp>

#include <cstdint>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace mstd::test {
#define TEST_TUPLE	 (A, B, C)
#define SINGLE_TUPLE (A)
#define STRINGIFY(x) #x
#define TO_STR(x)	 STRINGIFY(x)

	TEST(macro_tuples, break_and_pop) {
		// Test BREAK_TUPLE
		EXPECT_STREQ(TO_STR(BREAK_TUPLE(MAKE_TUPLE(1))), "1");

		// Test POP_TUPLE_FRONT
		// (A, B, C) -> (B, C)
		EXPECT_STREQ(TO_STR(POP_TUPLE_FRONT(TEST_TUPLE)), "(B, C)");
		EXPECT_STREQ(TO_STR(POP_TUPLE_FRONT(SINGLE_TUPLE)), "()");
	}

	TEST(macro_tuples, append_operations) {
		// Test APPEND_TUPLE_FRONT: (B, C) + A -> (A, B, C)
		auto front_append = TO_STR(APPEND_TUPLE_FRONT((B, C), A));
		EXPECT_STREQ(front_append, "(A, B, C)");

		// Test APPEND_TUPLE_BACK: (A, B) + C -> (A, B, C)
		auto back_append = TO_STR(APPEND_TUPLE_BACK((A, B), C));
		EXPECT_STREQ(back_append, "(A, B, C)");
	}

	// clang-format off
	ENUM_CLASS(TaskStatus, (Pending), (Running), (Completed))
	// every form of an enumerator: value and text, only a value, only a text, nothing (the next number)
	ENUM_CLASS((HttpCode, int), (Ok, 200, "OK"), (Created, 201), (Accepted, , "202"), (Mixed, (1 + 2) * 100, "a, b"), (Next))
	ENUM_CLASS((Priority, int8_t), (High, 5), (Low, -3), (Normal, 1))

	// bits: a combination and a bit in another place do not change the bits of the other enumerators
	ENUM_CLASS_FLAGS((Permission, uint8_t), (Read), (Write), (Edit, Read | Write), (Execute), (Admin, 1u << 7u, "root"))
	ENUM_CLASS_FLAGS(Mode, (Fast, , "fast"), (Safe, , "safe"))

	// unscoped enums in one scope: the prefix is added to every enumerator
	ENUM(Shape, Shape, (Circle), (Square))
	ENUM((Weight, uint16_t), TPBRT, (Heavy, 100), (Light, 10))
	ENUM_FLAGS(Access, Access, (Read), (Write), (ReadWrite, AccessRead | AccessWrite), (Run))
	ENUM_FLAGS((Layer, uint8_t), TPBRTLayer, (Front, , "front"), (Back, , "back"))
	// a prefix in an enum class and an empty prefix
	ENUM_CLASS(Phase, PHASE_, (Solid), (Liquid))
	ENUM_CLASS(Season, , (Winter), (Summer))
	ENUM(Single, Single, (Value))
	// clang-format on

	TEST(macro_enum, values_and_underlying_type) {
		static_assert(static_cast<int>(HttpCode::Created) == 201 && static_cast<int>(HttpCode::Accepted) == 202);
		static_assert(static_cast<int>(HttpCode::Mixed) == 300 && static_cast<int>(HttpCode::Next) == 301);
		static_assert(std::is_same_v<std::underlying_type_t<Priority>, int8_t>);
		static_assert(std::is_same_v<std::underlying_type_t<Weight>, uint16_t>);
		static_assert(std::is_same_v<std::underlying_type_t<Permission>, uint8_t>);
		static_assert(std::is_same_v<std::underlying_type_t<TaskStatus>, int>);
		static_assert(std::is_convertible_v<Shape, int> && !std::is_convertible_v<TaskStatus, int>);
		static_assert(mstd::enum_size<TaskStatus>() == 3 && mstd::enum_size<HttpCode>() == 5);
		SUCCEED();
	}

	TEST(macro_enum, min_and_max) {
		static_assert(TaskStatus::MinNum == TaskStatus::Pending && TaskStatus::MaxNum == TaskStatus::Completed);
		// the lowest and the highest value, not the first and the last enumerator
		static_assert(Priority::MinNum == Priority::Low && Priority::MaxNum == Priority::High);
		static_assert(HttpCode::MinNum == HttpCode::Ok && HttpCode::MaxNum == HttpCode::Next);
		static_assert(mstd::enum_min_num<Priority> == Priority::Low && mstd::enum_max_num<Priority> == Priority::High);
		std::vector<Priority> values;
			for (const auto value : mstd::enum_range<Priority>) { values.push_back(value); }
		const std::vector<Priority> expected { Priority::Low, Priority::Normal, Priority::High };
		EXPECT_EQ(values, expected);
		static_assert(mstd::enum_values<Priority>.size() == 3 && mstd::enum_values<Priority>[1] == Priority::Normal);
	}

	TEST(macro_enum, flags) {
		static_assert(static_cast<int>(Permission::None) == 0 && static_cast<int>(Permission::Read) == 1);
		static_assert(static_cast<int>(Permission::Write) == 2 && static_cast<int>(Permission::Edit) == 3);
		static_assert(static_cast<int>(Permission::Execute) == 4 && static_cast<int>(Permission::Admin) == 128);
		static_assert(static_cast<int>(Permission::All) == 0b1000'0111);
		static_assert(mstd::enum_all<Permission> == Permission::All && mstd::enum_none<Permission> == Permission::None);
		static_assert(to_string(Permission::None) == "None" && to_string(Permission::Edit) == "Edit");
		static_assert(to_string(Permission::Admin) == "root" && to_string(Permission::All) == "UNKNOWN");
		// single bits, without Edit
		static_assert(mstd::enum_size<Permission>() == 4);
		EXPECT_EQ(from_string<Permission>("None"), Permission::None);
		EXPECT_EQ(from_string<Permission>("Edit"), Permission::Edit);
		EXPECT_EQ(from_string<Permission>("root"), Permission::Admin);
		EXPECT_THROW(from_string<Permission>("All"), std::invalid_argument);

		EXPECT_EQ(to_string(Mode::Safe), "safe");
		EXPECT_EQ(from_string<Mode>("fast"), Mode::Fast);
		EXPECT_EQ(to_string(Mode::Fast | Mode::Safe), "All");
	}

	TEST(macro_enum, names_of_many_bits_in_flags) {
		const mstd::flags<Permission> edit = Permission::Read | Permission::Write;
		EXPECT_EQ(to_string(edit), "Edit");
		EXPECT_EQ(to_string(edit | Permission::Execute), "Edit | Execute");
		EXPECT_EQ(to_string(edit | Permission::Execute | mstd::flags<Permission>(uint8_t { 0x40 })), "Edit | Execute | 0x40");
		EXPECT_EQ(to_string(Permission::Read | Permission::Execute), "Read | Execute");
		EXPECT_EQ(to_string(Permission::Write | Permission::Admin), "Write | root");
		EXPECT_EQ(to_string(mstd::flags<Permission>(Permission::All)), "All");
		EXPECT_EQ(to_string(mstd::flags<Permission>()), "None");
	}

	TEST(macro_enum, prefix_of_every_enumerator) {
		static_assert(ShapeMinNum == ShapeCircle && ShapeMaxNum == ShapeSquare);
		static_assert(TPBRTMinNum == TPBRTLight && TPBRTMaxNum == TPBRTHeavy);
		static_assert(Phase::PHASE_MinNum == Phase::PHASE_Solid && Phase::PHASE_MaxNum == Phase::PHASE_Liquid);
		static_assert(Season::MinNum == Season::Winter && Season::MaxNum == Season::Summer);
		static_assert(SingleMinNum == SingleValue && SingleMaxNum == SingleValue && mstd::enum_size<Single>() == 1);
		static_assert(AccessNone == 0 && AccessRead == 1 && AccessReadWrite == 3 && AccessRun == 4 && AccessAll == 7);
		static_assert(TPBRTLayerNone == 0 && TPBRTLayerBack == 2 && TPBRTLayerAll == 3);

		static_assert(mstd::is_enumeration_v<Shape> && mstd::is_enumeration_v<Phase> && !mstd::is_bits_enum_v<Shape>);
		static_assert(mstd::is_bits_enum_v<Access> && mstd::is_bits_enum_v<Layer> && !mstd::is_enumeration_v<Access>);
		static_assert(mstd::enum_size<Access>() == 3 && mstd::enum_size<Layer>() == 2 && mstd::enum_size<Phase>() == 2);
		static_assert(std::is_same_v<decltype(AccessRead | AccessWrite), mstd::flags<Access>>);

		// the texts are without the prefix
		EXPECT_EQ(to_string(ShapeCircle), "Circle");
		EXPECT_EQ(to_string(Phase::PHASE_Liquid), "Liquid");
		EXPECT_EQ(from_string<Shape>("Square"), ShapeSquare);
		EXPECT_THROW(from_string<Shape>("ShapeSquare"), std::invalid_argument);
		EXPECT_EQ(to_string(mstd::flags<Access>()), "None");
		EXPECT_EQ(to_string(AccessRead | AccessWrite), "ReadWrite");
		EXPECT_EQ(to_string(mstd::flags<Access>(AccessAll)), "All");
		EXPECT_EQ(to_string(mstd::flags<Layer>(TPBRTLayerBack)), "back");
	}

	TEST(macro_enum, to_string_and_stream) {
		static_assert(to_string(TaskStatus::Running) == "Running");
		EXPECT_EQ(to_string(static_cast<TaskStatus>(7)), "UNKNOWN");

		EXPECT_EQ(to_string(HttpCode::Created), "Created");
		EXPECT_EQ(to_string(HttpCode::Accepted), "202");
		EXPECT_EQ(to_string(HttpCode::Mixed), "a, b");

		std::stringstream ss;
		ss << HttpCode::Ok << ' ' << ShapeCircle;
		EXPECT_EQ(ss.str(), "OK Circle");
	}

	TEST(macro_enum, from_string) {
		EXPECT_EQ(from_string<TaskStatus>("Pending"), TaskStatus::Pending);
		EXPECT_EQ(from_string<HttpCode>("a, b"), HttpCode::Mixed);
		const std::string text = "OK";
		EXPECT_EQ(from_string<HttpCode>(text), HttpCode::Ok);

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

		DECLARE_CLONE_FUNC_WITH_DEFINITION((EnchantedWeapon, Weapon), MAKE_TUPLE(mana_cost, mana_cost))
	};

	TEST(macro_clone, deep_copy_validation) {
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

	TEST(macro_for_each, list_iteration) {
		std::vector<std::string> v;
#define ADD_TO_VEC(x) v.push_back(#x);

		DO_FOR_EACH(ADD_TO_VEC, Item1, Item2, Item3)

		ASSERT_EQ(v.size(), 3);
		EXPECT_EQ(v[1], "Item2");
	}

	TEST(macro_for_each, list_and_const) {
#define TIMES(c, x) +((c) * (x))
#define TWICE(x)	((x) * 2)
		EXPECT_EQ(0 DO_FOR_EACH_WITH_CONST(TIMES, 10, 1, 2, 3), 60);
		const std::array<int, 3> arr = { LIST_DO_FOR_EACH(TWICE, 1, 2, 3) };
		EXPECT_EQ(arr, (std::array<int, 3> { 2, 4, 6 }));
	}

	TEST(macro_for_each, max_elements) {
#define PLUS(x) +(x)
		// clang-format off
		EXPECT_EQ(0 DO_FOR_EACH(PLUS, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128), 128 * 129 / 2);
		// clang-format on
	}

#if _MSTD_HAS_VA_OPT
	// C++20 uses __VA_OPT__ recursion, so lists are not limited to 128 elements
	TEST(macro_for_each, max_elements_va_opt) {
		// clang-format off
		EXPECT_EQ(0 DO_FOR_EACH(PLUS, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159, 160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170, 171, 172, 173, 174, 175, 176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191, 192, 193, 194, 195, 196, 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207, 208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223, 224, 225, 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239, 240, 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255, 256, 257, 258, 259, 260, 261, 262, 263, 264, 265, 266, 267, 268, 269, 270, 271, 272, 273, 274, 275, 276, 277, 278, 279, 280, 281, 282, 283, 284, 285, 286, 287, 288, 289, 290, 291, 292, 293, 294, 295, 296, 297, 298, 299, 300, 301, 302, 303, 304, 305, 306, 307, 308, 309, 310, 311, 312, 313, 314, 315, 316, 317, 318, 319, 320, 321, 322, 323, 324, 325, 326, 327, 328, 329, 330, 331, 332, 333, 334, 335, 336, 337, 338, 339, 340, 341, 342, 343, 344, 345, 346, 347, 348, 349, 350, 351, 352, 353, 354, 355, 356, 357, 358, 359, 360, 361, 362, 363, 364, 365, 366, 367, 368, 369, 370, 371, 372, 373, 374, 375, 376, 377, 378, 379, 380, 381, 382, 383, 384, 385, 386, 387, 388, 389, 390, 391, 392, 393, 394, 395, 396, 397, 398, 399, 400, 401, 402, 403, 404, 405, 406, 407, 408, 409, 410, 411, 412, 413, 414, 415, 416, 417, 418, 419, 420, 421, 422, 423, 424, 425, 426, 427, 428, 429, 430, 431, 432, 433, 434, 435, 436, 437, 438, 439, 440, 441, 442, 443, 444, 445, 446, 447, 448, 449, 450, 451, 452, 453, 454, 455, 456, 457, 458, 459, 460, 461, 462, 463, 464, 465, 466, 467, 468, 469, 470, 471, 472, 473, 474, 475, 476, 477, 478, 479, 480, 481, 482, 483, 484, 485, 486, 487, 488, 489, 490, 491, 492, 493, 494, 495, 496, 497, 498, 499, 500, 501, 502, 503, 504, 505, 506, 507, 508, 509, 510, 511, 512, 513, 514, 515, 516, 517, 518, 519, 520, 521, 522, 523, 524, 525, 526, 527, 528, 529, 530, 531, 532, 533, 534, 535, 536, 537, 538, 539, 540, 541, 542, 543, 544, 545, 546, 547, 548, 549, 550, 551, 552, 553, 554, 555, 556, 557, 558, 559, 560, 561, 562, 563, 564, 565, 566, 567, 568, 569, 570, 571, 572, 573, 574, 575, 576, 577, 578, 579, 580, 581, 582, 583, 584, 585, 586, 587, 588, 589, 590, 591, 592, 593, 594, 595, 596, 597, 598, 599, 600, 601, 602, 603, 604, 605, 606, 607, 608, 609, 610, 611, 612, 613, 614, 615, 616, 617, 618, 619, 620, 621, 622, 623, 624, 625, 626, 627, 628, 629, 630, 631, 632, 633, 634, 635, 636, 637, 638, 639, 640, 641, 642, 643, 644, 645, 646, 647, 648, 649, 650, 651, 652, 653, 654, 655, 656, 657, 658, 659, 660, 661, 662, 663, 664, 665, 666, 667, 668, 669, 670, 671, 672, 673, 674, 675, 676, 677, 678, 679, 680, 681, 682, 683, 684, 685, 686, 687, 688, 689, 690, 691, 692, 693, 694, 695, 696, 697, 698, 699, 700, 701, 702, 703, 704, 705, 706, 707, 708, 709, 710, 711, 712, 713, 714, 715, 716, 717, 718, 719, 720, 721, 722, 723, 724, 725, 726, 727, 728, 729, 730, 731, 732, 733, 734, 735, 736, 737, 738, 739, 740, 741, 742, 743, 744, 745, 746, 747, 748, 749, 750, 751, 752, 753, 754, 755, 756, 757, 758, 759, 760, 761, 762, 763, 764, 765, 766, 767, 768, 769, 770, 771, 772, 773, 774, 775, 776, 777, 778, 779, 780, 781, 782, 783, 784, 785, 786, 787, 788, 789, 790, 791, 792, 793, 794, 795, 796, 797, 798, 799, 800, 801, 802, 803, 804, 805, 806, 807, 808, 809, 810, 811, 812, 813, 814, 815, 816, 817, 818, 819, 820, 821, 822, 823, 824, 825, 826, 827, 828, 829, 830, 831, 832, 833, 834, 835, 836, 837, 838, 839, 840, 841, 842, 843, 844, 845, 846, 847, 848, 849, 850, 851, 852, 853, 854, 855, 856, 857, 858, 859, 860, 861, 862, 863, 864, 865, 866, 867, 868, 869, 870, 871, 872, 873, 874, 875, 876, 877, 878, 879, 880, 881, 882, 883, 884, 885, 886, 887, 888, 889, 890, 891, 892, 893, 894, 895, 896, 897, 898, 899, 900, 901, 902, 903, 904, 905, 906, 907, 908, 909, 910, 911, 912, 913, 914, 915, 916, 917, 918, 919, 920, 921, 922, 923, 924, 925, 926, 927, 928, 929, 930, 931, 932, 933, 934, 935, 936, 937, 938, 939, 940, 941, 942, 943, 944, 945, 946, 947, 948, 949, 950, 951, 952, 953, 954, 955, 956, 957, 958, 959, 960, 961, 962, 963, 964, 965, 966, 967, 968, 969, 970, 971, 972, 973, 974, 975, 976, 977, 978, 979, 980, 981, 982, 983, 984, 985, 986, 987, 988, 989, 990, 991, 992, 993, 994, 995, 996, 997, 998, 999, 1000, 1001, 1002, 1003, 1004, 1005, 1006, 1007, 1008, 1009, 1010, 1011, 1012, 1013, 1014, 1015, 1016, 1017, 1018, 1019, 1020, 1021, 1022, 1023, 1024), 1024 * 1025 / 2);
		// clang-format on
		EXPECT_EQ(size_t(0 DO_FOR_EACH(PLUS)), 0);
	}
#endif

	class EmptyClone {
	public:
		virtual ~EmptyClone() = default;
		DECLARE_CLONE_FUNC_WITH_DEFINITION(EmptyClone)
	};

	class DerivedClone : public EmptyClone {
	public:
		int value = 1;
		DECLARE_CLONE_FUNC_WITH_DEFINITION((DerivedClone, EmptyClone), value)
	};

	class OutOfClassClone : public EmptyClone {
	public:
		int* ptr = nullptr;
		DECLARE_OVERRIDED_CLONE_FUNC(OutOfClassClone)

		~OutOfClassClone() override { delete ptr; }
	};

	CLONE_FUNC_DEFINITION((OutOfClassClone, EmptyClone), POINTER_DEEP_CLONE(ptr, int))

	TEST(macro_clone, optional_fields_and_definitions) {
		const std::unique_ptr<EmptyClone> empty(EmptyClone {}.Clone());
		EXPECT_NE(empty, nullptr);

		DerivedClone derived;
		derived.value = 7;
		const std::unique_ptr<DerivedClone> derived_copy(derived.Clone());
		EXPECT_EQ(derived_copy->value, 7);

		OutOfClassClone original;
		original.ptr = new int(5);
		const std::unique_ptr<OutOfClassClone> copy(original.Clone());
		ASSERT_NE(copy->ptr, nullptr);
		EXPECT_NE(copy->ptr, original.ptr);
		EXPECT_EQ(*copy->ptr, 5);
	}
} // namespace mstd::test
