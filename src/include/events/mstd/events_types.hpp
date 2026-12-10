/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_EVENTS_TYPES_HPP_
	#define _MSTD_EVENTS_TYPES_HPP_

	#include <mstd/config.hpp>

	#include <mstd/events_utils.hpp>

/**
 * @defgroup mstd_events_types events_types
 * @ingroup mstd_events
 * @brief Forward declarations and aliases of events (<mstd/events_types.hpp>).
 * @{
 */
namespace mstd {
	template<class... Args>
	class event_handler;
	/// @brief Event without arguments.
	using method_event_handler = event_handler<>;
} // namespace mstd

/// @}

#endif