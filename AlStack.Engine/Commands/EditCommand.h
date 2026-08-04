#pragma once

namespace AlStack
{
	namespace Engine
	{
		namespace Commands
		{
			/// <summary>
			/// Represents an atomic text editing operation that can be executed, undone, or redone within the editor's undo stack.
			/// Provides the foundation for transaction-based document modifications.
			/// </summary>
			class EditCommand
			{
				// ==========================================
				// 1. Lifecycle
				// ==========================================
#pragma region 1. Lifecycle

			public:
				
				/// <summary>
				/// Initializes a new instance of the EditCommand class.
				/// </summary>
				EditCommand() = default;

				/// <summary>
				/// Destroys the instance of the EditCommand class.
				/// </summary>
				virtual ~EditCommand() = default;

#pragma endregion
			};
		}
	}
}