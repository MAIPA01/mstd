/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_ID_MANAGER_HPP_
	#define _MSTD_ID_MANAGER_HPP_

	#include <mstd/config.hpp>

	#include <mstd/types.hpp>

/**
 * @defgroup mstd_management_id_manager id_manager
 * @ingroup mstd_management
 * @brief Generator of reusable ids (<mstd/id_manager.hpp>).
 * @{
 */
namespace mstd {
	/**
	 * @brief Generates unique ids, returned ids are reused (smallest first).
	 * @tparam IdT unsigned integer type of ids
	 */
	#if _MSTD_HAS_CXX20
	template<unsigned_integral IdT>
	#else
	template<class IdT, std::enable_if_t<mstd::is_unsigned_integral_v<IdT>, bool> >
	#endif
	class base_id_manager {
	public:
		/// @brief Type of ids.
		using id_type					 = IdT;

		/// @brief Maximum number of ids (bad_id() is not a valid id).
		static constexpr id_type max_ids = std::numeric_limits<id_type>::max();

	private:
		/// @brief Next never used id.
		id_type _nextId				  = 0;
		/// @brief Returned ids available for reuse.
		std::set<id_type> _removedIds = {};

		/// @brief Shrinks _nextId while the last ids are returned.
		_MSTD_CONSTEXPR20 void _update_removed_ids() {
				if (_removedIds.empty()) { return; }

			auto last = std::prev(_removedIds.end());
				while (*last == _nextId - 1) {
					--_nextId;
					_removedIds.erase(*last);

						if (_removedIds.empty()) { return; }

					last = std::prev(_removedIds.end());
				}
		}

	public:
		/// @brief Manager without used ids.
		_MSTD_CONSTEXPR20 base_id_manager() noexcept										= default;
		/// @brief Copy and move constructors.
		/// @{
		_MSTD_CONSTEXPR20 base_id_manager(const base_id_manager& other) noexcept			= default;
		_MSTD_CONSTEXPR20 base_id_manager(base_id_manager&& other) noexcept					= default;
		/// @}
		/// @brief Destructor.
		_MSTD_CONSTEXPR20 ~base_id_manager() noexcept										= default;

		/// @brief Copy and move assignment.
		/// @{
		_MSTD_CONSTEXPR20 base_id_manager& operator=(const base_id_manager& other) noexcept = default;
		_MSTD_CONSTEXPR20 base_id_manager& operator=(base_id_manager&& other) noexcept		= default;
		/// @}

		/// @brief Next free id (smallest returned id first), bad_id() if all ids are used.
		[[nodiscard]] _MSTD_CONSTEXPR20 id_type get_next_id() {
				if (!_removedIds.empty()) {
					const id_type id = *_removedIds.begin();
					_removedIds.erase(id);
					return id;
				}

				if (_nextId == max_ids) { return bad_id(); }

			const id_type id = _nextId;
			++_nextId;
			return id;
		}

		/// @brief Returns the id for reuse, false if it was not in use.
		_MSTD_CONSTEXPR20 bool return_id(id_type id) {
	#if _MSTD_HAS_CXX20
				if (id == bad_id() || id >= _nextId || _removedIds.contains(id)) {
	#else
				if (id == bad_id() || id >= _nextId || _removedIds.find(id) != _removedIds.end()) {
	#endif
					return false;
				}

			_removedIds.insert(id);
			_update_removed_ids();
			return true;
		}

		/// @brief Marks all ids as free.
		_MSTD_CONSTEXPR20 void reset() noexcept {
			_nextId = 0;
			_removedIds.clear();
		}

		/// @brief Invalid id.
		[[nodiscard]] static constexpr id_type bad_id() noexcept { return std::numeric_limits<id_type>::max(); }

		/// @brief Largest valid id.
		[[nodiscard]] static constexpr id_type last_id() noexcept { return max_ids - 1; }
	};
} // namespace mstd

/// @}
#endif