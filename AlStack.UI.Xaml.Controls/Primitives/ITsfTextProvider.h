#pragma once

namespace AlStack
{
	namespace UI
	{
		namespace Xaml
		{
			namespace Controls
			{
				namespace Primitives
				{
					/// <summary>
					/// Defines the strict architectural contract required to bridge a custom text control with the Windows Text Services Framework (TSF).
					/// Enables operating-system-level services, including software keyboards, Input Method Editors (IMEs), and dictation engines, to query and mutate the logical document buffer.
					/// </summary>
					public interface class ITsfTextProvider
					{
						// ==========================================
						// 1. Text Retrieval
						// ==========================================
#pragma region 1. Text Retrieval

						/// <summary>
						/// Retrieves a strictly bounded slice of text from the underlying document buffer as requested by the TSF infrastructure.
						/// </summary>
						/// <param name="startOffset">The absolute character index where extraction begins.</param>
						/// <param name="length">The total number of characters to extract.</param>
						/// <returns>The requested text slice.</returns>
						/// <exception cref="Platform::OutOfBoundsException">Thrown if the requested range extends beyond the document.</exception>
						Platform::String^ GetTextRange(int startOffset, int length);

#pragma endregion

						// ==========================================
						// 2. Selection Tracking
						// ==========================================
#pragma region 2. Selection Tracking

						/// <summary>
						/// Fetches the absolute zero-based start and end character offsets of the user's active text selection.
						/// </summary>
						/// <param name="startOffset">A pointer to the integer that will receive the start offset.</param>
						/// <param name="endOffset">A pointer to the integer that will receive the end offset.</param>
						void GetSelectionRange(int* startOffset, int* endOffset);

						/// <summary>
						/// Commands the control to forcefully apply a new text selection across the specified absolute character coordinates.
						/// </summary>
						/// <param name="startOffset">The absolute index where the selection should start.</param>
						/// <param name="endOffset">The absolute index where the selection should end.</param>
						void SetSelectionRange(int startOffset, int endOffset);

#pragma endregion

						// ==========================================
						// 3. Document Mutation
						// ==========================================
#pragma region 3. Document Mutation

						/// <summary>
						/// Injects composition text (e.g., CJK character composition) directly into the document buffer, deterministically replacing any currently selected text.
						/// </summary>
						/// <param name="text">The final composed text string.</param>
						void InsertTextAtSelection(Platform::String^ text);

#pragma endregion

						// ==========================================
						// 4. Layout Queries
						// ==========================================
#pragma region 4. Layout Queries

						/// <summary>
						/// Resolves and returns the exact physical screen geometry of the blinking caret.
						/// Essential for the OS to correctly position IME candidate windows (e.g., Japanese/Chinese suggestion popups) adjacent to the active cursor.
						/// </summary>
						/// <returns>A bounding rectangle representing the caret in physical screen space.</returns>
						Windows::Foundation::Rect GetCaretScreenBounds();

#pragma endregion
					};
				}
			}
		}
	}
}