/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_MANAGEMENT_UTILS_HPP_
	#define _MSTD_MANAGEMENT_UTILS_HPP_

	#include <mstd/config.hpp>

	#include <mstd/management_libs.hpp>

/**
 * @defgroup mstd_management_utils management_utils
 * @ingroup mstd_management
 * @brief Basic type utilities (<mstd/management_utils.hpp>).
 * @{
 */
namespace mstd {
	#pragma region REMOVE_CVREF
	/// @brief std::remove_cvref_t for C++17.
	#if _MSTD_HAS_CXX20
	template<class T>
	using remove_cvref_t = std::remove_cvref_t<T>;
	#else
	template<class T>
	using remove_cvref_t = std::remove_cv_t<std::remove_reference_t<T> >;
	#endif
	#pragma endregion
} // namespace mstd

/// @}

#endif