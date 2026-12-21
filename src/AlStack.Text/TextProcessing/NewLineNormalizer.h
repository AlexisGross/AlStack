#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes
#include "NewLineType.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace Text
	{
		/// <summary>
		/// Provides Windows Runtime projection utilities for normalizing line-ending sequences across text payloads.
		/// </summary>
		[Windows::Foundation::Metadata::WebHostHidden]
		public ref class NewLineNormalizer sealed
		{
			// ==========================================
			// 4. Lifecycle
			// ==========================================
#pragma region 4. Lifecycle

		private:

			NewLineNormalizer();

#pragma endregion // 4. Lifecycle

			// ==========================================
			// 6. Public Methods
			// ==========================================
#pragma region 6. Public Methods

		public:

			/// <summary>
			/// Normalizes all newline sequences in the specified text to the target newline format.
			/// </summary>
			/// <param name="text">The source string to normalize.</param>
			/// <param name="destinationNewLine">The target newline delimiter format.</param>
			/// <returns>A string with normalized line endings, with every newline removed if <paramref name="destinationNewLine"/> is <see cref="NewLineType::Remove"/>, or the original string if it is <see cref="NewLineType::None"/>.</returns>
			static Platform::String^ Normalize(Platform::String^ text, NewLineType destinationNewLine);

#pragma endregion // 6. Public Methods
		};
	}
}