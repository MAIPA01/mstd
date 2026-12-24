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

#include <iterator>
#include <memory>
#include <type_traits>
#include <utility>

/**
 * @defgroup mstd_events_event_handler event_handler
 * @ingroup mstd_events
 * @brief Callbacks invoked on an event (<mstd/event_handler.hpp>).
 * @{
 */
namespace mstd {
	namespace utils {
		/// @brief Version of the next event_id. One counter for all handlers: only a copy of the handler has callbacks with
		/// the same ids, and an id stays unique also after an assignment to the handler.
		[[nodiscard]] inline uint64_t next_event_version() noexcept {
			static std::atomic<uint64_t> version { 0 };
			return version.fetch_add(1, std::memory_order_relaxed) + 1;
		}
	} // namespace utils

	/**
	 * @brief List of callbacks called with the event arguments.
	 *
	 * Many threads can invoke one constant handler at once if its callbacks allow it.
	 * @tparam Args arguments of the event
	 */
	template<class... Args>
	class event_handler {
	public:
		/// @brief Signature of the event.
		using event_type		   = void(Args...);
		/// @brief Stored callback.
		using event_action_handler = action_t<Args...>;

		/// @brief Id of a callback.
		using id_type			   = event_id;

	private:
		/// @brief Callback with the version of its id.
		struct _event_type {
			event_action_handler action;
			uint64_t version;
		};

		/// @brief Container of callbacks.
		using _events_type = stable_vector<_event_type>;

		/// @brief Registered callbacks (nullptr without callbacks). invoke() shares the list while it calls them.
		std::shared_ptr<_events_type> _events;

		/// @brief Copy of the list.
		[[nodiscard]] static std::shared_ptr<_events_type> _copy(const std::shared_ptr<_events_type>& events) {
			return events ? std::make_shared<_events_type>(*events) : nullptr;
		}

		/// @brief List which can be changed: a copy of the list if invoke() uses it now.
		[[nodiscard]] _events_type& _editable_events() {
				if (!_events) { _events = std::make_shared<_events_type>(); }
				else if (_events.use_count() != 1) { _events = _copy(_events); }
			return *_events;
		}

		/// @brief Argument for a callback that is not the last one: a copy if the callback can move from it (Arg is an
		/// rvalue reference), otherwise the argument itself.
		template<class Arg, class InvokeArg>
		[[nodiscard]] static constexpr decltype(auto) _shared_arg(InvokeArg& arg) {
				if constexpr (std::is_rvalue_reference_v<Arg>) { return remove_cvref_t<Arg>(arg); }
				else { return arg; }
		}

	public:
		/// @brief Handler without callbacks.
		event_handler() noexcept = default;

		/// @brief Copy constructor, also copies the callbacks.
		event_handler(const event_handler& other) : _events(_copy(other._events)) {}

		/// @brief Move constructor, other has no callbacks after it.
		event_handler(event_handler&& other) noexcept = default;

		/// @brief Destructor.
		~event_handler() noexcept					  = default;

		/// @brief Copy assignment, also copies the callbacks.
		event_handler& operator=(const event_handler& other) {
				if (this != &other) { _events = _copy(other._events); }
			return *this;
		}

		/// @brief Move assignment, other has no callbacks after it.
		event_handler& operator=(event_handler&& other) noexcept = default;

		/// @brief Registers the callback, returns its id. An empty callback (nullptr) is not added and gives an empty id.
		id_type add_callback(event_action_handler callback) {
				if (!callback) { return {}; }
			_events_type& events   = _editable_events();
			const uint64_t version = utils::next_event_version();
			events.push_back({ std::move(callback), version });
			return { events.back_id(), version };
		}

		/// @brief Removes the callback with the id, returns false if there was none (also if it was already removed and its
		/// place is used by another callback).
		bool remove_callback(const id_type& callback_id) {
				if (!_events || !_events->has_value(callback_id.id) ||
					(*_events)[callback_id.id].version != callback_id.version) {
					return false;
				}
			_editable_events().erase(callback_id.id);
			return true;
		}

		/// @brief Removes all callbacks.
		void remove_all_callbacks() noexcept { _events.reset(); }

		/**
		 * @brief Calls every callback with the arguments.
		 *
		 * It calls the callbacks registered when it starts: they can add and remove callbacks (also themselves) or destroy
		 * the handler. Callbacks are not copied. Every callback except the last one gets its own copy of copyable arguments.
		 */
#if _MSTD_HAS_CXX20
		template<class... InvokeArgs>
		requires (std::is_invocable_v<event_type, InvokeArgs...>)
#else
		template<class... InvokeArgs, std::enable_if_t<std::is_invocable_v<event_type, InvokeArgs...>, bool> = true>
#endif
		void invoke(InvokeArgs&&... args) const {
				if (!_events || _events->empty()) { return; }

			// the list and its callbacks live until the end of the invocation, a change of the handler makes a new list
			const std::shared_ptr<const _events_type> events = _events;
			const auto last									 = std::prev(events->end());
				for (auto callback = events->begin(); callback != last; ++callback) {
						// every callback (except the last one) gets its own copy of arguments, so moving them is safe
						if constexpr ((std::is_copy_constructible_v<remove_cvref_t<Args>> && ...)) {
							callback->action(_shared_arg<Args>(args)...);
						}
						else { callback->action(std::forward<InvokeArgs>(args)...); }
				}
			last->action(std::forward<InvokeArgs>(args)...);
		}

		/// @brief Same as add_callback().
		id_type operator+=(event_action_handler callback) { return add_callback(std::move(callback)); }

		/// @brief Same as remove_callback().
		bool operator-=(const id_type& callback_id) { return remove_callback(callback_id); }

		/// @brief Same as invoke().
#if _MSTD_HAS_CXX20
		template<class... InvokeArgs>
		requires (std::is_invocable_v<event_type, InvokeArgs...>)
#else
		template<class... InvokeArgs, std::enable_if_t<std::is_invocable_v<event_type, InvokeArgs...>, bool> = true>
#endif
		void operator()(InvokeArgs&&... args) const {
			invoke(std::forward<InvokeArgs>(args)...);
		}
	};
} // namespace mstd

/// @}
#endif
