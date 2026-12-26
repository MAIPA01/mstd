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
	/**
	 * @brief Id of a callback of event_handler, different for every callback added to it.
	 *
	 * An id of a removed callback stays invalid also when its place is used by a new callback.
	 */
	struct event_id {
		/// @brief Place of the callback in the handler, reused after removing the callback.
		size_t id		 = 0;
		/// @brief Number of the added callback, different for every callback of the handler (0: no callback).
		uint64_t version = 0;

		/// @brief True if it is an id of an added callback (it could be removed later).
		[[nodiscard]] constexpr explicit operator bool() const noexcept { return version != 0; }

		/// @brief Checks if both are ids of the same callback.
		/// @{
		[[nodiscard]] friend constexpr bool operator==(const event_id& a, const event_id& b) noexcept {
			return a.id == b.id && a.version == b.version;
		}

		[[nodiscard]] friend constexpr bool operator!=(const event_id& a, const event_id& b) noexcept { return !(a == b); }

		/// @}
	};

	template<class... Args>
	class event_handler;
	/// @brief Event without arguments.
	using method_event_handler = event_handler<>;
} // namespace mstd

/// @}

#endif
