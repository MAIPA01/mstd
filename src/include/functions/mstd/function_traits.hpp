/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_FUNCTION_TRAITS_HPP_
#define _MSTD_FUNCTION_TRAITS_HPP_

#include <mstd/config.hpp>

#include <mstd/functions_libs.hpp>

/**
 * @defgroup mstd_functions_function_traits function_traits
 * @ingroup mstd_functions
 * @brief Compile-time information about functions (<mstd/function_traits.hpp>).
 * @{
 */
namespace mstd {
	namespace utils {
#pragma region DEFAULT_TYPE_TRAITS

		/**
		 * @brief Default flags of function traits.
		 * @tparam IsMember true for member functions
		 */
		template<bool IsMember>
		struct function_default_type_traits {
			/// @brief True for std::function.
			static constexpr bool is_std_function = false;
			/// @brief True for function pointer.
			static constexpr bool is_ptr		  = IsMember;
			/// @brief True for function reference.
			static constexpr bool is_ref		  = false;
			/// @brief True for function rvalue reference.
			static constexpr bool is_moved		  = false;
			/// @brief True for callable object.
			static constexpr bool is_functor	  = false;
			/// @brief True for member function.
			static constexpr bool is_member		  = IsMember;
			/// @brief True for free (global or static) function.
			static constexpr bool is_free		  = !IsMember;

			/// @brief True for member function with & qualifier.
			static constexpr bool is_parent_ref	  = false;
			/// @brief True for member function with && qualifier.
			static constexpr bool is_parent_moved = false;
			/// @brief True for const member function.
			static constexpr bool is_const		  = false;
			/// @brief True for noexcept function.
			static constexpr bool is_noexcept	  = false;
			/// @brief True for volatile member function.
			static constexpr bool is_volatile	  = false;
		};

#pragma endregion

#pragma region CORE_TRAITS
		/**
		 * @brief Types common to all functions with the same signature.
		 * @tparam F function type R(Args...)
		 * @tparam C parent class (void for free functions)
		 */
		template<class F, class C = void>
		struct function_core_traits;

#if _MSTD_HAS_PACK_INDEXING
		/// @brief N-th type of Ts (pack indexing of C++26; in a struct, so an empty pack is indexed only when used).
		template<size_t N, class... Ts>
		struct pack_element {
			/// @brief The type.
			using type = Ts...[N];
		};
#endif

		/// @brief Types of free function signature R(Args...).
		template<class R, class... Args>
		struct function_core_traits<R(Args...), void> {
			/// @brief Function type without qualifiers.
			using core_function_type		 = R(Args...);
			/// @brief Matching std::function.
			using std_function_type			 = std::function<R(Args...)>;

			/// @brief Return type.
			using return_type				 = R;
			/// @brief Decayed return type.
			using decayed_return_type		 = std::decay_t<R>;

			/// @brief Tuple of argument types.
			using args_tuple				 = std::tuple<Args...>;
			/// @brief Tuple of decayed argument types.
			using decayed_args_tuple		 = std::tuple<std::decay_t<Args>...>;
			/// @brief Number of arguments.
			static constexpr size_t args_num = sizeof...(Args);

#if _MSTD_HAS_PACK_INDEXING
			// C++26: pack indexing instead of an instantiation of std::tuple and std::tuple_element
			/// @brief Type of the N-th argument.
			template<size_t N>
			using arg_type = typename pack_element<N, Args...>::type;
			/// @brief Decayed type of the N-th argument.
			template<size_t N>
			using decayed_arg_type = std::decay_t<typename pack_element<N, Args...>::type>;
#else
			/// @brief Type of the N-th argument.
			template<size_t N>
			using arg_type = typename std::tuple_element_t<N, args_tuple>;
			/// @brief Decayed type of the N-th argument.
			template<size_t N>
			using decayed_arg_type = typename std::tuple_element_t<N, decayed_args_tuple>;
#endif
		};

		/// @brief Types of member function signature R(Args...) of class C.
		template<class R, class... Args, class C>
		struct function_core_traits<R(Args...), C> : function_core_traits<R(Args...)> {
			/// @brief Parent class.
			using parent_type = C;
		};

#pragma endregion
	} // namespace utils

#pragma region FUNCTION_TRAITS

	/**
	 * @brief Compile-time information about a function, function pointer, reference, std::function or callable object.
	 * @tparam F inspected type
	 * @tparam C parent class for member function types (void otherwise)
	 */
	template<class F, class C = void>
	struct function_traits : utils::function_default_type_traits<false> {
		/// @brief True for free (global or static) function.
		static constexpr bool is_free = false;
	};

#pragma region STATIC

	/// @brief Traits of free function types.
	template<class R, class... Args>
	struct function_traits<R(Args...)> : utils::function_core_traits<R(Args...)>,
										 utils::function_default_type_traits<false> {
		/// @brief Exact function type with qualifiers.
		using function_type = R(Args...);
	};

	/// @brief Traits of noexcept free function types.
	template<class R, class... Args>
	struct function_traits<R(Args...) noexcept> : function_traits<R(Args...)> {
		/// @brief Exact function type with qualifiers.
		using function_type				  = R(Args...) noexcept;

		/// @brief True for noexcept function.
		static constexpr bool is_noexcept = true;
	};

#pragma endregion

#pragma region MEMBER

	/// @brief Traits of member function types (with parent class C).
	template<class R, class... Args, class C>
	struct function_traits<R(Args...), C> : utils::function_core_traits<R(Args...), C>,
											utils::function_default_type_traits<true> {
		/// @brief Exact function type with qualifiers.
		using function_type = R(Args...);
	};

	/// @brief Traits of const member function types.
	template<class R, class... Args, class C>
	struct function_traits<R(Args...) const, C> : function_traits<R(Args...), C> {
		/// @brief Exact function type with qualifiers.
		using function_type			   = R(Args...) const;

		/// @brief True for const member function.
		static constexpr bool is_const = true;
	};

	/// @brief Traits of volatile member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) volatile, C> : function_traits<R(Args...), C> {
		/// @brief Exact function type with qualifiers.
		using function_type				  = R(Args...) volatile;

		/// @brief True for volatile member function.
		static constexpr bool is_volatile = true;
	};

	/// @brief Traits of lvalue-ref member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) &, C> : function_traits<R(Args...), C> {
		/// @brief Exact function type with qualifiers.
		using function_type					= R(Args...) &;

		/// @brief True for member function with & qualifier.
		static constexpr bool is_parent_ref = true;
	};

	/// @brief Traits of rvalue-ref member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) &&, C> : function_traits<R(Args...), C> {
		/// @brief Exact function type with qualifiers.
		using function_type					  = R(Args...) &&;

		/// @brief True for member function with && qualifier.
		static constexpr bool is_parent_moved = true;
	};

	/// @brief Traits of noexcept member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) noexcept, C> : function_traits<R(Args...), C> {
		/// @brief Exact function type with qualifiers.
		using function_type				  = R(Args...) noexcept;

		/// @brief True for noexcept function.
		static constexpr bool is_noexcept = true;
	};

#pragma region CONST

	/// @brief Traits of const volatile member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) const volatile, C> : function_traits<R(Args...) const, C> {
		/// @brief Exact function type with qualifiers.
		using function_type				  = R(Args...) const volatile;

		/// @brief True for volatile member function.
		static constexpr bool is_volatile = true;
	};

	/// @brief Traits of const lvalue-ref member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) const&, C> : function_traits<R(Args...) const, C> {
		/// @brief Exact function type with qualifiers.
		using function_type					= R(Args...) const&;

		/// @brief True for member function with & qualifier.
		static constexpr bool is_parent_ref = true;
	};

	/// @brief Traits of const rvalue-ref member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) const&&, C> : function_traits<R(Args...) const, C> {
		/// @brief Exact function type with qualifiers.
		using function_type					  = R(Args...) const&&;

		/// @brief True for member function with && qualifier.
		static constexpr bool is_parent_moved = true;
	};

	/// @brief Traits of const noexcept member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) const noexcept, C> : function_traits<R(Args...) const, C> {
		/// @brief Exact function type with qualifiers.
		using function_type				  = R(Args...) const noexcept;

		/// @brief True for noexcept function.
		static constexpr bool is_noexcept = true;
	};

#pragma endregion

#pragma region CONST_VOLATILE

	/// @brief Traits of const volatile lvalue-ref member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) const volatile&, C> : function_traits<R(Args...) const volatile, C> {
		/// @brief Exact function type with qualifiers.
		using function_type					= R(Args...) const volatile&;

		/// @brief True for member function with & qualifier.
		static constexpr bool is_parent_ref = true;
	};

	/// @brief Traits of const volatile rvalue-ref member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) const volatile&&, C> : function_traits<R(Args...) const volatile, C> {
		/// @brief Exact function type with qualifiers.
		using function_type					  = R(Args...) const volatile&&;

		/// @brief True for member function with && qualifier.
		static constexpr bool is_parent_moved = true;
	};

	/// @brief Traits of const volatile noexcept member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) const volatile noexcept, C> : function_traits<R(Args...) const volatile, C> {
		/// @brief Exact function type with qualifiers.
		using function_type				  = R(Args...) const volatile noexcept;

		/// @brief True for noexcept function.
		static constexpr bool is_noexcept = true;
	};

#pragma endregion

#pragma region CONST_VOLATILE_PARENT_REF

	/// @brief Traits of const volatile lvalue-ref noexcept member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) const volatile & noexcept, C> : function_traits<R(Args...) const volatile&, C> {
		/// @brief Exact function type with qualifiers.
		using function_type				  = R(Args...) const volatile& noexcept;

		/// @brief True for noexcept function.
		static constexpr bool is_noexcept = true;
	};

#pragma endregion

#pragma region CONST_VOLATILE_PARENT_MOVED

	/// @brief Traits of const volatile rvalue-ref noexcept member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) const volatile && noexcept, C> : function_traits<R(Args...) const volatile&&, C> {
		/// @brief Exact function type with qualifiers.
		using function_type				  = R(Args...) const volatile&& noexcept;

		/// @brief True for noexcept function.
		static constexpr bool is_noexcept = true;
	};

#pragma endregion

#pragma region CONST_PARENT_REF

	/// @brief Traits of const lvalue-ref noexcept member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) const & noexcept, C> : function_traits<R(Args...) const&, C> {
		/// @brief Exact function type with qualifiers.
		using function_type				  = R(Args...) const& noexcept;

		/// @brief True for noexcept function.
		static constexpr bool is_noexcept = true;
	};

#pragma endregion

#pragma region CONST_PARENT_MOVED

	/// @brief Traits of const rvalue-ref noexcept member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) const && noexcept, C> : function_traits<R(Args...) const&&, C> {
		/// @brief Exact function type with qualifiers.
		using function_type				  = R(Args...) const&& noexcept;

		/// @brief True for noexcept function.
		static constexpr bool is_noexcept = true;
	};

#pragma endregion

#pragma region VOLATILE

	/// @brief Traits of volatile lvalue-ref member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) volatile&, C> : function_traits<R(Args...) volatile, C> {
		/// @brief Exact function type with qualifiers.
		using function_type					= R(Args...) volatile&;

		/// @brief True for member function with & qualifier.
		static constexpr bool is_parent_ref = true;
	};

	/// @brief Traits of volatile rvalue-ref member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) volatile&&, C> : function_traits<R(Args...) volatile, C> {
		/// @brief Exact function type with qualifiers.
		using function_type					  = R(Args...) volatile&&;

		/// @brief True for member function with && qualifier.
		static constexpr bool is_parent_moved = true;
	};

	/// @brief Traits of volatile noexcept member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) volatile noexcept, C> : function_traits<R(Args...) volatile, C> {
		/// @brief Exact function type with qualifiers.
		using function_type				  = R(Args...) volatile noexcept;

		/// @brief True for noexcept function.
		static constexpr bool is_noexcept = true;
	};

#pragma endregion

#pragma region VOLATILE_PARENT_REF

	/// @brief Traits of volatile lvalue-ref noexcept member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) volatile & noexcept, C> : function_traits<R(Args...) volatile&, C> {
		/// @brief Exact function type with qualifiers.
		using function_type				  = R(Args...) volatile& noexcept;

		/// @brief True for noexcept function.
		static constexpr bool is_noexcept = true;
	};

#pragma endregion

#pragma region VOLATILE_PARENT_MOVED

	/// @brief Traits of volatile rvalue-ref noexcept member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) volatile && noexcept, C> : function_traits<R(Args...) volatile&&, C> {
		/// @brief Exact function type with qualifiers.
		using function_type				  = R(Args...) volatile&& noexcept;

		/// @brief True for noexcept function.
		static constexpr bool is_noexcept = true;
	};

#pragma endregion

#pragma region PARENT_REF

	/// @brief Traits of lvalue-ref noexcept member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) & noexcept, C> : function_traits<R(Args...) &, C> {
		/// @brief Exact function type with qualifiers.
		using function_type				  = R(Args...) & noexcept;

		/// @brief True for noexcept function.
		static constexpr bool is_noexcept = true;
	};

#pragma endregion

#pragma region PARENT_MOVED

	/// @brief Traits of rvalue-ref noexcept member function types.
	template<class C, class R, class... Args>
	struct function_traits<R(Args...) && noexcept, C> : function_traits<R(Args...) &&, C> {
		/// @brief Exact function type with qualifiers.
		using function_type				  = R(Args...) && noexcept;

		/// @brief True for noexcept function.
		static constexpr bool is_noexcept = true;
	};

#pragma endregion
#pragma endregion

#pragma region STD_FUNCTION

	/// @brief Traits of std::function.
	template<class R, class... Args>
	struct function_traits<std::function<R(Args...)> > : function_traits<R(Args...)> {
		/// @brief Exact function type with qualifiers.
		using function_type					  = R(Args...);

		/// @brief True for std::function.
		static constexpr bool is_std_function = true;
		/// @brief True for callable object.
		static constexpr bool is_functor	  = true;
		/// @brief True for free (global or static) function.
		static constexpr bool is_free		  = false;
	};

#pragma endregion

#pragma region STATIC_POINTER

	/// @brief Traits of free function pointers.
	template<class R, class... Args>
	struct function_traits<R (*)(Args...)> : function_traits<R(Args...)> {
		/// @brief True for function pointer.
		static constexpr bool is_ptr = true;
	};

	/// @brief Traits of noexcept free function pointers.
	template<class R, class... Args>
	struct function_traits<R (*)(Args...) noexcept> : function_traits<R(Args...) noexcept> {
		/// @brief True for function pointer.
		static constexpr bool is_ptr = true;
	};

#pragma endregion

#pragma region STATIC_REFERENCE

	/// @brief Traits of free function references.
	template<class R, class... Args>
	struct function_traits<R (&)(Args...)> : function_traits<R(Args...)> {
		/// @brief True for function reference.
		static constexpr bool is_ref = true;
	};

	/// @brief Traits of noexcept free function references.
	template<class R, class... Args>
	struct function_traits<R (&)(Args...) noexcept> : function_traits<R(Args...) noexcept> {
		/// @brief True for function reference.
		static constexpr bool is_ref = true;
	};

#pragma endregion

#pragma region STATIC_MOVED

	/// @brief Traits of free function rvalue references.
	template<class R, class... Args>
	struct function_traits<R (&&)(Args...)> : function_traits<R(Args...)> {
		/// @brief True for function rvalue reference.
		static constexpr bool is_moved = true;
	};

	/// @brief Traits of noexcept free function rvalue references.
	template<class R, class... Args>
	struct function_traits<R (&&)(Args...) noexcept> : function_traits<R(Args...) noexcept> {
		/// @brief True for function rvalue reference.
		static constexpr bool is_moved = true;
	};

#pragma endregion

#pragma region LAMBDA_AND_FUNCTORS

	/// @brief Traits of callable objects (lambdas, functors) based on their operator().
	template<class F>
	struct function_traits<F, std::void_t<decltype(&F::operator())> > : function_traits<decltype(&F::operator())> {
		/// @brief True for function pointer.
		static constexpr bool is_ptr	 = false;
		/// @brief True for callable object.
		static constexpr bool is_functor = true;
		/// @brief True for free (global or static) function.
		static constexpr bool is_free	 = false;
	};

#pragma endregion

#pragma region MEMBER_POINTER

	/// @brief Traits of member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...)> : function_traits<R(Args...), C> {};

	/// @brief Traits of const member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) const> : function_traits<R(Args...) const, C> {};

	/// @brief Traits of volatile member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) volatile> : function_traits<R(Args...) volatile, C> {};

	/// @brief Traits of lvalue-ref member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) &> : function_traits<R(Args...) &, C> {};

	/// @brief Traits of rvalue-ref member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) &&> : function_traits<R(Args...) &&, C> {};

	/// @brief Traits of noexcept member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) noexcept> : function_traits<R(Args...) noexcept, C> {};

#pragma region CONST

	/// @brief Traits of const volatile member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) const volatile> : function_traits<R(Args...) const volatile, C> {};

	/// @brief Traits of const lvalue-ref member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) const&> : function_traits<R(Args...) const&, C> {};

	/// @brief Traits of const rvalue-ref member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) const&&> : function_traits<R(Args...) const&&, C> {};

	/// @brief Traits of const noexcept member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) const noexcept> : function_traits<R(Args...) const noexcept, C> {};

#pragma endregion

#pragma region CONST_VOLATILE

	/// @brief Traits of const volatile lvalue-ref member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) const volatile&> : function_traits<R(Args...) const volatile&, C> {};

	/// @brief Traits of const volatile rvalue-ref member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) const volatile&&> : function_traits<R(Args...) const volatile&&, C> {};

	/// @brief Traits of const volatile noexcept member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) const volatile noexcept> : function_traits<R(Args...) const volatile noexcept, C> {};

#pragma endregion

#pragma region CONST_VOLATILE_PARENT_REF

	/// @brief Traits of const volatile lvalue-ref noexcept member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) const volatile & noexcept>
		: function_traits<R(Args...) const volatile & noexcept, C> {};

#pragma endregion

#pragma region CONST_VOLATILE_PARENT_MOVED

	/// @brief Traits of const volatile rvalue-ref noexcept member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) const volatile && noexcept>
		: function_traits<R(Args...) const volatile && noexcept, C> {};

#pragma endregion

#pragma region CONST_PARENT_REF

	/// @brief Traits of const lvalue-ref noexcept member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) const & noexcept> : function_traits<R(Args...) const & noexcept, C> {};

#pragma endregion

#pragma region CONST_PARENT_MOVED

	/// @brief Traits of const rvalue-ref noexcept member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) const && noexcept> : function_traits<R(Args...) const && noexcept, C> {};

#pragma endregion

#pragma region VOLATILE

	/// @brief Traits of volatile lvalue-ref member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) volatile&> : function_traits<R(Args...) volatile&, C> {};

	/// @brief Traits of volatile rvalue-ref member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) volatile&&> : function_traits<R(Args...) volatile&&, C> {};

	/// @brief Traits of volatile noexcept member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) volatile noexcept> : function_traits<R(Args...) volatile noexcept, C> {};

#pragma endregion

#pragma region VOLATILE_PARENT_REF

	/// @brief Traits of volatile lvalue-ref noexcept member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) volatile & noexcept> : function_traits<R(Args...) volatile & noexcept, C> {};

#pragma endregion

#pragma region VOLATILE_PARENT_MOVED

	/// @brief Traits of volatile rvalue-ref noexcept member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) volatile && noexcept> : function_traits<R(Args...) volatile && noexcept, C> {};

#pragma endregion

#pragma region PARENT_REF

	/// @brief Traits of lvalue-ref noexcept member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) & noexcept> : function_traits<R(Args...) & noexcept, C> {};

#pragma endregion

#pragma region PARENT_MOVED

	/// @brief Traits of rvalue-ref noexcept member function pointers.
	template<class C, class R, class... Args>
	struct function_traits<R (C::*)(Args...) && noexcept> : function_traits<R(Args...) && noexcept, C> {};

#pragma endregion
#pragma endregion
#pragma endregion

#pragma region TYPE_TRAITS
	/// @brief True if F is std::function.
	template<class F>
	inline constexpr bool is_std_function_v = function_traits<F>::is_std_function;
	/// @brief True if F is a function pointer.
	template<class F>
	inline constexpr bool is_function_ptr_v = function_traits<F>::is_ptr;
	/// @brief True if F is a function reference.
	template<class F>
	inline constexpr bool is_function_ref_v = function_traits<F>::is_ref;
	/// @brief True if F is a function rvalue reference.
	template<class F>
	inline constexpr bool is_function_moved_v = function_traits<F>::is_moved;
	/// @brief True if F is a callable object.
	template<class F>
	inline constexpr bool is_functor_v = function_traits<F>::is_functor;
	/// @brief True if F is a member function.
	template<class F>
	inline constexpr bool is_member_function_v = function_traits<F>::is_member;
	/// @brief True if F is a free (global or static) function.
	template<class F>
	inline constexpr bool is_free_function_v = function_traits<F>::is_free;
	/// @brief True if F is a member function with & qualifier.
	template<class F>
	inline constexpr bool is_parent_ref_function_v = function_traits<F>::is_parent_ref;
	/// @brief True if F is a member function with && qualifier.
	template<class F>
	inline constexpr bool is_parent_moved_function_v = function_traits<F>::is_parent_moved;
	/// @brief True if F is a const member function.
	template<class F>
	inline constexpr bool is_const_function_v = function_traits<F>::is_const;
	/// @brief True if F is noexcept.
	template<class F>
	inline constexpr bool is_noexcept_function_v = function_traits<F>::is_noexcept;
	/// @brief True if F is a volatile member function.
	template<class F>
	inline constexpr bool is_volatile_function_v = function_traits<F>::is_volatile;

#if _MSTD_HAS_CXX20
	/// @brief Concepts of the is_*_v traits above (C++20).
	/// @{
	template<class F> concept function_ptr			= is_function_ptr_v<F>;
	template<class F> concept function_ref			= is_function_ref_v<F>;
	template<class F> concept function_moved		= is_function_moved_v<F>;
	template<class F> concept functor				= is_functor_v<F>;
	template<class F> concept member_function		= is_member_function_v<F>;
	template<class F> concept free_function			= is_free_function_v<F>;
	template<class F> concept parent_ref_function	= is_parent_ref_function_v<F>;
	template<class F> concept parent_moved_function = is_parent_moved_function_v<F>;
	template<class F> concept const_function		= is_const_function_v<F>;
	template<class F> concept noexcept_function		= is_noexcept_function_v<F>;
	template<class F> concept volatile_function		= is_volatile_function_v<F>;
/// @}
#endif
#pragma endregion

#pragma region CORE_TRAITS
	/// @brief Exact function type with qualifiers.
	template<class F>
	using function_type_t = typename function_traits<F>::function_type;
	/// @brief Function type without qualifiers.
	template<class F>
	using core_function_type_t = typename function_traits<F>::core_function_type;

	/// @brief Matching std::function type.
	template<class F>
	using as_std_function_t = typename function_traits<F>::std_function_type;

	/// @brief Return type.
	template<class F>
	using function_return_t = typename function_traits<F>::return_type;
	/// @brief Decayed return type.
	template<class F>
	using function_decayed_return_t = typename function_traits<F>::decayed_return_type;

	/// @brief Tuple of argument types.
	template<class F>
	using function_args_t = typename function_traits<F>::args_tuple;
	/// @brief Tuple of decayed argument types.
	template<class F>
	using function_decayed_args_t = typename function_traits<F>::decayed_args_tuple;

	/// @brief Number of arguments.
	template<class F>
	inline constexpr size_t function_args_num_v = function_traits<F>::args_num;

	/// @brief Type of the N-th argument.
	template<class F, size_t N>
	using function_arg_t = typename function_traits<F>::template arg_type<N>;
	/// @brief Decayed type of the N-th argument.
	template<class F, size_t N>
	using function_decayed_arg_t = typename function_traits<F>::template decayed_arg_type<N>;

	/// @brief Parent class of a member function.
	template<class F>
	using function_parent_t = typename function_traits<F>::parent_type;
#pragma endregion

#pragma region IS_CALLABLE

	/// @brief Checks if F is callable (has function_traits).
	template<class, class = void>
	struct is_callable : std::false_type {};

	/// @brief Specialization for callable types.
	template<class F>
	struct is_callable<F, std::void_t<typename function_traits<F>::std_function_type> > : std::true_type {};

	/// @brief Value of is_callable.
	template<class F>
	inline constexpr bool is_callable_v = is_callable<F>::value;

#if _MSTD_HAS_CXX20
	/// @brief Callable concept (C++20).
	template<class F> concept callable = mstd::is_callable_v<F>;
#endif
#pragma endregion
} // namespace mstd

/// @}
#endif
