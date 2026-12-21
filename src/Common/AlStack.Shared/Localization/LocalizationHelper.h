#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes

// 4. Forward Declarations

namespace AlStack
{
	namespace Shared
	{
		namespace Internal
		{
			/// <summary>
			/// Provides cached, thread-safe access to the localized string resources of a WinRT component.
			/// </summary>
			/// <remarks>
			/// This type is compiled into every component that imports <c>AlStack.Shared</c> and is never projected.
			/// All <c>.resw</c> files of a package are merged into the single application PRI index, where each library's
			/// resources live under the subtree <c>&lt;ProjectName&gt;/&lt;ReswFileName&gt;</c> (for example, <c>AlStack.System/Resources</c>).
			/// A bare <c>Resources</c> map name therefore resolves to the host application's resources, not to the calling component's,
			/// so callers must always pass the fully qualified resource map name.
			/// </remarks>
			ref class LocalizationHelper sealed
			{
				// ==========================================
				// 4. Lifecycle
				// ==========================================
#pragma region 4. Lifecycle

			private:

				/// <summary>
				/// Prevents instantiation of this static utility class.
				/// </summary>
				LocalizationHelper() {}

#pragma endregion // 4. Lifecycle

				// ==========================================
				// 10. Internal Methods
				// ==========================================
#pragma region 10. Internal Methods

			internal:

				/// <summary>
				/// Retrieves the view-independent resource loader for the specified resource map, creating and caching it on first use.
				/// </summary>
				/// <param name="resourceMapName">The fully qualified resource map name (for example, <c>L"AlStack.System/Resources"</c>). Must be non-null and non-empty.</param>
				/// <returns>The cached, non-null <see cref="Windows::ApplicationModel::Resources::ResourceLoader"/> for <paramref name="resourceMapName"/>.</returns>
				/// <exception cref="Platform::InvalidArgumentException">Thrown if <paramref name="resourceMapName"/> is null or empty.</exception>
				/// <exception cref="Platform::COMException">Thrown if the resource map cannot be resolved in the package PRI index.</exception>
				/// <remarks>Thread-safe. Amortized O(1) after the first call for a given map name.</remarks>
				static Windows::ApplicationModel::Resources::ResourceLoader^ GetResourceLoader(const wchar_t* resourceMapName);

				/// <summary>
				/// Retrieves a localized string from the specified resource map.
				/// </summary>
				/// <param name="resourceMapName">The fully qualified resource map name (for example, <c>L"AlStack.System/Resources"</c>). Must be non-null and non-empty.</param>
				/// <param name="resourceKey">The resource key (for example, <c>L"Cut/Text"</c>). Must be non-null and non-empty.</param>
				/// <returns>The localized string, or an empty string if the key does not exist in the map.</returns>
				/// <exception cref="Platform::InvalidArgumentException">Thrown if <paramref name="resourceMapName"/> or <paramref name="resourceKey"/> is null or empty.</exception>
				/// <exception cref="Platform::COMException">Thrown if the resource map cannot be resolved in the package PRI index.</exception>
				/// <remarks>Thread-safe. Amortized O(1) after the loader for the map has been created.</remarks>
				static Platform::String^ GetString(const wchar_t* resourceMapName, const wchar_t* resourceKey);

#pragma endregion // 10. Internal Methods
			};
		}
	}
}