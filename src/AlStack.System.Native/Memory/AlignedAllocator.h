#pragma once

// 1. Standard Library Includes
#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>
#include <type_traits>
#include <utility>

// 2. Platform Includes

// 3. Project Includes

// 4. Forward Declarations

namespace AlStack
{
	namespace System
	{
		namespace Native
		{
			/// <summary>
			/// High-performance C++17 memory allocator guaranteeing memory allocation aligned to a specified byte boundary.
			/// Essential for vector SIMD workloads (e.g., 32-byte alignment for AVX2, 64-byte alignment for AVX-512)
			/// to prevent microarchitectural cache-line split penalties and page fault boundary splits.
			/// Conforms to the C++ Standard Library Allocator concept.
			/// </summary>
			/// <typeparam name="T">The type of elements allocated by this allocator.</typeparam>
			/// <typeparam name="Alignment">The byte boundary to which allocated blocks are aligned. Must be a power of two and at least sizeof(void*).</typeparam>
			template <typename T, std::size_t Alignment = 64>
			class AlignedAllocator
			{
				static_assert(Alignment >= sizeof(void*) && (Alignment & (Alignment - 1)) == 0,
					"Alignment must be a power of two and at least sizeof(void*).");

				// ==========================================
				// 1. Type Aliases and Nested Types
				// ==========================================
#pragma region 1. Type Aliases and Nested Types
			public:
				/// <summary>The type of elements allocated and deallocated by this instance.</summary>
				using value_type = T;

				/// <summary>Pointer to mutable element type.</summary>
				using pointer = T*;

				/// <summary>Pointer to immutable element type.</summary>
				using const_pointer = const T*;

				/// <summary>Reference to mutable element type.</summary>
				using reference = T&;

				/// <summary>Reference to immutable element type.</summary>
				using const_reference = const T&;

				/// <summary>Unsigned integer representing quantities of elements or bytes.</summary>
				using size_type = std::size_t;

				/// <summary>Signed integer representing pointer displacement.</summary>
				using difference_type = std::ptrdiff_t;

				/// <summary>Indicates that containers should propagate the allocator instance during move assignment.</summary>
				using propagate_on_container_move_assignment = std::true_type;

				/// <summary>Indicates that all instances of this allocator specialization are functionally identical and stateless.</summary>
				using is_always_equal = std::true_type;

				/// <summary>
				/// Provides a mechanism to rebind this allocator specialization to allocate elements of another type U
				/// while preserving the exact same alignment boundary guarantee.
				/// </summary>
				/// <typeparam name="U">The new target element type.</typeparam>
				template <typename U>
				struct rebind
				{
					/// <summary>The rebound allocator type specialized for element type U.</summary>
					using other = AlignedAllocator<U, Alignment>;
				};

#pragma endregion // 1. Type Aliases and Nested Types

				// ==========================================
				// 4. Lifecycle
				// ==========================================
#pragma region 4. Lifecycle
			public:

				/// <summary>
				/// Constructs a stateless AlignedAllocator instance.
				/// </summary>
				constexpr AlignedAllocator() noexcept = default;

				/// <summary>
				/// Copy-constructs an AlignedAllocator from an existing instance of a different element type.
				/// </summary>
				/// <typeparam name="U">The element type of the source allocator.</typeparam>
				template <typename U>
				constexpr AlignedAllocator(const AlignedAllocator<U, Alignment>&) noexcept {}

#pragma endregion // 4. Lifecycle

				// ==========================================
				// 6. Public Methods
				// ==========================================
#pragma region 6. Public Methods
			public:

				/// <summary>
				/// Allocates uninitialized memory for <paramref name="elementCount"/> elements of type T aligned to the requested byte boundary.
				/// </summary>
				/// <param name="elementCount">The number of contiguous objects of type T to allocate.</param>
				/// <returns>A typed pointer to the first element of the aligned memory block, or nullptr if <paramref name="elementCount"/> is 0.</returns>
				/// <exception cref="std::bad_array_new_length">Thrown if the total byte count exceeds numeric limits.</exception>
				/// <exception cref="std::bad_alloc">Thrown if the operating system fails to provide aligned memory.</exception>
				[[nodiscard]] pointer allocate(size_type elementCount)
				{
					if (elementCount > (std::numeric_limits<size_type>::max)() / sizeof(T))
					{
						throw std::bad_array_new_length();
					}

					const size_type bytes = elementCount * sizeof(T);
					if (bytes == 0)
					{
						return nullptr;
					}

					if constexpr (Alignment > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
					{
						return static_cast<pointer>(::operator new(bytes, std::align_val_t{ Alignment }));
					}
					else
					{
						return static_cast<pointer>(::operator new(bytes));
					}
				}

				/// <summary>
				/// Deallocates memory previously allocated via allocate.
				/// </summary>
				/// <param name="elementPointer">Pointer to the aligned memory block to release. If nullptr, no operation is performed.</param>
				/// <param name="elementCount">The number of elements previously requested during allocation (unused for aligned deallocation).</param>
				void deallocate(pointer elementPointer, size_type elementCount) noexcept
				{
					(void)elementCount;
					if (elementPointer == nullptr)
					{
						return;
					}

					if constexpr (Alignment > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
					{
						::operator delete(elementPointer, std::align_val_t{ Alignment });
					}
					else
					{
						::operator delete(elementPointer);
					}
				}

				/// <summary>
				/// Constructs an object of type U in-place at the allocated address using placement new.
				/// </summary>
				/// <typeparam name="U">The concrete object type to construct.</typeparam>
				/// <typeparam name="Args">Variadic constructor argument types.</typeparam>
				/// <param name="elementPointer">Pointer to the uninitialized memory location.</param>
				/// <param name="args">Arguments forwarded directly to the constructor of U.</param>
				template <typename U, typename... Args>
				void construct(U* elementPointer, Args&&... args)
				{
					::new (static_cast<void*>(elementPointer)) U(std::forward<Args>(args)...);
				}

				/// <summary>
				/// Invokes the destructor of the object located at the specified pointer without deallocating memory.
				/// </summary>
				/// <typeparam name="U">The object type to destroy.</typeparam>
				/// <param name="elementPointer">Pointer to the active object instance.</param>
				template <typename U>
				void destroy(U* elementPointer) noexcept
				{
					elementPointer->~U();
				}

#pragma endregion // 6. Public Methods
			};

			/// <summary>
			/// Equality comparison operator for AlignedAllocator specializations.
			/// Since AlignedAllocator is completely stateless, any two instances with identical alignment are interchangeable.
			/// </summary>
			/// <typeparam name="T">Element type of the first allocator.</typeparam>
			/// <typeparam name="U">Element type of the second allocator.</typeparam>
			/// <typeparam name="Alignment">Shared byte boundary alignment.</typeparam>
			/// <returns>True unconditionally.</returns>
			template <typename T, typename U, std::size_t Alignment>
			constexpr bool operator==(const AlignedAllocator<T, Alignment>&, const AlignedAllocator<U, Alignment>&) noexcept
			{
				return true;
			}

			/// <summary>
			/// Inequality comparison operator for AlignedAllocator specializations.
			/// </summary>
			/// <typeparam name="T">Element type of the first allocator.</typeparam>
			/// <typeparam name="U">Element type of the second allocator.</typeparam>
			/// <typeparam name="Alignment">Shared byte boundary alignment.</typeparam>
			/// <returns>False unconditionally.</returns>
			template <typename T, typename U, std::size_t Alignment>
			constexpr bool operator!=(const AlignedAllocator<T, Alignment>&, const AlignedAllocator<U, Alignment>&) noexcept
			{
				return false;
			}

		}
	}
}