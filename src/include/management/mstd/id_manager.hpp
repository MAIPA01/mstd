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
		id_type _next_id			   = 0;
		/// @brief Returned ids available for reuse.
		std::set<id_type> _removed_ids = {};

		/// @brief Shrinks _next_id while the last ids are returned.
		_MSTD_CONSTEXPR20 void _update_removed_ids() {
				while (!_removed_ids.empty() && *std::prev(_removed_ids.end()) == _next_id - 1) {
					_removed_ids.erase(std::prev(_removed_ids.end()));
					--_next_id;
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
				if (!_removed_ids.empty()) {
					const id_type id = *_removed_ids.begin();
					_removed_ids.erase(id);
					return id;
				}

				if (_next_id == max_ids) { return bad_id(); }

			const id_type id = _next_id;
			++_next_id;
			return id;
		}

		/// @brief Returns the id for reuse, false if it was not in use.
		_MSTD_CONSTEXPR20 bool return_id(id_type id) {
#if _MSTD_HAS_CXX20
				if (id == bad_id() || id >= _next_id || _removed_ids.contains(id)) {
#else
				if (id == bad_id() || id >= _next_id || _removed_ids.find(id) != _removed_ids.end()) {
#endif
					return false;
				}

			_removed_ids.insert(id);
			_update_removed_ids();
			return true;
		}

		/// @brief Marks all ids as free.
		_MSTD_CONSTEXPR20 void reset() noexcept {
			_next_id = 0;
			_removed_ids.clear();
		}

		/// @brief Invalid id.
		[[nodiscard]] static constexpr id_type bad_id() noexcept { return std::numeric_limits<id_type>::max(); }

		/// @brief Largest valid id.
		[[nodiscard]] static constexpr id_type last_id() noexcept { return max_ids - 1; }
	};
} // namespace mstd

/// @}
#endif
