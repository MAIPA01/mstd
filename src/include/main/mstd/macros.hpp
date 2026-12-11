/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_MACROS_HPP_
	#define _MSTD_MACROS_HPP_

	#include <mstd/config.hpp>

/**
 * @defgroup mstd_main_macros macros
 * @ingroup mstd_main
 * @brief Optional preprocessor utilities: FOR_EACH, ENUM and CLONE macros (<mstd/macros.hpp>).
 * @{
 */
// define MSTD_ENABLE_FOR_EACH_MACROS or MSTD_ENABLE_ENUMS_MACROS or MSTD_ENABLE_CLONE_FUNC_MACROS to use macros in for each region
	#pragma region FOR_EACH

	#if defined(MSTD_ENABLE_FOR_EACH_MACROS) || defined(MSTD_ENABLE_ENUMS_MACROS) || defined(MSTD_ENABLE_CLONE_FUNC_MACROS)

		#if defined(_MSC_VER) && !defined(__clang__) && (!defined(_MSVC_TRADITIONAL) || _MSVC_TRADITIONAL)
			#error "mstd macros require the conforming MSVC preprocessor (/Zc:preprocessor)"
		#endif

		#define _INVOKE(macro, args) macro args

		#pragma region TUPLES

		/// @brief Tuple (a, b, ...) of the arguments.
		#define MAKE_TUPLE(...) (__VA_ARGS__)

		#define _BREAK_TUPLE_HELPER(...) __VA_ARGS__
		/// @brief Elements of the tuple without parentheses.
		#define BREAK_TUPLE(tuple) _BREAK_TUPLE_HELPER tuple

		/// @brief Tuple with value added at the front.
		#define APPEND_TUPLE_FRONT(tuple, value) (value, BREAK_TUPLE(tuple))
		/// @brief Tuple with value added at the back.
		#define APPEND_TUPLE_BACK(tuple, value) (BREAK_TUPLE(tuple), value)

		#define _POP_TUPLE_FRONT_0(...)	   ()
		#define _POP_TUPLE_FRONT_1(x, ...) (__VA_ARGS__)
		/// @brief Tuple without its first element.
		#define POP_TUPLE_FRONT(tuple) _MSTD_CAT(_POP_TUPLE_FRONT_, _MSTD_IS_MANY tuple) tuple

		#pragma endregion

		#pragma region FOR_EACH

		// _FOR_EACH(m, d, s, x...) expands to m(d, x1) s() m(d, x2) s() ... m(d, xN)
		#define _CALL(func, value) func(value)
		#define _NO_SEPARATOR()
		#define _COMMA_SEPARATOR() ,

		/// @brief Expands func(x) for every argument (up to 1024 in C++20, 128 in C++17).
		#define DO_FOR_EACH(func, ...) _FOR_EACH(_CALL, func, _NO_SEPARATOR, __VA_ARGS__)
		/// @brief Expands func(const_value, x) for every argument (up to 1024 in C++20, 128 in C++17).
		#define DO_FOR_EACH_WITH_CONST(func, const_value, ...) _FOR_EACH(func, const_value, _NO_SEPARATOR, __VA_ARGS__)
		/// @brief Comma separated list of func(x) for every argument (up to 1024 in C++20, 128 in C++17).
		#define LIST_DO_FOR_EACH(func, ...) _FOR_EACH(_CALL, func, _COMMA_SEPARATOR, __VA_ARGS__)

		#if _MSTD_HAS_VA_OPT
			// recursion with __VA_OPT__: _MSTD_FE0.._MSTD_FE15 expand 16 elements in one scan, _MSTD_RESCAN gives 84 scans
			#define _FOR_EACH(m, d, s, ...) __VA_OPT__(_MSTD_RESCAN(_MSTD_FE0(m, d, s, __VA_ARGS__)))
			#define _MSTD_FE_AGAIN()		_MSTD_FE0
			#define _MSTD_PARENS			()
		// clang-format off
			#define _MSTD_FE0(m, d, s, x, ...) m(d, x) __VA_OPT__(s() _MSTD_FE1(m, d, s, __VA_ARGS__))
			#define _MSTD_FE1(m, d, s, x, ...) m(d, x) __VA_OPT__(s() _MSTD_FE2(m, d, s, __VA_ARGS__))
			#define _MSTD_FE2(m, d, s, x, ...) m(d, x) __VA_OPT__(s() _MSTD_FE3(m, d, s, __VA_ARGS__))
			#define _MSTD_FE3(m, d, s, x, ...) m(d, x) __VA_OPT__(s() _MSTD_FE4(m, d, s, __VA_ARGS__))
			#define _MSTD_FE4(m, d, s, x, ...) m(d, x) __VA_OPT__(s() _MSTD_FE5(m, d, s, __VA_ARGS__))
			#define _MSTD_FE5(m, d, s, x, ...) m(d, x) __VA_OPT__(s() _MSTD_FE6(m, d, s, __VA_ARGS__))
			#define _MSTD_FE6(m, d, s, x, ...) m(d, x) __VA_OPT__(s() _MSTD_FE7(m, d, s, __VA_ARGS__))
			#define _MSTD_FE7(m, d, s, x, ...) m(d, x) __VA_OPT__(s() _MSTD_FE8(m, d, s, __VA_ARGS__))
			#define _MSTD_FE8(m, d, s, x, ...) m(d, x) __VA_OPT__(s() _MSTD_FE9(m, d, s, __VA_ARGS__))
			#define _MSTD_FE9(m, d, s, x, ...) m(d, x) __VA_OPT__(s() _MSTD_FE10(m, d, s, __VA_ARGS__))
			#define _MSTD_FE10(m, d, s, x, ...) m(d, x) __VA_OPT__(s() _MSTD_FE11(m, d, s, __VA_ARGS__))
			#define _MSTD_FE11(m, d, s, x, ...) m(d, x) __VA_OPT__(s() _MSTD_FE12(m, d, s, __VA_ARGS__))
			#define _MSTD_FE12(m, d, s, x, ...) m(d, x) __VA_OPT__(s() _MSTD_FE13(m, d, s, __VA_ARGS__))
			#define _MSTD_FE13(m, d, s, x, ...) m(d, x) __VA_OPT__(s() _MSTD_FE14(m, d, s, __VA_ARGS__))
			#define _MSTD_FE14(m, d, s, x, ...) m(d, x) __VA_OPT__(s() _MSTD_FE15(m, d, s, __VA_ARGS__))
			#define _MSTD_FE15(m, d, s, x, ...) m(d, x) __VA_OPT__(s() _MSTD_FE_AGAIN _MSTD_PARENS(m, d, s, __VA_ARGS__))
		// clang-format on

			#define _MSTD_RESCAN(...)  _MSTD_RESCAN1(_MSTD_RESCAN1(_MSTD_RESCAN1(_MSTD_RESCAN1(__VA_ARGS__))))
			#define _MSTD_RESCAN1(...) _MSTD_RESCAN2(_MSTD_RESCAN2(_MSTD_RESCAN2(_MSTD_RESCAN2(__VA_ARGS__))))
			#define _MSTD_RESCAN2(...) _MSTD_RESCAN3(_MSTD_RESCAN3(_MSTD_RESCAN3(_MSTD_RESCAN3(__VA_ARGS__))))
			#define _MSTD_RESCAN3(...) __VA_ARGS__
		#else
			#define _FOR_EACH(m, d, s, ...) _MSTD_CAT(_MSTD_FE_, _MSTD_NARGS(__VA_ARGS__))(m, d, s, __VA_ARGS__)

		// clang-format off
			#define _MSTD_FE_1(m, d, s, x) m(d, x)
			#define _MSTD_FE_2(m, d, s, x, ...) m(d, x) s() _MSTD_FE_1(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_3(m, d, s, x, ...) m(d, x) s() _MSTD_FE_2(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_4(m, d, s, x, ...) m(d, x) s() _MSTD_FE_3(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_5(m, d, s, x, ...) m(d, x) s() _MSTD_FE_4(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_6(m, d, s, x, ...) m(d, x) s() _MSTD_FE_5(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_7(m, d, s, x, ...) m(d, x) s() _MSTD_FE_6(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_8(m, d, s, x, ...) m(d, x) s() _MSTD_FE_7(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_9(m, d, s, x, ...) m(d, x) s() _MSTD_FE_8(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_10(m, d, s, x, ...) m(d, x) s() _MSTD_FE_9(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_11(m, d, s, x, ...) m(d, x) s() _MSTD_FE_10(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_12(m, d, s, x, ...) m(d, x) s() _MSTD_FE_11(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_13(m, d, s, x, ...) m(d, x) s() _MSTD_FE_12(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_14(m, d, s, x, ...) m(d, x) s() _MSTD_FE_13(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_15(m, d, s, x, ...) m(d, x) s() _MSTD_FE_14(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_16(m, d, s, x, ...) m(d, x) s() _MSTD_FE_15(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_17(m, d, s, x, ...) m(d, x) s() _MSTD_FE_16(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_18(m, d, s, x, ...) m(d, x) s() _MSTD_FE_17(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_19(m, d, s, x, ...) m(d, x) s() _MSTD_FE_18(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_20(m, d, s, x, ...) m(d, x) s() _MSTD_FE_19(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_21(m, d, s, x, ...) m(d, x) s() _MSTD_FE_20(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_22(m, d, s, x, ...) m(d, x) s() _MSTD_FE_21(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_23(m, d, s, x, ...) m(d, x) s() _MSTD_FE_22(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_24(m, d, s, x, ...) m(d, x) s() _MSTD_FE_23(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_25(m, d, s, x, ...) m(d, x) s() _MSTD_FE_24(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_26(m, d, s, x, ...) m(d, x) s() _MSTD_FE_25(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_27(m, d, s, x, ...) m(d, x) s() _MSTD_FE_26(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_28(m, d, s, x, ...) m(d, x) s() _MSTD_FE_27(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_29(m, d, s, x, ...) m(d, x) s() _MSTD_FE_28(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_30(m, d, s, x, ...) m(d, x) s() _MSTD_FE_29(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_31(m, d, s, x, ...) m(d, x) s() _MSTD_FE_30(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_32(m, d, s, x, ...) m(d, x) s() _MSTD_FE_31(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_33(m, d, s, x, ...) m(d, x) s() _MSTD_FE_32(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_34(m, d, s, x, ...) m(d, x) s() _MSTD_FE_33(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_35(m, d, s, x, ...) m(d, x) s() _MSTD_FE_34(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_36(m, d, s, x, ...) m(d, x) s() _MSTD_FE_35(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_37(m, d, s, x, ...) m(d, x) s() _MSTD_FE_36(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_38(m, d, s, x, ...) m(d, x) s() _MSTD_FE_37(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_39(m, d, s, x, ...) m(d, x) s() _MSTD_FE_38(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_40(m, d, s, x, ...) m(d, x) s() _MSTD_FE_39(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_41(m, d, s, x, ...) m(d, x) s() _MSTD_FE_40(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_42(m, d, s, x, ...) m(d, x) s() _MSTD_FE_41(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_43(m, d, s, x, ...) m(d, x) s() _MSTD_FE_42(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_44(m, d, s, x, ...) m(d, x) s() _MSTD_FE_43(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_45(m, d, s, x, ...) m(d, x) s() _MSTD_FE_44(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_46(m, d, s, x, ...) m(d, x) s() _MSTD_FE_45(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_47(m, d, s, x, ...) m(d, x) s() _MSTD_FE_46(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_48(m, d, s, x, ...) m(d, x) s() _MSTD_FE_47(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_49(m, d, s, x, ...) m(d, x) s() _MSTD_FE_48(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_50(m, d, s, x, ...) m(d, x) s() _MSTD_FE_49(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_51(m, d, s, x, ...) m(d, x) s() _MSTD_FE_50(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_52(m, d, s, x, ...) m(d, x) s() _MSTD_FE_51(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_53(m, d, s, x, ...) m(d, x) s() _MSTD_FE_52(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_54(m, d, s, x, ...) m(d, x) s() _MSTD_FE_53(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_55(m, d, s, x, ...) m(d, x) s() _MSTD_FE_54(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_56(m, d, s, x, ...) m(d, x) s() _MSTD_FE_55(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_57(m, d, s, x, ...) m(d, x) s() _MSTD_FE_56(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_58(m, d, s, x, ...) m(d, x) s() _MSTD_FE_57(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_59(m, d, s, x, ...) m(d, x) s() _MSTD_FE_58(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_60(m, d, s, x, ...) m(d, x) s() _MSTD_FE_59(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_61(m, d, s, x, ...) m(d, x) s() _MSTD_FE_60(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_62(m, d, s, x, ...) m(d, x) s() _MSTD_FE_61(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_63(m, d, s, x, ...) m(d, x) s() _MSTD_FE_62(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_64(m, d, s, x, ...) m(d, x) s() _MSTD_FE_63(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_65(m, d, s, x, ...) m(d, x) s() _MSTD_FE_64(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_66(m, d, s, x, ...) m(d, x) s() _MSTD_FE_65(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_67(m, d, s, x, ...) m(d, x) s() _MSTD_FE_66(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_68(m, d, s, x, ...) m(d, x) s() _MSTD_FE_67(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_69(m, d, s, x, ...) m(d, x) s() _MSTD_FE_68(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_70(m, d, s, x, ...) m(d, x) s() _MSTD_FE_69(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_71(m, d, s, x, ...) m(d, x) s() _MSTD_FE_70(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_72(m, d, s, x, ...) m(d, x) s() _MSTD_FE_71(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_73(m, d, s, x, ...) m(d, x) s() _MSTD_FE_72(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_74(m, d, s, x, ...) m(d, x) s() _MSTD_FE_73(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_75(m, d, s, x, ...) m(d, x) s() _MSTD_FE_74(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_76(m, d, s, x, ...) m(d, x) s() _MSTD_FE_75(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_77(m, d, s, x, ...) m(d, x) s() _MSTD_FE_76(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_78(m, d, s, x, ...) m(d, x) s() _MSTD_FE_77(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_79(m, d, s, x, ...) m(d, x) s() _MSTD_FE_78(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_80(m, d, s, x, ...) m(d, x) s() _MSTD_FE_79(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_81(m, d, s, x, ...) m(d, x) s() _MSTD_FE_80(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_82(m, d, s, x, ...) m(d, x) s() _MSTD_FE_81(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_83(m, d, s, x, ...) m(d, x) s() _MSTD_FE_82(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_84(m, d, s, x, ...) m(d, x) s() _MSTD_FE_83(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_85(m, d, s, x, ...) m(d, x) s() _MSTD_FE_84(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_86(m, d, s, x, ...) m(d, x) s() _MSTD_FE_85(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_87(m, d, s, x, ...) m(d, x) s() _MSTD_FE_86(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_88(m, d, s, x, ...) m(d, x) s() _MSTD_FE_87(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_89(m, d, s, x, ...) m(d, x) s() _MSTD_FE_88(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_90(m, d, s, x, ...) m(d, x) s() _MSTD_FE_89(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_91(m, d, s, x, ...) m(d, x) s() _MSTD_FE_90(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_92(m, d, s, x, ...) m(d, x) s() _MSTD_FE_91(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_93(m, d, s, x, ...) m(d, x) s() _MSTD_FE_92(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_94(m, d, s, x, ...) m(d, x) s() _MSTD_FE_93(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_95(m, d, s, x, ...) m(d, x) s() _MSTD_FE_94(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_96(m, d, s, x, ...) m(d, x) s() _MSTD_FE_95(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_97(m, d, s, x, ...) m(d, x) s() _MSTD_FE_96(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_98(m, d, s, x, ...) m(d, x) s() _MSTD_FE_97(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_99(m, d, s, x, ...) m(d, x) s() _MSTD_FE_98(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_100(m, d, s, x, ...) m(d, x) s() _MSTD_FE_99(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_101(m, d, s, x, ...) m(d, x) s() _MSTD_FE_100(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_102(m, d, s, x, ...) m(d, x) s() _MSTD_FE_101(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_103(m, d, s, x, ...) m(d, x) s() _MSTD_FE_102(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_104(m, d, s, x, ...) m(d, x) s() _MSTD_FE_103(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_105(m, d, s, x, ...) m(d, x) s() _MSTD_FE_104(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_106(m, d, s, x, ...) m(d, x) s() _MSTD_FE_105(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_107(m, d, s, x, ...) m(d, x) s() _MSTD_FE_106(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_108(m, d, s, x, ...) m(d, x) s() _MSTD_FE_107(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_109(m, d, s, x, ...) m(d, x) s() _MSTD_FE_108(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_110(m, d, s, x, ...) m(d, x) s() _MSTD_FE_109(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_111(m, d, s, x, ...) m(d, x) s() _MSTD_FE_110(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_112(m, d, s, x, ...) m(d, x) s() _MSTD_FE_111(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_113(m, d, s, x, ...) m(d, x) s() _MSTD_FE_112(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_114(m, d, s, x, ...) m(d, x) s() _MSTD_FE_113(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_115(m, d, s, x, ...) m(d, x) s() _MSTD_FE_114(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_116(m, d, s, x, ...) m(d, x) s() _MSTD_FE_115(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_117(m, d, s, x, ...) m(d, x) s() _MSTD_FE_116(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_118(m, d, s, x, ...) m(d, x) s() _MSTD_FE_117(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_119(m, d, s, x, ...) m(d, x) s() _MSTD_FE_118(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_120(m, d, s, x, ...) m(d, x) s() _MSTD_FE_119(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_121(m, d, s, x, ...) m(d, x) s() _MSTD_FE_120(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_122(m, d, s, x, ...) m(d, x) s() _MSTD_FE_121(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_123(m, d, s, x, ...) m(d, x) s() _MSTD_FE_122(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_124(m, d, s, x, ...) m(d, x) s() _MSTD_FE_123(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_125(m, d, s, x, ...) m(d, x) s() _MSTD_FE_124(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_126(m, d, s, x, ...) m(d, x) s() _MSTD_FE_125(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_127(m, d, s, x, ...) m(d, x) s() _MSTD_FE_126(m, d, s, __VA_ARGS__)
			#define _MSTD_FE_128(m, d, s, x, ...) m(d, x) s() _MSTD_FE_127(m, d, s, __VA_ARGS__)
		// clang-format on
		#endif

		#pragma endregion

	#endif

	#pragma endregion

	// define MSTD_ENABLE_ENUMS_MACROS to use macros in enums region
	#pragma region ENUMS

	#ifdef MSTD_ENABLE_ENUMS_MACROS

		#define _ENUM_COUNT(unused, tuple) +1
		#define _ENUM_TO_STRING_CASE_HELPER(enum_name, name, ...) \
		case enum_name::name: return #name;
		#define _ENUM_TO_STRING_CASE(enum_name, tuple) _INVOKE(_ENUM_TO_STRING_CASE_HELPER, (enum_name, BREAK_TUPLE(tuple), ~))
		#define _ENUM_FROM_STRING_IF_HELPER(enum_name, name, ...) \
			if (s == #name) return enum_name::name;
		#define _ENUM_FROM_STRING_IF(enum_name, tuple) _INVOKE(_ENUM_FROM_STRING_IF_HELPER, (enum_name, BREAK_TUPLE(tuple), ~))

		#define _ENUM_DECLARATION(type, name, base, elem_func, ...) type name base { LIST_DO_FOR_EACH(elem_func, __VA_ARGS__) };

		#define _ENUM_SIZE_FUNC(name, ...)                                      \
			template<class T>                                                   \
			inline _MSTD_CONSTEXPR20 size_t size() noexcept;                    \
			template<>                                                          \
			inline _MSTD_CONSTEXPR20 size_t size<name>() noexcept {             \
				return 0 _FOR_EACH(_ENUM_COUNT, ~, _NO_SEPARATOR, __VA_ARGS__); \
			}

		#define _ENUM_TO_STRING_FUNC(name, case_func, ...)                   \
			inline const ::std::string to_string(const name& v) {            \
					switch (v) {                                             \
						DO_FOR_EACH_WITH_CONST(case_func, name, __VA_ARGS__) \
					default: return "UNKNOWN";                               \
					}                                                        \
			}

		#define _ENUM_STREAM_OPERATOR(name)                                                                     \
			inline ::std::ostream& operator<<(::std::ostream& os, const name& v) { return os << to_string(v); }

		#define _ENUM_FROM_STRING_FUNC(name, case_func, ...)              \
			template<class T>                                             \
			inline T from_string(const std::string&);                     \
			template<>                                                    \
			inline name from_string<name>(const std::string& s) {         \
				DO_FOR_EACH_WITH_CONST(case_func, name, __VA_ARGS__)      \
				throw std::invalid_argument("Unknown enum string: " + s); \
			}

		#define _ENUM_TEMPLATE(type, name, base, declaration_func, size_func, to_string_func, from_string_func, ...)       \
			declaration_func(type, name, base, __VA_ARGS__) size_func(name, __VA_ARGS__) to_string_func(name, __VA_ARGS__) \
			  _ENUM_STREAM_OPERATOR(name) from_string_func(name, __VA_ARGS__)

		#pragma region STANDARD_ENUMS

		#define _STANDARD_ENUM_ELEMENT(tuple) _MSTD_FIRST tuple
		#define _STANDARD_ENUM_STRING_TO_STRING_CASE_HELPER(enum_name, name, string) \
		case enum_name::name: return string;
		#define _STANDARD_ENUM_STRING_TO_STRING_CASE(enum_name, tuple)                            \
			_INVOKE(_STANDARD_ENUM_STRING_TO_STRING_CASE_HELPER, (enum_name, BREAK_TUPLE(tuple)))
		#define _STANDARD_ENUM_STRING_FROM_STRING_IF_HELPER(enum_name, name, string) \
			if (s == string) return enum_name::name;
		#define _STANDARD_ENUM_STRING_FROM_STRING_IF(enum_name, tuple)                            \
			_INVOKE(_STANDARD_ENUM_STRING_FROM_STRING_IF_HELPER, (enum_name, BREAK_TUPLE(tuple)))

		#define _STANDARD_ENUM_DECLARATION(type, name, base, ...)                    \
			_ENUM_DECLARATION(type, name, base, _STANDARD_ENUM_ELEMENT, __VA_ARGS__)

		#define _STANDARD_ENUM_SIZE_FUNC(name, ...) _ENUM_SIZE_FUNC(name, __VA_ARGS__)

		#define _STANDARD_ENUM_TO_STRING_FUNC(name, ...) _ENUM_TO_STRING_FUNC(name, _ENUM_TO_STRING_CASE, __VA_ARGS__)

		#define _STANDARD_ENUM_STRING_TO_STRING_FUNC(name, ...)                           \
			_ENUM_TO_STRING_FUNC(name, _STANDARD_ENUM_STRING_TO_STRING_CASE, __VA_ARGS__)

		#define _STANDARD_ENUM_FROM_STRING_FUNC(name, ...) _ENUM_FROM_STRING_FUNC(name, _ENUM_FROM_STRING_IF, __VA_ARGS__)

		#define _STANDARD_ENUM_STRING_FROM_STRING_FUNC(name, ...)                           \
			_ENUM_FROM_STRING_FUNC(name, _STANDARD_ENUM_STRING_FROM_STRING_IF, __VA_ARGS__)

		#define _STANDARD_ENUM_FUNC_TEMPLATE(type, name, base, declaration_func, size_func, to_string_func, from_string_func, \
		  ...)                                                                                                                \
			_ENUM_TEMPLATE(type, name, base, declaration_func, size_func, to_string_func, from_string_func, __VA_ARGS__)

		#define _STANDARD_ENUM_TEMPLATE(type, name, base, ...)                                                   \
			_STANDARD_ENUM_FUNC_TEMPLATE(type, name, base, _STANDARD_ENUM_DECLARATION, _STANDARD_ENUM_SIZE_FUNC, \
			  _STANDARD_ENUM_TO_STRING_FUNC, _STANDARD_ENUM_FROM_STRING_FUNC, __VA_ARGS__)
		#define _STANDARD_ENUM_STRING_TEMPLATE(type, name, base, ...)                                            \
			_STANDARD_ENUM_FUNC_TEMPLATE(type, name, base, _STANDARD_ENUM_DECLARATION, _STANDARD_ENUM_SIZE_FUNC, \
			  _STANDARD_ENUM_STRING_TO_STRING_FUNC, _STANDARD_ENUM_STRING_FROM_STRING_FUNC, __VA_ARGS__)

		#define _STANDARD_ENUM(name, base, ...)		  _STANDARD_ENUM_TEMPLATE(enum, name, base, __VA_ARGS__)
		#define _STANDARD_ENUM_CLASS(name, base, ...) _STANDARD_ENUM_TEMPLATE(enum class, name, base, __VA_ARGS__)

		#define _STANDARD_ENUM_STRING(name, base, ...)		 _STANDARD_ENUM_STRING_TEMPLATE(enum, name, base, __VA_ARGS__)
		#define _STANDARD_ENUM_CLASS_STRING(name, base, ...) _STANDARD_ENUM_STRING_TEMPLATE(enum class, name, base, __VA_ARGS__)

		/**
		 * @brief Enum (name, enumerators as tuples (A), (B), ...) with size<name>(), to_string(), operator<< and from_string<name>().
		 *
		 * Variants: ENUM*, ENUM_BASE* (with underlying type), ENUM_CLASS*, ENUM_CLASS_BASE*.
		 */
		/// @{
		#define ENUM(name, ...) _STANDARD_ENUM(name, , __VA_ARGS__)
		/// @brief ENUM with underlying type base.
		#define ENUM_BASE(name, base, ...) _STANDARD_ENUM(name, : base, __VA_ARGS__)
		/// @brief ENUM as enum class.
		#define ENUM_CLASS(name, ...) _STANDARD_ENUM_CLASS(name, , __VA_ARGS__)
		/// @brief ENUM as enum class with underlying type base.
		#define ENUM_CLASS_BASE(name, base, ...) _STANDARD_ENUM_CLASS(name, : base, __VA_ARGS__)
		/// @}

		/**
		 * @brief Enum (name, enumerators as tuples (A, "string"), ...) using the given strings in to_string() and from_string().
		 *
		 * Variants: ENUM*, ENUM_BASE* (with underlying type), ENUM_CLASS*, ENUM_CLASS_BASE*.
		 */
		/// @{
		#define ENUM_STRING(name, ...) _STANDARD_ENUM_STRING(name, , __VA_ARGS__)
		/// @brief ENUM_STRING with underlying type base.
		#define ENUM_BASE_STRING(name, base, ...) _STANDARD_ENUM_STRING(name, : base, __VA_ARGS__)
		/// @brief ENUM_STRING as enum class.
		#define ENUM_CLASS_STRING(name, ...) _STANDARD_ENUM_CLASS_STRING(name, , __VA_ARGS__)
		/// @brief ENUM_STRING as enum class with underlying type base.
		#define ENUM_CLASS_BASE_STRING(name, base, ...) _STANDARD_ENUM_CLASS_STRING(name, : base, __VA_ARGS__)
	/// @}

		#pragma endregion

		#pragma region ENUMS_WITH_VALUE

		#define _VALUE_ENUM_ELEMENT_HELPER(name, value, ...) name = value
		#define _VALUE_ENUM_ELEMENT(tuple)					 _INVOKE(_VALUE_ENUM_ELEMENT_HELPER, (BREAK_TUPLE(tuple), ~))
		#define _VALUE_ENUM_STRING_TO_STRING_CASE_HELPER(enum_name, name, value, string) \
		case enum_name::name: return string;
		#define _VALUE_ENUM_STRING_TO_STRING_CASE(enum_name, tuple)                            \
			_INVOKE(_VALUE_ENUM_STRING_TO_STRING_CASE_HELPER, (enum_name, BREAK_TUPLE(tuple)))
		#define _VALUE_ENUM_STRING_FROM_STRING_IF_HELPER(enum_name, name, value, string) \
			if (s == string) return enum_name::name;
		#define _VALUE_ENUM_STRING_FROM_STRING_IF(enum_name, tuple)                            \
			_INVOKE(_VALUE_ENUM_STRING_FROM_STRING_IF_HELPER, (enum_name, BREAK_TUPLE(tuple)))

		#define _VALUE_ENUM_DECLARATION(type, name, base, ...)                    \
			_ENUM_DECLARATION(type, name, base, _VALUE_ENUM_ELEMENT, __VA_ARGS__)

		#define _VALUE_ENUM_SIZE_FUNC(name, ...) _ENUM_SIZE_FUNC(name, __VA_ARGS__)

		#define _VALUE_ENUM_TO_STRING_FUNC(name, ...) _ENUM_TO_STRING_FUNC(name, _ENUM_TO_STRING_CASE, __VA_ARGS__)
		#define _VALUE_ENUM_STRING_TO_STRING_FUNC(name, ...)                           \
			_ENUM_TO_STRING_FUNC(name, _VALUE_ENUM_STRING_TO_STRING_CASE, __VA_ARGS__)

		#define _VALUE_ENUM_FROM_STRING_FUNC(name, ...) _ENUM_FROM_STRING_FUNC(name, _ENUM_FROM_STRING_IF, __VA_ARGS__)
		#define _VALUE_ENUM_STRING_FROM_STRING_FUNC(name, ...)                           \
			_ENUM_FROM_STRING_FUNC(name, _VALUE_ENUM_STRING_FROM_STRING_IF, __VA_ARGS__)

		#define _VALUE_ENUM_FUNC_TEMPLATE(type, name, base, declaration, size_func, to_string_func, from_string_func, ...) \
			_ENUM_TEMPLATE(type, name, base, declaration, size_func, to_string_func, from_string_func, __VA_ARGS__)

		#define _VALUE_ENUM_TEMPLATE(type, name, base, ...)                                             \
			_VALUE_ENUM_FUNC_TEMPLATE(type, name, base, _VALUE_ENUM_DECLARATION, _VALUE_ENUM_SIZE_FUNC, \
			  _VALUE_ENUM_TO_STRING_FUNC, _VALUE_ENUM_FROM_STRING_FUNC, __VA_ARGS__)
		#define _VALUE_ENUM_STRING_TEMPLATE(type, name, base, ...)                                      \
			_VALUE_ENUM_FUNC_TEMPLATE(type, name, base, _VALUE_ENUM_DECLARATION, _VALUE_ENUM_SIZE_FUNC, \
			  _VALUE_ENUM_STRING_TO_STRING_FUNC, _VALUE_ENUM_STRING_FROM_STRING_FUNC, __VA_ARGS__)

		#define _VALUE_ENUM(name, base, ...)	   _VALUE_ENUM_TEMPLATE(enum, name, base, __VA_ARGS__)
		#define _VALUE_ENUM_CLASS(name, base, ...) _VALUE_ENUM_TEMPLATE(enum class, name, base, __VA_ARGS__)

		#define _VALUE_ENUM_STRING(name, base, ...)		  _VALUE_ENUM_STRING_TEMPLATE(enum, name, base, __VA_ARGS__)
		#define _VALUE_ENUM_CLASS_STRING(name, base, ...) _VALUE_ENUM_STRING_TEMPLATE(enum class, name, base, __VA_ARGS__)

		/**
		 * @brief Enum (name, enumerators as tuples (A, value), ...) with size<name>(), to_string(), operator<< and from_string<name>().
		 *
		 * Variants: ENUM*, ENUM_BASE* (with underlying type), ENUM_CLASS*, ENUM_CLASS_BASE*.
		 */
		/// @{
		#define ENUM_VALUE(name, ...) _VALUE_ENUM(name, , __VA_ARGS__)
		/// @brief ENUM_VALUE with underlying type base.
		#define ENUM_BASE_VALUE(name, base, ...) _VALUE_ENUM(name, : base, __VA_ARGS__)
		/// @brief ENUM_VALUE as enum class.
		#define ENUM_CLASS_VALUE(name, ...) _VALUE_ENUM_CLASS(name, , __VA_ARGS__)
		/// @brief ENUM_VALUE as enum class with underlying type base.
		#define ENUM_CLASS_BASE_VALUE(name, base, ...) _VALUE_ENUM_CLASS(name, : base, __VA_ARGS__)
		/// @}

		/**
		 * @brief Enum (name, enumerators as tuples (A, value, "string"), ...) using the given strings in to_string() and from_string().
		 *
		 * Variants: ENUM*, ENUM_BASE* (with underlying type), ENUM_CLASS*, ENUM_CLASS_BASE*.
		 */
		/// @{
		#define ENUM_VALUE_STRING(name, ...) _VALUE_ENUM_STRING(name, , __VA_ARGS__)
		/// @brief ENUM_VALUE_STRING with underlying type base.
		#define ENUM_BASE_VALUE_STRING(name, base, ...) _VALUE_ENUM_STRING(name, : base, __VA_ARGS__)
		/// @brief ENUM_VALUE_STRING as enum class.
		#define ENUM_CLASS_VALUE_STRING(name, ...) _VALUE_ENUM_CLASS_STRING(name, , __VA_ARGS__)
		/// @brief ENUM_VALUE_STRING as enum class with underlying type base.
		#define ENUM_CLASS_BASE_VALUE_STRING(name, base, ...) _VALUE_ENUM_CLASS_STRING(name, : base, __VA_ARGS__)
	/// @}

		#pragma endregion

	#endif

	#pragma endregion

	// define MSTD_ENABLE_CLONE_FUNC_MACROS to use macros in clone func region
	#pragma region CLONE_FUNC

	#ifdef MSTD_ENABLE_CLONE_FUNC_MACROS

		#pragma region CLONE_FUNC_DECLARATION

		#define _DECLARE_CLONE_FUNC_TEMPLATE(class_name, base_class_operator) \
			virtual class_name* Clone() const base_class_operator;            \
			void CloneTo(class_name* cloned) const;

		/// @brief Declares virtual Clone() and CloneTo() (plain, override or pure virtual).
		/// @{
		#define DECLARE_CLONE_FUNC(class_name)			 _DECLARE_CLONE_FUNC_TEMPLATE(class_name, )
		#define DECLARE_OVERRIDED_CLONE_FUNC(class_name) _DECLARE_CLONE_FUNC_TEMPLATE(class_name, override)
		#define DECLARE_ABSTRACT_CLONE_FUNC(class_name)	 _DECLARE_CLONE_FUNC_TEMPLATE(class_name, = 0)
	/// @}

		#pragma endregion

		#pragma region CLONE_FUNC_DECLARATION_WITH_DEFINITION

		#define _FIELD_CLONE_HELPER(fieldName, value) cloned->fieldName = value;
		/// @brief cloned->field = value; from a (field, value) tuple.
		#define FIELD_CLONE(tuple) _INVOKE(_FIELD_CLONE_HELPER, (BREAK_TUPLE(tuple)))

		/// @brief Tuple copying the field.
		#define STANDARD_CLONE(fieldName) MAKE_TUPLE(fieldName, fieldName)
		/// @brief Tuple deep copying the pointed value of the field.
		#define POINTER_DEEP_CLONE(fieldName, valueType) MAKE_TUPLE(fieldName, new valueType(*fieldName))

		// (class_name, skipped, fields...): clones the fields after the first two elements
		#define _CLONE_FIELDS(class_name, ...) _MSTD_CAT(_CLONE_FIELDS_, _MSTD_IS_MANY(__VA_ARGS__))(__VA_ARGS__)
		#define _CLONE_FIELDS_0(skipped)
		#define _CLONE_FIELDS_1(skipped, ...) DO_FOR_EACH(FIELD_CLONE, __VA_ARGS__)

		// (first, fields...) -> (first, STANDARD_CLONE(fields)...)
		#define _STANDARD_CLONE_LIST(...)		   _MSTD_CAT(_STANDARD_CLONE_LIST_, _MSTD_IS_MANY(__VA_ARGS__))(__VA_ARGS__)
		#define _STANDARD_CLONE_LIST_0(first)	   first
		#define _STANDARD_CLONE_LIST_1(first, ...) first, LIST_DO_FOR_EACH(STANDARD_CLONE, __VA_ARGS__)

		#define _CLONE_FUNC_BODY(class_name)           \
			{                                          \
				class_name* cloned = new class_name(); \
				CloneTo(cloned);                       \
				return cloned;                         \
			}

		// (base_class_func, base_class_operator, class_name, skipped, fields...)
		#define _DECLARE_CLONE_FUNC_WITH_DEFINITION_TEMPLATE(base_class_func, base_class_operator, ...)                   \
			virtual _MSTD_FIRST(__VA_ARGS__) * Clone() const base_class_operator _CLONE_FUNC_BODY(                        \
												 _MSTD_FIRST(__VA_ARGS__)                                                 \
											   ) void CloneTo([[maybe_unused]] _MSTD_FIRST(__VA_ARGS__) * cloned) const { \
				base_class_func _CLONE_FIELDS(__VA_ARGS__)                                                                \
			}

		/// @brief Defines Clone() and CloneTo() in the class: (class_name[, (field, value) tuples...]).
		#define DECLARE_CLONE_FUNC_WITH_DEFINITION_ADVANCED(...)                                    \
			_DECLARE_CLONE_FUNC_WITH_DEFINITION_TEMPLATE(, , _MSTD_FIRST(__VA_ARGS__), __VA_ARGS__)
		/// @brief Like DECLARE_CLONE_FUNC_WITH_DEFINITION_ADVANCED, also clones the base: (class_name, base_class_name[, tuples...]).
		#define DECLARE_CLONE_BASE_FUNC_WITH_DEFINITION_ADVANCED(class_name, ...)                   \
			_DECLARE_CLONE_FUNC_WITH_DEFINITION_TEMPLATE(_MSTD_FIRST(__VA_ARGS__)::CloneTo(cloned); \
			  , override, class_name, __VA_ARGS__)

		/// @brief Defines Clone() and CloneTo() copying the fields: (class_name[, fields...]).
		#define DECLARE_CLONE_FUNC_WITH_DEFINITION(...)                                    \
			DECLARE_CLONE_FUNC_WITH_DEFINITION_ADVANCED(_STANDARD_CLONE_LIST(__VA_ARGS__))
		/// @brief Like DECLARE_CLONE_FUNC_WITH_DEFINITION, also clones the base: (class_name, base_class_name[, fields...]).
		#define DECLARE_CLONE_BASE_FUNC_WITH_DEFINITION(class_name, ...)                                    \
			DECLARE_CLONE_BASE_FUNC_WITH_DEFINITION_ADVANCED(class_name, _STANDARD_CLONE_LIST(__VA_ARGS__))

		#pragma endregion

		#pragma region CLONE_FUNC_DEFINITION

		// (base_class_func, class_name, skipped, fields...)
		#define _CLONE_FUNC_DEFINITION_TEMPLATE(base_class_func, ...)                                              \
			_MSTD_FIRST(__VA_ARGS__) *                                                                             \
			  _MSTD_FIRST(__VA_ARGS__)::Clone() const _CLONE_FUNC_BODY(_MSTD_FIRST(__VA_ARGS__)) void _MSTD_FIRST( \
				__VA_ARGS__                                                                                        \
			  )::CloneTo([[maybe_unused]] _MSTD_FIRST(__VA_ARGS__) * cloned) const {                               \
				base_class_func _CLONE_FIELDS(__VA_ARGS__)                                                         \
			}

		/// @brief Out-of-class definition of Clone() and CloneTo(): (class_name[, (field, value) tuples...]).
		#define CLONE_FUNC_DEFINITION_ADVANCED(...) _CLONE_FUNC_DEFINITION_TEMPLATE(, _MSTD_FIRST(__VA_ARGS__), __VA_ARGS__)
		/// @brief Out-of-class definition, also clones the base: (class_name, base_class_name[, tuples...]).
		#define CLONE_BASE_FUNC_DEFINITION_ADVANCED(class_name, ...)                                             \
			_CLONE_FUNC_DEFINITION_TEMPLATE(_MSTD_FIRST(__VA_ARGS__)::CloneTo(cloned);, class_name, __VA_ARGS__)

		/// @brief Out-of-class definition copying the fields: (class_name[, fields...]).
		#define CLONE_FUNC_DEFINITION(...) CLONE_FUNC_DEFINITION_ADVANCED(_STANDARD_CLONE_LIST(__VA_ARGS__))
		/// @brief Out-of-class definition, also clones the base: (class_name, base_class_name[, fields...]).
		#define CLONE_BASE_FUNC_DEFINITION(class_name, ...)                                    \
			CLONE_BASE_FUNC_DEFINITION_ADVANCED(class_name, _STANDARD_CLONE_LIST(__VA_ARGS__))

		#pragma endregion

	#endif

	#pragma endregion

	// define MSTD_ENABLE_EXTRA_MACROS to use macros in extra region
	#pragma region EXTRA

	#ifdef MSTD_ENABLE_EXTRA_MACROS

		/// @brief Name of the variable as a string literal.
		#define VAR_TO_STRING(var) #var

	#endif

	#pragma endregion
/// @}

#endif