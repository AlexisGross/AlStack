#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes

// 4. Forward Declarations

namespace AlStack
{
	namespace Text
	{
		namespace Native
		{
			/// <summary>
			/// Abstract-by-convention base class reserved for atomic text editing operations.
			/// </summary>
			/// <remarks>
			/// The class currently declares no operations: execution, undo, and redo are not yet part of its contract,
			/// and no undo stack consumes it.
			/// </remarks>
			class EditCommand
			{
				// ==========================================
				// 4. Lifecycle
				// ==========================================
#pragma region 4. Lifecycle

			public:

				/// <summary>
				/// Initializes a new instance of the EditCommand class.
				/// </summary>
				EditCommand() = default;

				/// <summary>
				/// Destroys the instance of the EditCommand class.
				/// </summary>
				virtual ~EditCommand() = default;

#pragma endregion // 4. Lifecycle
			};
		}
	}
}