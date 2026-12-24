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

#if _MSTD_HAS_TRADITIONAL_PREPROCESSOR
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

// 1 if the argument is a tuple (starts with parentheses), otherwise 0
#define _MSTD_SECOND_I(first, second, ...) second
#define _MSTD_SECOND(...)				   _MSTD_EXPAND(_MSTD_SECOND_I(__VA_ARGS__, ~))
#define _MSTD_PROBE(...)				   ~, 1,
#define _MSTD_IS_TUPLE(value)			   _MSTD_SECOND(_MSTD_PROBE value, 0)

// 1 if the argument is empty, otherwise 0
#define _MSTD_IS_EMPTY(value)	_MSTD_CAT(_MSTD_IS_EMPTY_, _MSTD_IS_TUPLE(value))(value)
#define _MSTD_IS_EMPTY_0(value) _MSTD_SECOND(_MSTD_PROBE value(), 0)
#define _MSTD_IS_EMPTY_1(value) 0

// name or (name, base) -> macro(name, base, __VA_ARGS__) with an empty base for a name
#define _MSTD_WITH_BASE(macro, head, ...)	 _MSTD_CAT(_MSTD_WITH_BASE_, _MSTD_IS_TUPLE(head))(macro, head, __VA_ARGS__)
#define _MSTD_WITH_BASE_0(macro, name, ...)	 macro(name, , __VA_ARGS__)
#define _MSTD_WITH_BASE_1(macro, tuple, ...) _MSTD_WITH_BASE_I(macro, BREAK_TUPLE(tuple), __VA_ARGS__)
#define _MSTD_WITH_BASE_I(macro, ...)		 macro(__VA_ARGS__)

#pragma endregion

#pragma region FOR_EACH

// _FOR_EACH(m, d, s, x...) expands to m(d, x1) s() m(d, x2) s() ... m(d, x_n)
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
#include <array>
#include <initializer_list>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace mstd::utils {
	/// @brief Enumerator of an enum of the ENUM macros and its text.
	/// @tparam Bits true for an enum of bits (ENUM_FLAGS)
	template<class E, bool Bits>
	struct enum_item {
		/// @brief Value.
		E value;
		/// @brief Text of to_string and from_string.
		std::string_view text;
		/// @brief True for an enum of bits.
		static constexpr bool is_bits = Bits;
	};

	/// @brief Items of the array (a function can return std::array).
	template<class E, bool Bits, size_t N, size_t... Indexes>
	[[nodiscard]] constexpr std::array<enum_item<E, Bits>, N> enum_items(const enum_item<E, Bits> (&items)[N],
	  const std::index_sequence<Indexes...>) noexcept {
		return { items[Indexes]... };
	}

	/// @brief List of types.
	template<class... Ts>
	struct enum_types {};

	/// @brief Type of the comparison of values: enumerators can have different types in the definition of their enum.
	template<class T, class... Ts>
	using enum_value_type = std::conditional_t<std::is_same_v<enum_types<T, Ts...>, enum_types<Ts..., T>>, T, long long>;

	/// @brief Lowest of the values (MinNum of the ENUM macros).
	template<class T, class... Ts>
	[[nodiscard]] constexpr auto enum_min_value(const T first, const Ts... others) noexcept {
		auto result = static_cast<enum_value_type<T, Ts...>>(first);
			for (const auto value : { result, static_cast<enum_value_type<T, Ts...>>(others)... }) {
				result = value < result ? value : result;
			}
		return result;
	}

	/// @brief Highest of the values (MaxNum of the ENUM macros).
	template<class T, class... Ts>
	[[nodiscard]] constexpr auto enum_max_value(const T first, const Ts... others) noexcept {
		auto result = static_cast<enum_value_type<T, Ts...>>(first);
			for (const auto value : { result, static_cast<enum_value_type<T, Ts...>>(others)... }) {
				result = result < value ? value : result;
			}
		return result;
	}

	/// @brief Value of the item with the text.
	/// @throws std::invalid_argument for an unknown text
	template<class E, bool Bits, size_t N>
	[[nodiscard]] constexpr E enum_from_text(const std::array<enum_item<E, Bits>, N>& items, const std::string_view text) {
			for (const auto& item : items) {
					if (item.text == text) { return item.value; }
			}
		throw std::invalid_argument("Unknown enum string: " + std::string(text));
	}
} // namespace mstd::utils

// Every macro of an enumerator gets (enum_name, prefix) and its tuple: (name), (name, value), (name, value, text) or
// (name, , text). _ENUM_ITEM calls macro(enum_name, prefix, name, value, text, ...) with empty missing elements.
#define _ENUM_ITEM(macro, context, tuple) _INVOKE(macro, (BREAK_TUPLE(context), BREAK_TUPLE(tuple), , , ~))

#define _ENUM_NAME(context, tuple)				   _ENUM_ITEM(_ENUM_NAME_I, context, tuple)
#define _ENUM_NAME_I(enum_name, prefix, name, ...) prefix##name

// name [= value], a value which is not given: the next number (ENUM) or the next bit (ENUM_FLAGS)
#define _ENUM_NUMBER(context, tuple)						_ENUM_ITEM(_ENUM_NUMBER_I, context, tuple)
#define _ENUM_NUMBER_I(enum_name, prefix, name, value, ...) prefix##name _MSTD_CAT(_ENUM_VALUE_, _MSTD_IS_EMPTY(value))(value, )
#define _ENUM_BIT(context, tuple)							_ENUM_ITEM(_ENUM_BIT_I, context, tuple)
#define _ENUM_BIT_I(enum_name, prefix, name, value, ...)                       \
	prefix##name _MSTD_CAT(_ENUM_VALUE_, _MSTD_IS_EMPTY(value))(value,         \
	  = 1ull << static_cast<unsigned>(mstd_bits_of_##enum_name::prefix##name))
#define _ENUM_VALUE_0(value, next) = value
#define _ENUM_VALUE_1(value, next) next

// names without a value in the helper enum mstd_bits_of_<enum>: their numbers are the indexes of the bits
#define _ENUM_BIT_INDEX(context, tuple)						   _ENUM_ITEM(_ENUM_BIT_INDEX_I, context, tuple)
#define _ENUM_BIT_INDEX_I(enum_name, prefix, name, value, ...) _MSTD_CAT(_ENUM_BIT_INDEX_, _MSTD_IS_EMPTY(value))(prefix##name)
#define _ENUM_BIT_INDEX_0(name)
#define _ENUM_BIT_INDEX_1(name) name,

#define _ENUM_OR(context, tuple) | static_cast<unsigned long long>(_ENUM_NAME(context, tuple))

// text of an enumerator: the given one or its name without the prefix
#define _ENUM_TEXT(name, text)	 _MSTD_CAT(_ENUM_TEXT_, _MSTD_IS_EMPTY(text))(name, text)
#define _ENUM_TEXT_0(name, text) text
#define _ENUM_TEXT_1(name, text) #name

#define _ENUM_CASE(context, tuple) _ENUM_ITEM(_ENUM_CASE_I, context, tuple)
#define _ENUM_CASE_I(enum_name, prefix, name, value, text, ...)  \
	case enum_name::prefix##name: return _ENUM_TEXT(name, text);
#define _ENUM_TABLE_ITEM(context, tuple)							  _ENUM_ITEM(_ENUM_TABLE_ITEM_I, context, tuple)
#define _ENUM_TABLE_ITEM_I(enum_name, prefix, name, value, text, ...) { enum_name::prefix##name, _ENUM_TEXT(name, text) }

// functions of every enum, mstd_enum_items gives the enumerators to <mstd/enums.hpp> (argument-dependent lookup)
#define _ENUM_FUNCTIONS(enum_name, prefix, bits, other_values, ...)                                                         \
	[[nodiscard]] constexpr auto mstd_enum_items(const enum_name*) noexcept {                                               \
		constexpr ::mstd::utils::enum_item<enum_name, bits> items[] = { _FOR_EACH(_ENUM_TABLE_ITEM, (enum_name, prefix),    \
		  _COMMA_SEPARATOR, __VA_ARGS__) };                                                                                 \
		return ::mstd::utils::enum_items(items, ::std::make_index_sequence<sizeof(items) / sizeof(items[0])>());            \
	}                                                                                                                       \
	[[nodiscard]] constexpr ::std::string_view to_string(const enum_name value) noexcept {                                  \
			switch (value) { DO_FOR_EACH_WITH_CONST(_ENUM_CASE, (enum_name, prefix), __VA_ARGS__) other_values }            \
		return "UNKNOWN";                                                                                                   \
	}                                                                                                                       \
	inline ::std::ostream& operator<<(::std::ostream& stream, const enum_name value) { return stream << to_string(value); } \
	template<class E>                                                                                                       \
	E from_string(::std::string_view text);                                                                                 \
	template<>                                                                                                              \
	inline enum_name from_string<enum_name>(const ::std::string_view text) {                                                \
		return ::mstd::utils::enum_from_text(mstd_enum_items(static_cast<const enum_name*>(nullptr)), text);                \
	}

#define _ENUM_NUMBERS(type, name, base, prefix, ...)                                                                            \
	type name base { _FOR_EACH(_ENUM_NUMBER, (name, prefix), _COMMA_SEPARATOR, __VA_ARGS__),                                    \
		prefix##MinNum = ::mstd::utils::enum_min_value(_FOR_EACH(_ENUM_NAME, (name, prefix), _COMMA_SEPARATOR, __VA_ARGS__)),   \
		prefix##MaxNum = ::mstd::utils::enum_max_value(_FOR_EACH(_ENUM_NAME, (name, prefix), _COMMA_SEPARATOR, __VA_ARGS__)) }; \
	_ENUM_FUNCTIONS(name, prefix, false, , __VA_ARGS__)

// All (and sums of bits) have no case in to_string: All can be equal to an enumerator
#define _ENUM_BITS(type, name, base, prefix, ...)                                                                            \
	enum class mstd_bits_of_##name : unsigned char { DO_FOR_EACH_WITH_CONST(_ENUM_BIT_INDEX, (name, prefix), __VA_ARGS__) }; \
	type name base { prefix##None = 0, _FOR_EACH(_ENUM_BIT, (name, prefix), _COMMA_SEPARATOR, __VA_ARGS__),                  \
		prefix##All				  = 0ull DO_FOR_EACH_WITH_CONST(_ENUM_OR, (name, prefix), __VA_ARGS__) };                    \
	_ENUM_FUNCTIONS(name, prefix, true, default : break;, (None, 0), __VA_ARGS__)                                            \
	MSTD_FLAGS_OPERATORS(name)

// target(type, name, : base, prefix, tuples...) from (name[, base]) and an optional prefix before the first tuple
#define _ENUM_DEFINE(target, type, head, ...) _MSTD_WITH_BASE(_ENUM_WITH_BASE, head, target, type, __VA_ARGS__)
#define _ENUM_WITH_BASE(name, base, target, type, ...)                                     \
	_MSTD_CAT(_ENUM_PREFIX_, _MSTD_IS_TUPLE(_MSTD_FIRST(__VA_ARGS__)))(target, type, name, \
	  _MSTD_CAT(_ENUM_BASE_, _MSTD_IS_EMPTY(base))(base), __VA_ARGS__)
#define _ENUM_BASE_0(base)											 : base
#define _ENUM_BASE_1(base)
#define _ENUM_PREFIX_0(target, type, name, base, prefix, ...) target(type, name, base, prefix, __VA_ARGS__)
#define _ENUM_PREFIX_1(target, type, name, base, ...)		  target(type, name, base, , __VA_ARGS__)

/**
 * @brief Enum with MinNum and MaxNum, constexpr to_string() (std::string_view, "UNKNOWN" for other values), operator<<
 * and from_string<name>() (std::invalid_argument for an unknown text): ENUM(name, prefix, enumerators...).
 *
 * - name: the name or (name, underlying type), e.g. ENUM((code, uint8_t), (Ok), (Error));
 * - prefix (optional): added to the name of every enumerator, also MinNum and MaxNum: ENUM(shape, Shape, (Circle)) has
 *   ShapeCircle, ShapeMinNum and ShapeMaxNum, so many unscoped enums can be in one scope;
 * - enumerators: tuples (name), (name, value), (name, value, "text") or (name, , "text"). Without a value it is the
 *   next number, without a text to_string() gives the name without the prefix.
 *
 * Values must be different. MinNum and MaxNum are the lowest and the highest one. mstd::enum_range, mstd::enum_size and mstd::enum_values
 * (<mstd/enums.hpp>) know the enumerators.
 */
/// @{
#define ENUM(name, ...) _ENUM_DEFINE(_ENUM_NUMBERS, enum, name, __VA_ARGS__)
/// @brief ENUM as enum class.
#define ENUM_CLASS(name, ...) _ENUM_DEFINE(_ENUM_NUMBERS, enum class, name, __VA_ARGS__)
/// @}

/**
 * @brief Enum of bits for mstd::flags, with the same arguments and functions as ENUM and the operators of
 * MSTD_FLAGS_OPERATORS (include <mstd/flags.hpp>).
 *
 * It has None = 0 and All (every bit) instead of MinNum and MaxNum. Enumerators without a value are the bits
 * 1, 2, 4, ... in their order. An enumerator with a value can have many bits, to_string(flags) prefers its name:
 * ENUM_CLASS_FLAGS(rights, (Read), (Write), (Edit, Read | Write), (Run)) gives "Edit" for Read | Write.
 */
/// @{
#define ENUM_FLAGS(name, ...) _ENUM_DEFINE(_ENUM_BITS, enum, name, __VA_ARGS__)
/// @brief ENUM_FLAGS as enum class.
#define ENUM_CLASS_FLAGS(name, ...) _ENUM_DEFINE(_ENUM_BITS, enum class, name, __VA_ARGS__)
/// @}

#endif

#pragma endregion

// define MSTD_ENABLE_CLONE_FUNC_MACROS to use macros in clone func region
#pragma region CLONE_FUNC

#ifdef MSTD_ENABLE_CLONE_FUNC_MACROS

#define _DECLARE_CLONE_FUNC(class_name, specifier) \
	virtual class_name* Clone() const specifier;   \
	void CloneTo(class_name* cloned) const;

/// @brief Declares virtual Clone() and CloneTo() (plain, override or pure virtual).
/// @{
#define DECLARE_CLONE_FUNC(class_name)			 _DECLARE_CLONE_FUNC(class_name, )
#define DECLARE_OVERRIDED_CLONE_FUNC(class_name) _DECLARE_CLONE_FUNC(class_name, override)
#define DECLARE_ABSTRACT_CLONE_FUNC(class_name)	 _DECLARE_CLONE_FUNC(class_name, = 0)
/// @}

/// @brief Tuple deep copying the pointed value of the field.
#define POINTER_DEEP_CLONE(field_name, value_type) MAKE_TUPLE(field_name, new value_type(*field_name))

// field (copied) or (field, value)
#define _CLONE_FIELD(field)				 _MSTD_CAT(_CLONE_FIELD_, _MSTD_IS_TUPLE(field))(field)
#define _CLONE_FIELD_0(field)			 _CLONE_FIELD_VALUE(field, field)
#define _CLONE_FIELD_1(tuple)			 _INVOKE(_CLONE_FIELD_VALUE, (BREAK_TUPLE(tuple)))
#define _CLONE_FIELD_VALUE(field, value) cloned->field = value;
// (skipped, fields...)
#define _CLONE_FIELDS(...) _MSTD_CAT(_CLONE_FIELDS_, _MSTD_IS_MANY(__VA_ARGS__))(__VA_ARGS__)
#define _CLONE_FIELDS_0(skipped)
#define _CLONE_FIELDS_1(skipped, ...) DO_FOR_EACH(_CLONE_FIELD, __VA_ARGS__)
#define _CLONE_BASE(base_class)		  _MSTD_CAT(_CLONE_BASE_, _MSTD_IS_EMPTY(base_class))(base_class)
#define _CLONE_BASE_0(base_class)	  base_class::CloneTo(cloned);
#define _CLONE_BASE_1(base_class)
#define _CLONE_OVERRIDE(base_class) _MSTD_CAT(_CLONE_OVERRIDE_, _MSTD_IS_EMPTY(base_class))
#define _CLONE_OVERRIDE_0			override
#define _CLONE_OVERRIDE_1

// both functions: in the class (virtual, no scope, override) or out of it (class_name::)
#define _CLONE_FUNCS(class_name, base_class, declaration, scope, specifier, ...)                                         \
	declaration class_name* scope Clone() const specifier {                                                              \
		auto* cloned = new class_name();                                                                                 \
		CloneTo(cloned);                                                                                                 \
		return cloned;                                                                                                   \
	}                                                                                                                    \
	void scope CloneTo([[maybe_unused]] class_name* cloned) const { _CLONE_BASE(base_class) _CLONE_FIELDS(__VA_ARGS__) }

#define _CLONE_FUNCS_IN_CLASS(class_name, base_class, ...)                                    \
	_CLONE_FUNCS(class_name, base_class, virtual, , _CLONE_OVERRIDE(base_class), __VA_ARGS__)
#define _CLONE_FUNCS_OUT_OF_CLASS(class_name, base_class, ...) _CLONE_FUNCS(class_name, base_class, , class_name::, , __VA_ARGS__)

/**
 * @brief Defines Clone() and CloneTo() in the class: (class_name[, fields...]).
 *
 * - class_name: the name or (name, base class): the base is cloned too and Clone() is an override;
 * - fields: field (copied) or a tuple (field, value), e.g. POINTER_DEEP_CLONE(field, type).
 */
#define DECLARE_CLONE_FUNC_WITH_DEFINITION(...) _MSTD_WITH_BASE(_CLONE_FUNCS_IN_CLASS, _MSTD_FIRST(__VA_ARGS__), __VA_ARGS__)
/// @brief Out-of-class definition of Clone() and CloneTo() (declared by DECLARE_*CLONE_FUNC), with the same arguments as
/// DECLARE_CLONE_FUNC_WITH_DEFINITION.
#define CLONE_FUNC_DEFINITION(...) _MSTD_WITH_BASE(_CLONE_FUNCS_OUT_OF_CLASS, _MSTD_FIRST(__VA_ARGS__), __VA_ARGS__)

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
