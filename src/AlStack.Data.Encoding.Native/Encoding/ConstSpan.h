#pragma once

// 1. Standard Library Includes
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <type_traits>
#include <utility>

// 2. Platform Includes

// 3. Project Includes

// 4. Forward Declarations

namespace AlStack
{
	namespace Data
	{
		namespace Encoding
		{
			namespace Native
			{
				/// <summary>
				/// Minimal, dependency-free C++17 contiguous-array view (span-like) used for the
				/// zero-copy encode boundary. Provides the subset of std::span semantics needed by
				/// <see cref="BaseNEngine"/> without requiring C++20.
				/// </summary>
				/// <typeparam name="T">The element type. The view never owns the referenced elements.</typeparam>
				/// <remarks>
				/// <para>The view is non-owning: the caller must guarantee that the referenced buffer outlives the view and remains valid for every access.</para>
				/// <para>All observers are <c>constexpr</c> and <c>noexcept</c>; no operation allocates memory.</para>
				/// </remarks>
				template <typename T>
				class span
				{
					// ==========================================
					// 1. Type Aliases and Nested Types
					// ==========================================
#pragma region 1. Type Aliases and Nested Types
				public:
					/// <summary>The element type exposed by the view.</summary>
					using element_type = T;
					/// <summary>The element type with cv-qualification removed.</summary>
					using value_type = typename std::remove_cv<T>::type;
					/// <summary>The unsigned size type used by the view.</summary>
					using size_type = std::size_t;
					/// <summary>The mutable iterator type.</summary>
					using iterator = T*;
					/// <summary>The const iterator type.</summary>
					using const_iterator = const T*;

#pragma endregion // 1. Type Aliases and Nested Types

					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields

				private:
					/// <summary>Pointer to the first referenced element, or <c>nullptr</c> when the view is empty.</summary>
					T* data_;
					/// <summary>Number of referenced elements.</summary>
					size_type size_;

#pragma endregion // 3. Fields

					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				public:

					/// <summary>
					/// Constructs an empty view with a null data pointer.
					/// </summary>
					/// <remarks>Postcondition: <see cref="empty"/> is <c>true</c> and <see cref="size"/> is 0. <c>noexcept</c>; O(1).</remarks>
					constexpr span() noexcept : data_(nullptr), size_(0) {}

					/// <summary>
					/// Constructs a view over <paramref name="size"/> elements starting at <paramref name="data"/>.
					/// </summary>
					/// <param name="data">Pointer to the first element, or <c>nullptr</c> when <paramref name="size"/> is 0.</param>
					/// <param name="size">Number of elements in the view.</param>
					/// <remarks>Precondition: the range [<paramref name="data"/>, <paramref name="data"/> + <paramref name="size"/>) must be valid. <c>noexcept</c>; O(1).</remarks>
					constexpr span(T* data, size_type size) noexcept : data_(data), size_(size) {}

					/// <summary>
					/// Constructs a view over the half-open range [<paramref name="first"/>, <paramref name="last"/>).
					/// </summary>
					/// <param name="first">Iterator to the first element.</param>
					/// <param name="last">Iterator one past the final element.</param>
					/// <remarks>Precondition: <paramref name="last"/> must be reachable from <paramref name="first"/>. <c>noexcept</c>; O(1).</remarks>
					constexpr span(iterator first, iterator last) noexcept
						: data_(first), size_(static_cast<size_type>(last - first)) {}

					/// <summary>
					/// Constructs a view over a fixed-size array.
					/// </summary>
					/// <typeparam name="U">The array element type, convertible to <typeparamref name="T"/>.</typeparam>
					/// <typeparam name="N">The number of elements in the array.</typeparam>
					/// <param name="arr">The array whose storage is referenced by the view.</param>
					/// <remarks>Precondition: <paramref name="arr"/> must outlive the view. <c>noexcept</c>; O(1).</remarks>
					template <typename U, std::size_t N>
					constexpr span(U (&arr)[N]) noexcept : data_(arr), size_(N) {}

					/// <summary>
					/// Constructs a view over a contiguous container exposing <c>std::data</c> and <c>std::size</c>.
					/// </summary>
					/// <typeparam name="Container">The container type. It must provide contiguous storage.</typeparam>
					/// <param name="container">The container whose storage is referenced by the view.</param>
					/// <remarks>Precondition: <paramref name="container"/> must outlive the view and must not reallocate while the view is in use. <c>noexcept</c>; O(1).</remarks>
					template <typename Container,
						typename = decltype(std::data(std::declval<Container&>())),
						typename = decltype(std::size(std::declval<Container&>()))>
					constexpr span(Container& container) noexcept
						: data_(std::data(container)), size_(static_cast<size_type>(std::size(container))) {}

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:

					/// <summary>
					/// Gets the number of elements in the view.
					/// </summary>
					/// <returns>The element count.</returns>
					/// <remarks><c>noexcept</c>; O(1).</remarks>
					[[nodiscard]] constexpr size_type size() const noexcept { return size_; }

					/// <summary>
					/// Determines whether the view contains no elements.
					/// </summary>
					/// <returns><c>true</c> when <see cref="size"/> is 0; otherwise, <c>false</c>.</returns>
					/// <remarks><c>noexcept</c>; O(1).</remarks>
					[[nodiscard]] constexpr bool empty() const noexcept { return size_ == 0; }

					/// <summary>
					/// Gets a pointer to the first element.
					/// </summary>
					/// <returns>The stored data pointer, which may be <c>nullptr</c> for an empty view.</returns>
					/// <remarks><c>noexcept</c>; O(1).</remarks>
					[[nodiscard]] constexpr T* data() const noexcept { return data_; }

					/// <summary>
					/// Gets an iterator to the first element.
					/// </summary>
					/// <returns>The first-element iterator.</returns>
					/// <remarks><c>noexcept</c>; O(1).</remarks>
					[[nodiscard]] constexpr iterator begin() const noexcept { return data_; }

					/// <summary>
					/// Gets an iterator one past the final element.
					/// </summary>
					/// <returns>The past-the-end iterator.</returns>
					/// <remarks><c>noexcept</c>; O(1).</remarks>
					[[nodiscard]] constexpr iterator end() const noexcept { return data_ + size_; }

					/// <summary>
					/// Gets a const iterator to the first element.
					/// </summary>
					/// <returns>The first-element const iterator.</returns>
					/// <remarks><c>noexcept</c>; O(1).</remarks>
					[[nodiscard]] constexpr const_iterator cbegin() const noexcept { return data_; }

					/// <summary>
					/// Gets a const iterator one past the final element.
					/// </summary>
					/// <returns>The past-the-end const iterator.</returns>
					/// <remarks><c>noexcept</c>; O(1).</remarks>
					[[nodiscard]] constexpr const_iterator cend() const noexcept { return data_ + size_; }

					/// <summary>
					/// Gets a reference to the first element.
					/// </summary>
					/// <returns>A reference to the first element.</returns>
					/// <remarks>Precondition: the view must not be empty. <c>noexcept</c>; O(1).</remarks>
					[[nodiscard]] constexpr T& front() const noexcept { return data_[0]; }

					/// <summary>
					/// Gets a reference to the final element.
					/// </summary>
					/// <returns>A reference to the final element.</returns>
					/// <remarks>Precondition: the view must not be empty. <c>noexcept</c>; O(1).</remarks>
					[[nodiscard]] constexpr T& back() const noexcept { return data_[size_ - 1]; }

#pragma endregion // 6. Public Methods

					// ==========================================
					// 7. Operators
					// ==========================================
#pragma region 7. Operators
				public:

					/// <summary>
					/// Gets a reference to the element at the specified index without bounds checking.
					/// </summary>
					/// <param name="i">The zero-based element index.</param>
					/// <returns>A reference to the element at <paramref name="i"/>.</returns>
					/// <remarks>Precondition: <paramref name="i"/> must be less than <see cref="size"/>. <c>noexcept</c>; O(1).</remarks>
					[[nodiscard]] constexpr T& operator[](size_type i) const noexcept { return data_[i]; }

#pragma endregion // 7. Operators
				};
			}
		}
	}
}