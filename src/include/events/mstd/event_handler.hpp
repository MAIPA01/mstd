/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_EVENT_HANDLER_HPP_
	#define _MSTD_EVENT_HANDLER_HPP_

	#include <mstd/config.hpp>

	#include <mstd/events_types.hpp>
	#include <mstd/functions.hpp>
	#include <mstd/stable_vector.hpp>

/**
 * @defgroup mstd_events_event_handler event_handler
 * @ingroup mstd_events
 * @brief Callbacks invoked on an event (<mstd/event_handler.hpp>).
 * @{
 */
namespace mstd {
	/**
	 * @brief List of callbacks called with the event arguments.
	 * @tparam Args arguments of the event
	 */
	template<class... Args>
	class event_handler {
	public:
		/// @brief Signature of the event.
		using event_type		   = void(Args...);
		/// @brief Stored callback.
		using event_action_handler = action_t<Args...>;

		/// @brief Container of callbacks.
		using events_type		   = stable_vector<event_action_handler>;

		/// @brief Id of a callback.
		using id_type			   = typename events_type::size_type;

	private:
		/// @brief Registered callbacks.
		events_type _events = {};

		/// @brief Argument for a callback that is not the last one: a copy if the callback can move from it (Arg is an
		/// rvalue reference), otherwise the argument itself.
		template<class Arg, class InvokeArg>
		[[nodiscard]] static _MSTD_CONSTEXPR20 decltype(auto) _shared_arg(InvokeArg& arg) {
				if constexpr (std::is_rvalue_reference_v<Arg>) { return remove_cvref_t<Arg>(arg); }
				else { return arg; }
		}

	public:
		/// @brief Handler without callbacks.
		_MSTD_CONSTEXPR20 event_handler() noexcept	= default;
		/// @brief Destructor.
		_MSTD_CONSTEXPR20 ~event_handler() noexcept = default;

		/// @brief Registers the callback, returns its id.
		_MSTD_CONSTEXPR20 id_type add_callback(const event_action_handler& callback) {
			_events.push_back(callback);
			return _events.back_id();
		}

		/// @brief Removes the callback with the id, returns false if there was none.
		_MSTD_CONSTEXPR20 bool remove_callback(const id_type callbackId) {
				if (!_events.has_value(callbackId)) { return false; }
			_events.erase(callbackId);
			return true;
		}

		/// @brief Removes all callbacks.
		_MSTD_CONSTEXPR20 void remove_all_callbacks() { _events.clear(); }

		/**
		 * @brief Calls every callback with the arguments.
		 *
		 * Callbacks may remove themselves, every callback except the last one gets its own copy of copyable arguments.
		 */
	#if _MSTD_HAS_CXX20
		template<class... InvokeArgs>
		requires (std::is_invocable_v<event_type, InvokeArgs...>)
	#else
		template<class... InvokeArgs, std::enable_if_t<std::is_invocable_v<event_type, InvokeArgs...>, bool> = true>
	#endif
		_MSTD_CONSTEXPR20 void invoke(InvokeArgs&&... args) const {
				if (_events.empty()) { return; }

			// copy of callbacks makes it safe for callback to remove itself
			const std::vector<event_action_handler> callbacks(_events.begin(), _events.end());
				for (size_t i = 0; i + 1 < callbacks.size(); ++i) {
						// every callback (except the last one) gets its own copy of arguments, so moving them is safe
						if constexpr ((std::is_copy_constructible_v<remove_cvref_t<Args>> && ...)) {
							callbacks[i](_shared_arg<Args>(args)...);
						}
						else { callbacks[i](std::forward<InvokeArgs>(args)...); }
				}
			callbacks.back()(std::forward<InvokeArgs>(args)...);
		}

		/// @brief Same as add_callback().
		_MSTD_CONSTEXPR20 id_type operator+=(const event_action_handler& callback) { return add_callback(callback); }

		/// @brief Same as remove_callback().
		_MSTD_CONSTEXPR20 bool operator-=(const id_type callbackId) { return remove_callback(callbackId); }

		/// @brief Same as invoke().
	#if _MSTD_HAS_CXX20
		template<class... InvokeArgs>
		requires (std::is_invocable_v<event_type, InvokeArgs...>)
	#else
		template<class... InvokeArgs, std::enable_if_t<std::is_invocable_v<event_type, InvokeArgs...>, bool> = true>
	#endif
		_MSTD_CONSTEXPR20 void operator()(InvokeArgs&&... args) const {
			invoke(std::forward<InvokeArgs>(args)...);
		}
	};
} // namespace mstd

/// @}
#endif